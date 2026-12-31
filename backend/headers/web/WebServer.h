#pragma once

#include <string>

namespace cvs {
namespace web {

struct WebOptions {
    std::string databasePath;
    std::string host = "127.0.0.1";
    int port = 8080;
    bool autoOpen = true;
};

// 启动 Web 服务，直到进程退出。返回值是进程退出码。
int runWebServer(const WebOptions& options);

} // namespace web
} // namespace cvs
