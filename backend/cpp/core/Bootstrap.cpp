#include "core/Bootstrap.h"

#include <stdexcept>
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

void rebuildResidentsForSoftDelete(Database& database) {
    database.exec("PRAGMA foreign_keys = OFF;");
    try {
        database.begin();
        database.exec("DROP TABLE IF EXISTS residents_new;");
        database.exec(
            "CREATE TABLE residents_new ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "name TEXT NOT NULL,"
            "building TEXT NOT NULL,"
            "unit TEXT NOT NULL,"
            "room TEXT NOT NULL,"
            "phone TEXT NOT NULL DEFAULT '',"
            "created_at TEXT NOT NULL,"
            "deleted_at TEXT NOT NULL DEFAULT ''"
            ");");
        database.exec(
            "INSERT INTO residents_new"
            "(id, name, building, unit, room, phone, created_at, deleted_at) "
            "SELECT id, name, building, unit, room, phone, created_at, '' "
            "FROM residents;");
        database.exec("DROP TABLE residents;");
        database.exec("ALTER TABLE residents_new RENAME TO residents;");
        database.commit();
    } catch (...) {
        try {
            database.rollback();
        } catch (...) {
        }
        try {
            database.exec("PRAGMA foreign_keys = ON;");
        } catch (...) {
        }
        throw;
    }
    database.exec("PRAGMA foreign_keys = ON;");
}

// 旧版以证件号码作为访客唯一键；最终版按“姓名 + 手机号”合并访客档案，
// 删除证件号码字段，并给访客档案增加车牌、更新时间字段。
void rebuildVisitorsForFinal(Database& database) {
    if (!tableExists(database, "visitors") ||
        (!columnExists(database, "visitors", "id_card") &&
         columnExists(database, "visitors", "license_plate") &&
         columnExists(database, "visitors", "updated_at"))) {
        return;
    }

    database.exec("PRAGMA foreign_keys = OFF;");
    try {
        database.begin();
        database.exec("DROP TABLE IF EXISTS visitor_id_map;");
        database.exec(
            "CREATE TEMP TABLE visitor_id_map ("
            "old_id INTEGER PRIMARY KEY, new_id INTEGER NOT NULL"
            ");");
        database.exec(
            "INSERT INTO visitor_id_map(old_id, new_id) "
            "SELECT v.id, (SELECT MIN(v2.id) FROM visitors v2 "
            "WHERE v2.name = v.name AND v2.phone = v.phone) "
            "FROM visitors v;");
        database.exec("DROP TABLE IF EXISTS visitors_new;");
        database.exec(
            "CREATE TABLE visitors_new ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "name TEXT NOT NULL,"
            "phone TEXT NOT NULL DEFAULT '',"
            "company TEXT NOT NULL DEFAULT '',"
            "license_plate TEXT NOT NULL DEFAULT '',"
            "created_at TEXT NOT NULL,"
            "updated_at TEXT NOT NULL DEFAULT ''"
            ");");
        database.exec(
            "INSERT INTO visitors_new"
            "(id, name, phone, company, license_plate, created_at, updated_at) "
            "SELECT MIN(id), name, phone, MAX(COALESCE(company, '')), '', "
            "       MIN(created_at), MIN(created_at) "
            "FROM visitors GROUP BY name, phone;");
        if (tableExists(database, "visit_records")) {
            database.exec(
                "UPDATE visit_records "
                "SET visitor_id = (SELECT new_id FROM visitor_id_map "
                "                  WHERE old_id = visit_records.visitor_id) "
                "WHERE visitor_id IN (SELECT old_id FROM visitor_id_map);");
        }
        database.exec("DROP TABLE visitors;");
        database.exec("ALTER TABLE visitors_new RENAME TO visitors;");
        database.exec("DROP TABLE IF EXISTS visitor_id_map;");
        database.commit();
    } catch (...) {
        try {
            database.rollback();
        } catch (...) {
        }
        try {
            database.exec("PRAGMA foreign_keys = ON;");
        } catch (...) {
        }
        throw;
    }
    database.exec("PRAGMA foreign_keys = ON;");
}

// 统一访客申请表：去掉证件号，增加车牌；旧数据按姓名 + 手机号保留。
void rebuildVisitorRequestsForFinal(Database& database) {
    if (!tableExists(database, "visitor_requests") ||
        (!columnExists(database, "visitor_requests", "id_card") &&
         columnExists(database, "visitor_requests", "license_plate"))) {
        return;
    }

    database.exec("PRAGMA foreign_keys = OFF;");
    try {
        database.begin();
        database.exec("DROP TABLE IF EXISTS visitor_requests_new;");
        database.exec(
            "CREATE TABLE visitor_requests_new ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "name TEXT NOT NULL,"
            "phone TEXT NOT NULL,"
            "company TEXT NOT NULL DEFAULT '',"
            "license_plate TEXT NOT NULL DEFAULT '',"
            "purpose TEXT NOT NULL,"
            "resident_id INTEGER NOT NULL,"
            "status TEXT NOT NULL DEFAULT 'PENDING' "
            "    CHECK(status IN ('PENDING', 'APPROVED', 'REJECTED')),"
            "reject_reason TEXT NOT NULL DEFAULT '',"
            "visit_record_id INTEGER,"
            "reviewed_by INTEGER,"
            "reviewed_at TEXT NOT NULL DEFAULT '',"
            "submitted_at TEXT NOT NULL,"
            "FOREIGN KEY(resident_id) REFERENCES residents(id),"
            "FOREIGN KEY(visit_record_id) REFERENCES visit_records(id),"
            "FOREIGN KEY(reviewed_by) REFERENCES users(id)"
            ");");
        database.exec(
            "INSERT INTO visitor_requests_new"
            "(id, name, phone, company, license_plate, purpose, resident_id, "
            " status, reject_reason, visit_record_id, reviewed_by, reviewed_at, "
            " submitted_at) "
            "SELECT id, name, phone, COALESCE(company, ''), '', purpose, "
            "       resident_id, status, reject_reason, visit_record_id, "
            "       reviewed_by, reviewed_at, submitted_at "
            "FROM visitor_requests;");
        database.exec(
            "UPDATE visitor_requests_new "
            "SET status = 'REJECTED', reject_reason = '历史重复申请已合并', "
            "    reviewed_at = CASE WHEN reviewed_at = '' "
            "                         THEN submitted_at ELSE reviewed_at END "
            "WHERE status = 'PENDING' AND id NOT IN ("
            "    SELECT MAX(id) FROM visitor_requests_new "
            "    WHERE status = 'PENDING' GROUP BY name, phone);");
        database.exec("DROP TABLE visitor_requests;");
        database.exec(
            "ALTER TABLE visitor_requests_new RENAME TO visitor_requests;");
        database.commit();
    } catch (...) {
        try {
            database.rollback();
        } catch (...) {
        }
        try {
            database.exec("PRAGMA foreign_keys = ON;");
        } catch (...) {
        }
        throw;
    }
    database.exec("PRAGMA foreign_keys = ON;");
}

void ensureVisitLicensePlate(Database& database) {
    if (tableExists(database, "visit_records") &&
        !columnExists(database, "visit_records", "license_plate")) {
        database.exec(
            "ALTER TABLE visit_records "
            "ADD COLUMN license_plate TEXT NOT NULL DEFAULT '';");
    }
}

void dropLegacyBlacklist(Database& database) {
    if (tableExists(database, "blacklist")) {
        database.exec("DROP TABLE blacklist;");
    }
}

// 兼容旧数据库：居民软删除、访客档案按姓名+手机号合并、访客申请表脱敏、
// 车牌字段和异常事件表迁移。必须在执行 schemaSql 之前执行。
void migrateLegacySchema(Database& database) {
    if (tableExists(database, "users") &&
        !columnExists(database, "users", "deleted_at")) {
        database.exec(
            "ALTER TABLE users ADD COLUMN deleted_at TEXT NOT NULL DEFAULT '';");
    }
    if (tableExists(database, "residents") &&
        !columnExists(database, "residents", "deleted_at")) {
        rebuildResidentsForSoftDelete(database);
    }
    ensureVisitLicensePlate(database);
    rebuildVisitorsForFinal(database);
    rebuildVisitorRequestsForFinal(database);
    dropLegacyBlacklist(database);
}

} // namespace

DatabaseSeedResult initializeDatabase(Database& database,
                                      UserService& users,
                                      ResidentService& residents) {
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

    // 示例居民只在全新数据库首次初始化演示账号时创建。
    if (brandNewDatabase &&
        countRows(database, "SELECT COUNT(*) AS c FROM residents;") == 0) {
        residents.addResident("张伟", "1号楼", "1单元", "101", "13800000001");
        residents.addResident("李娜", "2号楼", "2单元", "202", "13800000002");
        residents.addResident("王芳", "3号楼", "1单元", "301", "13800000003");
        result.residentsSeeded = true;
    }

    return result;
}

} // namespace cvs
