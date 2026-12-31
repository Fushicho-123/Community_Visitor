#pragma once

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "core/SqliteApi.h"

namespace cvs {

// SQL 参数：支持整数、字符串和 NULL。使用带类型的参数并配合
// sqlite3_bind_* 是防止 SQL 注入的关键。
struct SqlParam {
    enum class Type { Null, Integer, Text };

    Type type = Type::Null;
    int intValue = 0;
    std::string textValue;

    SqlParam() = default;
    SqlParam(const char* value) : type(Type::Text), textValue(value) {}
    SqlParam(std::string value) : type(Type::Text), textValue(std::move(value)) {}
    SqlParam(int value) : type(Type::Integer), intValue(value) {}

    static SqlParam null() { return {}; }
};

using DbRow = std::map<std::string, std::string>;

// 数据库访问封装：
// - 统一异常；业务层无需直接操作 sqlite3*。
// - 所有 SQL 参数都通过绑定传入，避免拼接字符串。
// - 提供事务接口，保证“建立访客档案 + 写入来访记录”等组合操作的原子性。
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    // 执行无参数、可包含多条语句的 SQL（建表、PRAGMA、事务控制）。
    void exec(const std::string& sql);

    // 执行 INSERT/UPDATE/DELETE，返回受影响行数。
    int execute(const std::string& sql, const std::vector<SqlParam>& params = {});

    // 执行 SELECT，返回“列名 -> 文本值”的行集合。
    std::vector<DbRow> query(const std::string& sql, const std::vector<SqlParam>& params = {});

    long long lastInsertId() const;
    int changes() const;

    void begin();
    void commit();
    void rollback();

private:
    sqlite3* db_ = nullptr;

    sqlite3_stmt* prepare(const std::string& sql);
    void bindParams(sqlite3_stmt* stmt, const std::vector<SqlParam>& params);
};

} // namespace cvs
