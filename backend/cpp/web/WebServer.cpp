#include "web/WebServer.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "third_party/httplib.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <shellapi.h>
#include <direct.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <limits.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "core/Bootstrap.h"
#include "core/Database.h"
#include "core/ExportService.h"
#include "core/ReportService.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "third_party/httplib.h"
#include "util/Console.h"
#include "util/PathUtil.h"
#include "web/ApiSupport.h"
#include "web/WebContext.h"
#include "web/modules/account/AccountModule.h"
#include "web/modules/export/ExportModule.h"
#include "web/modules/resident/ResidentModule.h"
#include "web/modules/security/SecurityModule.h"
#include "web/modules/visit/VisitModule.h"
#include "web/modules/visitor_request/VisitorRequestModule.h"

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

struct LocalIPv4Address {
    std::string name;
    std::string address;
};

#ifdef _WIN32
std::string wideToUtf8(const wchar_t* text) {
    if (!text) {
        return std::string();
    }
    const int length = WideCharToMultiByte(
        CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    if (length <= 1) {
        return std::string();
    }
    std::string result(static_cast<std::size_t>(length - 1), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, text, -1, &result[0], length - 1, nullptr, nullptr);
    return result;
}
#endif

std::vector<LocalIPv4Address> listLocalIPv4Addresses() {
    std::vector<LocalIPv4Address> addresses;
#ifdef _WIN32
    WSADATA winsock = {};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        return addresses;
    }

    ULONG bufferSize = 0;
    DWORD result = GetAdaptersAddresses(
        AF_INET,
        GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
            GAA_FLAG_SKIP_DNS_SERVER,
        nullptr, nullptr, &bufferSize);
    if (result != ERROR_BUFFER_OVERFLOW || bufferSize == 0) {
        WSACleanup();
        return addresses;
    }

    std::vector<unsigned char> buffer(bufferSize);
    PIP_ADAPTER_ADDRESSES adapters =
        reinterpret_cast<PIP_ADAPTER_ADDRESSES>(buffer.data());
    result = GetAdaptersAddresses(
        AF_INET,
        GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
            GAA_FLAG_SKIP_DNS_SERVER,
        nullptr, adapters, &bufferSize);
    if (result != NO_ERROR) {
        WSACleanup();
        return addresses;
    }

    for (PIP_ADAPTER_ADDRESSES adapter = adapters; adapter != nullptr;
         adapter = adapter->Next) {
        if (adapter->OperStatus != IfOperStatusUp ||
            adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK) {
            continue;
        }
        for (PIP_ADAPTER_UNICAST_ADDRESS unicast = adapter->FirstUnicastAddress;
             unicast != nullptr; unicast = unicast->Next) {
            if (!unicast->Address.lpSockaddr ||
                unicast->Address.lpSockaddr->sa_family != AF_INET) {
                continue;
            }
            const sockaddr_in* address =
                reinterpret_cast<const sockaddr_in*>(unicast->Address.lpSockaddr);
            char text[INET_ADDRSTRLEN] = {};
            if (!inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text))) {
                continue;
            }
            if (std::string(text).compare(0, 8, "169.254.") == 0) {
                continue;
            }
            LocalIPv4Address item;
            item.name = wideToUtf8(adapter->FriendlyName);
            item.address = text;
            addresses.push_back(item);
        }
    }
    WSACleanup();
#else
    struct ifaddrs* interfaces = nullptr;
    if (getifaddrs(&interfaces) != 0) {
        return addresses;
    }
    for (struct ifaddrs* current = interfaces; current != nullptr;
         current = current->ifa_next) {
        if (!current->ifa_addr || current->ifa_addr->sa_family != AF_INET ||
            !(current->ifa_flags & IFF_UP) ||
            (current->ifa_flags & IFF_LOOPBACK)) {
            continue;
        }
        const sockaddr_in* address =
            reinterpret_cast<const sockaddr_in*>(current->ifa_addr);
        char text[INET_ADDRSTRLEN] = {};
        if (!inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text))) {
            continue;
        }
        if (std::string(text).compare(0, 8, "169.254.") == 0) {
            continue;
        }
        LocalIPv4Address item;
        item.name = current->ifa_name ? current->ifa_name : "";
        item.address = text;
        addresses.push_back(item);
    }
    freeifaddrs(interfaces);
#endif
    return addresses;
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
        // 启动只打开登录页；管理员/门岗登录后，从顶栏或首页快捷操作打开独立二维码投屏页。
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

        const DatabaseSeedResult seed =
            initializeDatabase(database, users, residents);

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
            data["frontend"] = "frontend/dist";
            sendSuccess(response, data);
        });

        // 独立二维码投屏页不需要登录，公开读取当前电脑的局域网 IPv4 地址。
        server.Get("/api/public/network-info",
                   [&options](const httplib::Request&,
                              httplib::Response& response) {
            try {
                const std::vector<LocalIPv4Address> addresses =
                    listLocalIPv4Addresses();
                Json list = Json::array();
                for (std::size_t i = 0; i < addresses.size(); ++i) {
                    Json item;
                    item["name"] = addresses[i].name;
                    item["address"] = addresses[i].address;
                    list.push_back(item);
                }
                Json data;
                data["bindHost"] = options.host;
                data["port"] = options.port;
                data["addresses"] = list;
                sendSuccess(response, data);
            } catch (const std::exception& ex) {
                sendException(response, ex);
            }
        });

        // 二维码页面使用：返回当前可用的局域网 IPv4 地址，供管理员选择热点地址。
        server.Get("/api/network-info",
                   [&context, &options](const httplib::Request& request,
                                        httplib::Response& response) {
            User user;
            if (!authenticate(request, response, context, user)) {
                return;
            }
            try {
                const std::vector<LocalIPv4Address> addresses =
                    listLocalIPv4Addresses();
                Json list = Json::array();
                for (std::size_t i = 0; i < addresses.size(); ++i) {
                    Json item;
                    item["name"] = addresses[i].name;
                    item["address"] = addresses[i].address;
                    list.push_back(item);
                }
                Json data;
                data["bindHost"] = options.host;
                data["port"] = options.port;
                data["addresses"] = list;
                sendSuccess(response, data);
            } catch (const std::exception& ex) {
                sendException(response, ex);
            }
        });

        registerAccountRoutes(server, context);
        registerResidentRoutes(server, context);
        registerVisitRoutes(server, context);
        registerSecurityRoutes(server, context);
        registerExportRoutes(server, context);
        registerVisitorRequestRoutes(server, context);

        if (!server.set_mount_point("/", webRoot())) {
            std::cerr << "Cannot mount frontend directory: " << webRoot() << "\n";
            return 3;
        }
        // index.html 不缓存，避免浏览器长期保留旧版 Vue 入口；
        // 带内容哈希的 assets 可以长期缓存。
        server.set_file_request_handler(
            [](const httplib::Request& request, httplib::Response& response) {
                if (request.path.empty() || request.path == "/" ||
                    request.path == "/index.html" ||
                    request.path == "/kiosk.html") {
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

        std::cout << "社区访客登记管理系统 Web 服务已启动\n";
        std::cout << "数据库: " << databasePath << "\n";
        std::cout << "监听地址: " << options.host << ":" << options.port << "\n";
        std::cout << "电脑访问地址: http://127.0.0.1:" << options.port << "/\n";
        std::cout << "二维码投屏页: http://127.0.0.1:" << options.port
                  << "/kiosk.html（管理员或门岗登录后从顶栏或首页快捷操作打开）\n";
        if (options.host == "0.0.0.0") {
            const std::vector<LocalIPv4Address> addresses =
                listLocalIPv4Addresses();
            if (!addresses.empty()) {
                std::cout << "局域网访问地址:\n";
                for (std::size_t i = 0; i < addresses.size(); ++i) {
                    std::cout << "  http://" << addresses[i].address << ":"
                              << options.port << "/";
                    if (!addresses[i].name.empty()) {
                        std::cout << "  (" << addresses[i].name << ")";
                    }
                    std::cout << "\n";
                }
            } else {
                std::cout << "未检测到局域网 IPv4 地址。\n";
            }
            std::cout << "手机访问: 打开二维码投屏页，手机与电脑连接同一热点/WiFi 后直接扫码填写。\n";
        }
        std::cout << "默认账号: admin/admin123, guard/guard123\n";
        if (seed.usersSeeded) {
            std::cout << "已初始化演示账号和示例居民档案。\n";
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
    } catch (const std::exception& ex) {
        std::cerr << "Web 服务启动失败: " << ex.what() << "\n";
        return 7;
    }
}

} // namespace web
} // namespace cvs
