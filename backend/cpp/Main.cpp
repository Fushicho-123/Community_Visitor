#include <iostream>
#include <stdexcept>
#include <string>

#include "app/App.h"
#include "util/Console.h"
#include "web/WebServer.h"

namespace {

void printUsage() {
    std::cout << "社区访客登记管理系统（C++11 + SQLite + Vue 3）\n";
    std::cout << "用法：\n";
    std::cout << "  Community_Visitor.exe [--db <数据库文件路径>] [--host <监听地址>] [--port <端口>] [--no-open]\n";
    std::cout << "  Community_Visitor.exe --console [--db <数据库文件路径>]\n";
    std::cout << "  Community_Visitor.exe --help\n\n";
    std::cout << "默认启动 Web 服务：http://127.0.0.1:8080/\n";
    std::cout << "启动时只打开登录/注册页；管理员或门岗登录后，从顶栏或首页快捷操作打开“二维码投屏”。\n";
    std::cout << "手机访客登记请使用 --host 0.0.0.0，并让手机连接 Windows 移动热点。\n";
    std::cout << "Web 模式默认数据库：项目根目录/data/visitor.db\n";
    std::cout << "控制台模式 --console 保留原来的文字菜单。\n";
    std::cout << "首次运行会自动创建演示账号和示例居民档案。\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string databasePath = "data/visitor.db";
    bool consoleMode = false;
    bool autoOpen = true;
    std::string host = "127.0.0.1";
    int port = 8080;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--help" || argument == "-h") {
            printUsage();
            return 0;
        }
        if (argument == "--console") {
            consoleMode = true;
        } else if (argument == "--no-open") {
            autoOpen = false;
        } else if (argument == "--db") {
            if (i + 1 >= argc) {
                std::cerr << "错误：--db 后面必须提供数据库文件路径\n";
                return 1;
            }
            databasePath = argv[++i];
        } else if (argument == "--host") {
            if (i + 1 >= argc) {
                std::cerr << "错误：--host 后面必须提供监听地址\n";
                return 1;
            }
            host = argv[++i];
        } else if (argument == "--port") {
            if (i + 1 >= argc) {
                std::cerr << "错误：--port 后面必须提供端口号\n";
                return 1;
            }
            try {
                port = std::stoi(argv[++i]);
                if (port <= 0 || port > 65535) {
                    throw std::out_of_range("port");
                }
            } catch (const std::exception&) {
                std::cerr << "错误：端口号必须是 1 到 65535 之间的整数\n";
                return 1;
            }
        } else {
            std::cerr << "错误：未知参数 " << argument << "\n";
            printUsage();
            return 1;
        }
    }

    try {
        cvs::Console::init();
        if (consoleMode) {
            cvs::App app(databasePath);
            return app.run();
        }

        cvs::web::WebOptions options;
        options.databasePath = (databasePath == "data/visitor.db")
            ? std::string()
            : databasePath;
        options.host = host;
        options.port = port;
        options.autoOpen = autoOpen;
        return cvs::web::runWebServer(options);
    } catch (const std::exception& e) {
        std::cerr << "启动失败：" << e.what() << "\n";
        return 1;
    }
}
