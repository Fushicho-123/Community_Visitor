#pragma once

#include <mutex>

#include "core/Database.h"
#include "core/UserService.h"
#include "web/CaptchaStore.h"
#include "web/SessionStore.h"

namespace cvs {
namespace web {

// 成员一阶段 Web 层共享对象：数据库、用户服务、会话和验证码。
// 后续成员会在这里逐步加入居民、来访、异常事件等服务和接口。
class WebContext {
public:
    WebContext(Database& databaseRef, UserService& userService)
        : database(databaseRef), users(userService) {}

    Database& database;
    UserService& users;
    SessionStore sessions;
    CaptchaStore captchas;
    std::mutex databaseMutex;

private:
    WebContext(const WebContext&);
    WebContext& operator=(const WebContext&);
};

} // namespace web
} // namespace cvs
