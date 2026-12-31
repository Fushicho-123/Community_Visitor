#pragma once

#include <chrono>
#include <map>
#include <mutex>
#include <string>

namespace cvs {
namespace web {

struct CaptchaChallenge {
    std::string id;
    std::string svg;
};

// 图形验证码：服务端保存答案并有有效期；每次校验后立即失效。
class CaptchaStore {
public:
    CaptchaChallenge create();
    bool verify(const std::string& id, const std::string& input);

private:
    struct Entry {
        std::string code;
        std::chrono::steady_clock::time_point expiresAt;
    };

    void removeExpired(std::chrono::steady_clock::time_point now);

    std::map<std::string, Entry> entries_;
    mutable std::mutex mutex_;
};

} // namespace web
} // namespace cvs
