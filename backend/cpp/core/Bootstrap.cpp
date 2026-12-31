#include "core/Bootstrap.h"

#include <string>

#include "core/Schema.h"

namespace cvs {

namespace {

int countRows(Database& database, const char* sql) {
    const auto rows = database.query(sql);
    if (rows.empty() || !rows.front().count("c")) {
        return 0;
    }
    return std::stoi(rows.front().at("c"));
}

bool tableExists(Database& database, const std::string& tableName) {
    const auto rows = database.query(
        "SELECT name FROM sqlite_master WHERE type = 'table' AND name = ?;",
        {tableName});
    return !rows.empty();
}

bool columnExists(Database& database, const std::string& tableName,
                  const std::string& columnName) {
    const auto rows = database.query("PRAGMA table_info(" + tableName + ");");
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const auto name = rows[i].find("name");
        if (name != rows[i].end() && name->second == columnName) {
            return true;
        }
    }
    return false;
}

void migrateLegacySchema(Database& database) {
    if (tableExists(database, "users") &&
        !columnExists(database, "users", "deleted_at")) {
        database.exec(
            "ALTER TABLE users ADD COLUMN deleted_at TEXT NOT NULL DEFAULT '';");
    }
}

} // namespace

DatabaseSeedResult initializeDatabase(Database& database, UserService& users) {
    DatabaseSeedResult result;
    migrateLegacySchema(database);
    database.exec(schemaSql());

    // 系统只保留默认管理员 admin；兼容旧版本中已经创建出来的其他管理员。
    database.exec(
        "UPDATE users SET role = 'guard' "
        "WHERE role = 'admin' AND username <> 'admin';");

    const bool brandNewDatabase =
        countRows(database, "SELECT COUNT(*) AS c FROM users;") == 0;
    if (brandNewDatabase) {
        users.createUser("admin", "admin123", "admin", 0);
        users.createUser("guard", "guard123", "guard", 0);
        result.usersSeeded = true;
    }
    return result;
}

} // namespace cvs
