#pragma once

#include "core/Database.h"
#include "core/UserService.h"

namespace cvs {

struct DatabaseSeedResult {
    bool usersSeeded = false;
};

// 初始化成员一阶段的数据库结构：只有用户表。
// 系统只保留默认管理员 admin，其余管理员账号规范化为门岗。
DatabaseSeedResult initializeDatabase(Database& database, UserService& users);

} // namespace cvs
