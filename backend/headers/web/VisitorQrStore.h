#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <string>

namespace cvs {
namespace web {

// 二维码令牌和表单会话令牌保存在服务进程内存中。
// 二维码页面每 10 秒刷新一次，旧二维码令牌在有效期内仍可完成换票。
class VisitorQrStore {
public:
    int issueQrToken(std::string& token);
    bool exchangeQrToken(const std::string& qrToken, std::string& formToken,
                         int& expiresInSeconds);
    bool verifyFormToken(const std::string& formToken);

private:
    struct Entry {
        std::chrono::steady_clock::time_point expiresAt;
    };

    std::string randomToken();
    void removeExpired(std::chrono::steady_clock::time_point now);

    std::map<std::string, Entry> qrTokens_;
    std::map<std::string, Entry> formTokens_;
    std::mutex mutex_;
};

} // namespace web
} // namespace cvs
