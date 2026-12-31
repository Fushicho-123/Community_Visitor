#pragma once

#include "core/Database.h"
#include "core/ResidentService.h"
#include "core/UserService.h"

namespace cvs {

struct DatabaseSeedResult {
    bool usersSeeded = false;
    bool residentsSeeded = false;
};

// 初始化数据库结构；只有全新空库首次初始化演示账号时，
// 才同时写入 3 条示例居民，避免清空业务数据后重启被再次补回。
// 同时把旧版本中除默认 admin 外的管理员角色规范化为门岗。
// 控制台入口和 Web 入口共用这一套初始化逻辑。
DatabaseSeedResult initializeDatabase(Database& database,
                                      UserService& users,
                                      ResidentService& residents);

} // namespace cvs
