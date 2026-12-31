#pragma once

#include <map>
#include <mutex>
#include <string>

#include "core/Models.h"

namespace cvs {
namespace web {

// 登录会话：token 只保存在本进程内存中，重启 Web 服务后全部失效。
class SessionStore {
public:
    std::string create(const User& user);
    bool find(const std::string& token, User& user) const;
    void remove(const std::string& token);
    void removeByUserId(int userId);

private:
    std::string generateToken();

    std::map<std::string, User> sessions_;
    mutable std::mutex mutex_;
};

} // namespace web
} // namespace cvs
