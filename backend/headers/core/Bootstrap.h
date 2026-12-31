#pragma once

#include "core/Database.h"
#include "core/ResidentService.h"
#include "core/UserService.h"

namespace cvs {

struct DatabaseSeedResult {
    bool usersSeeded = false;
    bool residentsSeeded = false;
};

// 初始化成员二阶段数据库结构：用户、居民、访客档案和来访记录。
// 全新数据库首次初始化时写入默认账号和 3 条示例居民。
DatabaseSeedResult initializeDatabase(Database& database,
                                      UserService& users,
                                      ResidentService& residents);

} // namespace cvs
