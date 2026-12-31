#include "web/WebServer.h"

#include <chrono>
#include <exception>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "third_party/httplib.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <direct.h>
#include <limits.h>
#else
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "core/Bootstrap.h"
#include "core/Database.h"
#include "core/AbnormalEventService.h"
#include "core/ExportService.h"
#include "core/ReportService.h"
#include "core/UserService.h"
#include "core/ResidentService.h"
#include "core/VisitService.h"
#include "util/PathUtil.h"
#include "web/ApiSupport.h"
#include "web/WebContext.h"
#include "web/modules/account/AccountModule.h"
#include "web/modules/resident/ResidentModule.h"
#include "web/modules/visit/VisitModule.h"
#include "web/modules/security/SecurityModule.h"
#include "web/modules/export/ExportModule.h"

namespace cvs {
namespace web {

namespace {

std::string currentDirectory() {
#ifdef _WIN32
    char buffer[4096] = {};
    const DWORD length = GetCurrentDirectoryA(
        static_cast<DWORD>(sizeof(buffer)), buffer);
    return length > 0 && length < sizeof(buffer) ? std::string(buffer) : std::string();
#else
    char buffer[PATH_MAX] = {};
    return getcwd(buffer, sizeof(buffer)) ? std::string(buffer) : std::string();
#endif
}

std::string executableDirectory() {
#ifdef _WIN32
    char buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return std::string();
    }
    return PathUtil::parentDirectory(std::string(buffer));
#else
    char buffer[PATH_MAX] = {};
    const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
    if (length <= 0) {
        return std::string();
    }
    buffer[length] = '\0';
    return PathUtil::parentDirectory(std::string(buffer));
#endif
}

bool fileExists(const std::string& path) {
#ifdef _WIN32
    const DWORD attributes = GetFileAttributesA(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
#else
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
#endif
}

bool changeDirectory(const std::string& path) {
#ifdef _WIN32
    return _chdir(path.c_str()) == 0;
#else
    return chdir(path.c_str()) == 0;
#endif
}

std::string findProjectRoot() {
    std::vector<std::string> seeds;
    const std::string cwd = currentDirectory();
    if (!cwd.empty()) {
        seeds.push_back(cwd);
    }
    const std::string exeDir = executableDirectory();
    if (!exeDir.empty()) {
        seeds.push_back(exeDir);
    }

    for (std::size_t s = 0; s < seeds.size(); ++s) {
        std::string directory = seeds[s];
        for (int depth = 0; depth < 6; ++depth) {
            const std::string candidate =
                PathUtil::join(PathUtil::join(PathUtil::join(directory, "frontend"),
                                              "dist"),
                               "index.html");
            if (fileExists(candidate)) {
                return directory;
            }
            const std::string parent = PathUtil::parentDirectory(directory);
            if (parent.empty() || parent == directory) {
                break;
            }
            directory = parent;
        }
    }
    return std::string();
}

std::string webRoot() {
    return PathUtil::join("frontend", "dist");
}

void openBrowserLater(int port) {
#ifdef _WIN32
    std::thread([port]() {
        // 成员一阶段启动只打开登录/注册页。
        std::this_thread::sleep_for(std::chrono::milliseconds(700));
        const long long stamp =
            std::chrono::system_clock::now().time_since_epoch().count();
        const std::string loginUrl =
            "http://127.0.0.1:" + std::to_string(port) +
            "/?v=" + std::to_string(stamp);
        ShellExecuteA(nullptr, "open", loginUrl.c_str(), nullptr, nullptr,
                      SW_SHOWNORMAL);
    }).detach();
#else
    (void)port;
#endif
}

} // namespace

int runWebServer(const WebOptions& options) {
    const std::string projectRoot = findProjectRoot();
    if (projectRoot.empty()) {
        std::cerr << "Cannot find frontend/dist/index.html. "
                     "Build the frontend first or run from the project root.\n";
        return 1;
    }

    if (!changeDirectory(projectRoot)) {
        std::cerr << "Cannot switch to project root: " << projectRoot << "\n";
        return 1;
    }

    const std::string databasePath =
        options.databasePath.empty()
            ? PathUtil::join("data", "visitor.db")
            : options.databasePath;

    try {
        Database database(databasePath);
        UserService users(database);
        ResidentService residents(database);
        VisitService visits(database);
        AbnormalEventService abnormalEvents(database);
        ReportService reports(database);
        ExportService exports(visits, abnormalEvents);
        const DatabaseSeedResult seed = initializeDatabase(database, users, residents);

        std::string exportDirectory = PathUtil::parentDirectory(databasePath);
        if (exportDirectory.empty()) {
            exportDirectory = "data";
        }
        const std::string exportFilePath =
            PathUtil::join(exportDirectory, "visits_export.csv");

        WebContext context(database, users, residents, visits,
                           reports, exports, exportFilePath);

        httplib::Server server;

        server.Get("/api/health", [](const httplib::Request&,
                                     httplib::Response& response) {
            Json data;
            data["status"] = "ok";
            data["stage"] = 3;
            data["frontend"] = "frontend/dist";
            sendSuccess(response, data);
        });

        // 成员一阶段只开放登录/注册、用户管理和修改密码接口。
        registerAccountRoutes(server, context);
        registerResidentRoutes(server, context);
        registerVisitRoutes(server, context);
        registerSecurityRoutes(server, context);
        registerExportRoutes(server, context);

        if (!server.set_mount_point("/", webRoot())) {
            std::cerr << "Cannot mount frontend directory: " << webRoot() << "\n";
            return 3;
        }

        server.set_file_request_handler(
            [](const httplib::Request& request, httplib::Response& response) {
                if (request.path.empty() || request.path == "/" ||
                    request.path == "/index.html") {
                    response.set_header("Cache-Control",
                                        "no-store, no-cache, must-revalidate");
                    response.set_header("Pragma", "no-cache");
                    response.set_header("Expires", "0");
                } else if (request.path.size() >= 8 &&
                           request.path.compare(0, 8, "/assets/") == 0) {
                    response.set_header("Cache-Control",
                                        "public, max-age=31536000, immutable");
                }
            });

        if (!server.bind_to_port(options.host, options.port)) {
            std::cerr << "Failed to bind " << options.host << ":" << options.port
                      << ". Is the port already in use?\n";
            return 4;
        }

        std::cout << "社区访客登记管理系统 Web 服务已启动（成员三阶段：异常事件与统计导出）\n";
        std::cout << "数据库: " << databasePath << "\n";
        std::cout << "监听地址: " << options.host << ":" << options.port << "\n";
        std::cout << "电脑访问地址: http://127.0.0.1:" << options.port << "/\n";
        std::cout << "默认账号: admin/admin123, guard/guard123\n";
        if (seed.usersSeeded || seed.residentsSeeded) {
            std::cout << "首次运行已初始化演示账号和示例居民档案。\n";
        }
        std::cout << "控制台菜单模式: Community_Visitor.exe --console\n";
        std::cout.flush();

        if (options.autoOpen) {
            openBrowserLater(options.port);
        }

        const bool served = server.listen_after_bind();
        if (!served) {
            std::cerr << "Web server stopped with an error.\n";
            return 5;
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Web 服务启动失败：" << e.what() << "\n";
        return 5;
    }
}

} // namespace web
} // namespace cvs
