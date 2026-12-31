#include "core/SqliteApi.h"

#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace cvs {
namespace db {

// 某些编译器会把 FARPROC 转函数指针当作“不兼容转换”，这里仅对加载器局部屏蔽。
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#endif

SqliteApi& SqliteApi::instance() {
    static SqliteApi api;
    return api;
}

SqliteApi::SqliteApi() {
    load();
}

template <typename T>
static T loadSymbol(void* handle, const char* name) {
#ifdef _WIN32
    FARPROC proc = GetProcAddress(reinterpret_cast<HMODULE>(handle), name);
    if (!proc) {
        throw std::runtime_error(std::string("SQLite 缺少函数: ") + name);
    }
    return reinterpret_cast<T>(proc);
#else
    void* proc = dlsym(handle, name);
    if (!proc) {
        throw std::runtime_error(std::string("SQLite 缺少函数: ") + name);
    }
    return reinterpret_cast<T>(proc);
#endif
}

void SqliteApi::load() {
#ifdef _WIN32
    handle_ = reinterpret_cast<void*>(LoadLibraryA("winsqlite3.dll"));
    if (!handle_) {
        handle_ = reinterpret_cast<void*>(LoadLibraryA("sqlite3.dll"));
    }
#else
    handle_ = dlopen("libsqlite3.so.0", RTLD_NOW);
    if (!handle_) {
        handle_ = dlopen("libsqlite3.so", RTLD_NOW);
    }
#endif
    if (!handle_) {
        throw std::runtime_error(
            "无法加载 SQLite 动态库。Windows 应使用系统 winsqlite3.dll；"
            "Linux 请安装 libsqlite3（例如 sqlite3 libsqlite3-dev）。");
    }

    open_v2 = loadSymbol<decltype(open_v2)>(handle_, "sqlite3_open_v2");
    close = loadSymbol<decltype(close)>(handle_, "sqlite3_close");
    errmsg = loadSymbol<decltype(errmsg)>(handle_, "sqlite3_errmsg");
    exec = loadSymbol<decltype(exec)>(handle_, "sqlite3_exec");
    free_mem = loadSymbol<decltype(free_mem)>(handle_, "sqlite3_free");
    prepare_v2 = loadSymbol<decltype(prepare_v2)>(handle_, "sqlite3_prepare_v2");
    bind_text = loadSymbol<decltype(bind_text)>(handle_, "sqlite3_bind_text");
    bind_int = loadSymbol<decltype(bind_int)>(handle_, "sqlite3_bind_int");
    bind_null = loadSymbol<decltype(bind_null)>(handle_, "sqlite3_bind_null");
    reset = loadSymbol<decltype(reset)>(handle_, "sqlite3_reset");
    step = loadSymbol<decltype(step)>(handle_, "sqlite3_step");
    finalize = loadSymbol<decltype(finalize)>(handle_, "sqlite3_finalize");
    column_text = loadSymbol<decltype(column_text)>(handle_, "sqlite3_column_text");
    column_int = loadSymbol<decltype(column_int)>(handle_, "sqlite3_column_int");
    column_count = loadSymbol<decltype(column_count)>(handle_, "sqlite3_column_count");
    column_name = loadSymbol<decltype(column_name)>(handle_, "sqlite3_column_name");
    last_insert_rowid = loadSymbol<decltype(last_insert_rowid)>(handle_, "sqlite3_last_insert_rowid");
    changes = loadSymbol<decltype(changes)>(handle_, "sqlite3_changes");
    busy_timeout = loadSymbol<decltype(busy_timeout)>(handle_, "sqlite3_busy_timeout");
    libversion = loadSymbol<decltype(libversion)>(handle_, "sqlite3_libversion");
}

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

} // namespace db
} // namespace cvs
