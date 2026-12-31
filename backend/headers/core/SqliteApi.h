#pragma once

#include <string>

// SQLite 的 C 接口使用全局的结构体名；这里只做前向声明。
struct sqlite3;
struct sqlite3_stmt;

namespace cvs {
namespace db {

using SqliteDestructor = void (*)(void*);
using SqliteExecCallback = int (*)(void*, int, char**, char**);

constexpr int kSqliteOk = 0;
constexpr int kSqliteRow = 100;
constexpr int kSqliteDone = 101;
constexpr int kOpenReadWrite = 0x00000002;
constexpr int kOpenCreate = 0x00000004;

// SqliteApi 是一个很薄的运行时加载器。
// 目的：Windows 上直接使用系统自带 winsqlite3.dll，Linux 上加载
// libsqlite3.so.0，避免学校机房里为了“能跑起来”反复安装开发库。
// 业务代码不会感知文件路径或动态库，只通过 Database 使用 SQL。
class SqliteApi {
public:
    static SqliteApi& instance();

    int (*open_v2)(const char*, sqlite3**, int, const char*) = nullptr;
    int (*close)(sqlite3*) = nullptr;
    const char* (*errmsg)(sqlite3*) = nullptr;
    int (*exec)(sqlite3*, const char*, SqliteExecCallback, void*, char**) = nullptr;
    void (*free_mem)(void*) = nullptr;
    int (*prepare_v2)(sqlite3*, const char*, int, sqlite3_stmt**, const char**) = nullptr;
    int (*bind_text)(sqlite3_stmt*, int, const char*, int, SqliteDestructor) = nullptr;
    int (*bind_int)(sqlite3_stmt*, int, int) = nullptr;
    int (*bind_null)(sqlite3_stmt*, int) = nullptr;
    int (*reset)(sqlite3_stmt*) = nullptr;
    int (*step)(sqlite3_stmt*) = nullptr;
    int (*finalize)(sqlite3_stmt*) = nullptr;
    const unsigned char* (*column_text)(sqlite3_stmt*, int) = nullptr;
    int (*column_int)(sqlite3_stmt*, int) = nullptr;
    int (*column_count)(sqlite3_stmt*) = nullptr;
    const char* (*column_name)(sqlite3_stmt*, int) = nullptr;
    long long (*last_insert_rowid)(sqlite3*) = nullptr;
    int (*changes)(sqlite3*) = nullptr;
    int (*busy_timeout)(sqlite3*, int) = nullptr;
    const char* (*libversion)() = nullptr;

private:
    SqliteApi();
    void load();
    void* handle_ = nullptr;
};

} // namespace db
} // namespace cvs
