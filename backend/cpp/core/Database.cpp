#include "core/Database.h"

#include <stdexcept>
#include <utility>

#include "util/PathUtil.h"

namespace cvs {

namespace {
const db::SqliteDestructor kSqliteTransient = reinterpret_cast<db::SqliteDestructor>(-1);

std::string sqliteError(sqlite3* db) {
    auto& api = db::SqliteApi::instance();
    const char* message = db ? api.errmsg(db) : nullptr;
    return message ? std::string(message) : std::string("unknown SQLite error");
}
} // namespace

Database::Database(const std::string& path) {
    PathUtil::ensureParentDirectory(path);

    auto& api = db::SqliteApi::instance();
    // SQLite 按 UTF-8 解释路径；老版本控制台传入的系统路径是 ANSI/GBK，
    // 这里统一转换，避免中文项目目录下出现 unable to open database file。
    const std::string openPath = PathUtil::toUtf8(path);
    int rc = api.open_v2(openPath.c_str(), &db_, db::kOpenReadWrite | db::kOpenCreate, nullptr);
    if (rc != db::kSqliteOk) {
        std::string message = sqliteError(db_);
        if (db_) {
            api.close(db_);
            db_ = nullptr;
        }
        throw std::runtime_error("打开数据库失败: " + message);
    }

    api.busy_timeout(db_, 5000);
    // 外键约束在 SQLite 中需要连接级开启，否则 DELETE/UPDATE 可能绕过引用完整性。
    exec("PRAGMA foreign_keys = ON;");
    // WAL 让读写并发更好，也便于后续扩展后台服务。单机演示同样适用。
    exec("PRAGMA journal_mode = WAL;");
}

Database::~Database() {
    if (db_) {
        db::SqliteApi::instance().close(db_);
        db_ = nullptr;
    }
}

void Database::exec(const std::string& sql) {
    auto& api = db::SqliteApi::instance();
    char* error = nullptr;
    int rc = api.exec(db_, sql.c_str(), nullptr, nullptr, &error);
    if (rc != db::kSqliteOk) {
        std::string message = error ? error : sqliteError(db_);
        if (error) {
            api.free_mem(error);
        }
        throw std::runtime_error("SQL 执行失败: " + message);
    }
}

sqlite3_stmt* Database::prepare(const std::string& sql) {
    auto& api = db::SqliteApi::instance();
    sqlite3_stmt* stmt = nullptr;
    int rc = api.prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    if (rc != db::kSqliteOk) {
        throw std::runtime_error("SQL 预处理失败: " + sqliteError(db_));
    }
    return stmt;
}

void Database::bindParams(sqlite3_stmt* stmt, const std::vector<SqlParam>& params) {
    auto& api = db::SqliteApi::instance();
    for (std::size_t i = 0; i < params.size(); ++i) {
        const int index = static_cast<int>(i) + 1;
        const SqlParam& param = params[i];
        int rc = db::kSqliteOk;
        if (param.type == SqlParam::Type::Null) {
            rc = api.bind_null(stmt, index);
        } else if (param.type == SqlParam::Type::Integer) {
            rc = api.bind_int(stmt, index, param.intValue);
        } else {
            // SQLITE_TRANSIENT 让 SQLite 复制字符串，调用方无需保证缓冲区寿命。
            rc = api.bind_text(stmt, index, param.textValue.c_str(),
                               static_cast<int>(param.textValue.size()), kSqliteTransient);
        }
        if (rc != db::kSqliteOk) {
            throw std::runtime_error("SQL 参数绑定失败: " + sqliteError(db_));
        }
    }
}

int Database::execute(const std::string& sql, const std::vector<SqlParam>& params) {
    auto& api = db::SqliteApi::instance();
    sqlite3_stmt* stmt = prepare(sql);
    try {
        bindParams(stmt, params);
        int rc = api.step(stmt);
        if (rc != db::kSqliteDone) {
            throw std::runtime_error("SQL 执行失败: " + sqliteError(db_));
        }
    } catch (...) {
        api.finalize(stmt);
        throw;
    }
    api.finalize(stmt);
    return api.changes(db_);
}

std::vector<DbRow> Database::query(const std::string& sql, const std::vector<SqlParam>& params) {
    auto& api = db::SqliteApi::instance();
    sqlite3_stmt* stmt = prepare(sql);
    std::vector<DbRow> rows;
    try {
        bindParams(stmt, params);
        const int columnCount = api.column_count(stmt);
        std::vector<std::string> names;
        names.reserve(static_cast<std::size_t>(columnCount));
        for (int i = 0; i < columnCount; ++i) {
            const char* name = api.column_name(stmt, i);
            names.emplace_back(name ? name : "");
        }

        int rc = db::kSqliteOk;
        while ((rc = api.step(stmt)) == db::kSqliteRow) {
            DbRow row;
            for (int i = 0; i < columnCount; ++i) {
                const unsigned char* text = api.column_text(stmt, i);
                row[names[static_cast<std::size_t>(i)]] =
                    text ? reinterpret_cast<const char*>(text) : std::string();
            }
            rows.push_back(std::move(row));
        }
        if (rc != db::kSqliteDone) {
            throw std::runtime_error("SQL 查询失败: " + sqliteError(db_));
        }
    } catch (...) {
        api.finalize(stmt);
        throw;
    }
    api.finalize(stmt);
    return rows;
}

long long Database::lastInsertId() const {
    return db::SqliteApi::instance().last_insert_rowid(db_);
}

int Database::changes() const {
    return db::SqliteApi::instance().changes(db_);
}

void Database::begin() { exec("BEGIN;"); }
void Database::commit() { exec("COMMIT;"); }
void Database::rollback() { exec("ROLLBACK;"); }

} // namespace cvs
