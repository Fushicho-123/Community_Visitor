#pragma once

#include <mutex>

#include "core/Database.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "web/CaptchaStore.h"
#include "web/SessionStore.h"

namespace cvs {
namespace web {

// 成员二阶段 Web 层共享对象：数据库、用户、居民、来访、会话和验证码。
class WebContext {
public:
    WebContext(Database& databaseRef,
               UserService& userService,
               ResidentService& residentService,
               VisitService& visitService)
        : database(databaseRef),
          users(userService),
          residents(residentService),
          visits(visitService) {}

    Database& database;
    UserService& users;
    ResidentService& residents;
    VisitService& visits;
    SessionStore sessions;
    CaptchaStore captchas;
    std::mutex databaseMutex;

private:
    WebContext(const WebContext&);
    WebContext& operator=(const WebContext&);
};

} // namespace web
} // namespace cvs
