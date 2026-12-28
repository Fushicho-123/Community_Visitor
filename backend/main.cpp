// Community Visitor - integrated web demo
// C++ backend (cpp-httplib + nlohmann/json) + SQLite (winsqlite3.dll)
//
// Run:  Community_Visitor.exe [--no-open]
// Open: http://127.0.0.1:8080/

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "httplib.h"
#include "nlohmann/json.hpp"

#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>

#include <cctype>
#include <chrono>
#include <iostream>
#include <map>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using json = nlohmann::json;

namespace {

// ---------------------------------------------------------------------------
// SQLite dynamic loader (Windows' built-in winsqlite3.dll)
// ---------------------------------------------------------------------------

typedef int (*Sqlite3OpenFn)(const char*, void**);
typedef int (*Sqlite3CloseFn)(void*);
typedef const char* (*Sqlite3ErrmsgFn)(void*);
typedef int (*Sqlite3ExecFn)(void*, const char*,
                             int (*)(void*, int, char**, char**), void*, char**);
typedef int (*Sqlite3PrepareFn)(void*, const char*, int, void**, const char**);
typedef int (*Sqlite3BindTextFn)(void*, int, const char*, int, void (*)(void*));
typedef int (*Sqlite3StepFn)(void*);
typedef int (*Sqlite3FinalizeFn)(void*);
typedef const unsigned char* (*Sqlite3ColumnTextFn)(void*, int);
typedef int (*Sqlite3ColumnIntFn)(void*, int);

const int kSqliteOk = 0;
const int kSqliteRow = 100;
const int kSqliteDone = 101;

void (*const kSqliteTransient)(void*) = reinterpret_cast<void (*)(void*)>(-1);

struct SqliteApi {
    HMODULE module = nullptr;
    Sqlite3OpenFn openDb = nullptr;
    Sqlite3CloseFn closeDb = nullptr;
    Sqlite3ErrmsgFn errMsg = nullptr;
    Sqlite3ExecFn execSql = nullptr;
    Sqlite3PrepareFn prepare = nullptr;
    Sqlite3BindTextFn bindText = nullptr;
    Sqlite3StepFn step = nullptr;
    Sqlite3FinalizeFn finalize = nullptr;
    Sqlite3ColumnTextFn columnText = nullptr;
    Sqlite3ColumnIntFn columnInt = nullptr;

    ~SqliteApi() {
        if (module != nullptr) {
            FreeLibrary(module);
        }
    }

    bool load() {
        module = LoadLibraryA("winsqlite3.dll");
        if (module == nullptr) {
            module = LoadLibraryA("C:\\Windows\\System32\\winsqlite3.dll");
        }
        if (module == nullptr) {
            std::cerr << "LoadLibrary winsqlite3.dll failed, error=" << GetLastError() << "\n";
            return false;
        }

        openDb = reinterpret_cast<Sqlite3OpenFn>(GetProcAddress(module, "sqlite3_open"));
        closeDb = reinterpret_cast<Sqlite3CloseFn>(GetProcAddress(module, "sqlite3_close"));
        errMsg = reinterpret_cast<Sqlite3ErrmsgFn>(GetProcAddress(module, "sqlite3_errmsg"));
        execSql = reinterpret_cast<Sqlite3ExecFn>(GetProcAddress(module, "sqlite3_exec"));
        prepare = reinterpret_cast<Sqlite3PrepareFn>(GetProcAddress(module, "sqlite3_prepare_v2"));
        bindText = reinterpret_cast<Sqlite3BindTextFn>(GetProcAddress(module, "sqlite3_bind_text"));
        step = reinterpret_cast<Sqlite3StepFn>(GetProcAddress(module, "sqlite3_step"));
        finalize = reinterpret_cast<Sqlite3FinalizeFn>(GetProcAddress(module, "sqlite3_finalize"));
        columnText = reinterpret_cast<Sqlite3ColumnTextFn>(GetProcAddress(module, "sqlite3_column_text"));
        columnInt = reinterpret_cast<Sqlite3ColumnIntFn>(GetProcAddress(module, "sqlite3_column_int"));

        if (openDb == nullptr || closeDb == nullptr || errMsg == nullptr || execSql == nullptr ||
            prepare == nullptr || bindText == nullptr || step == nullptr || finalize == nullptr ||
            columnText == nullptr || columnInt == nullptr) {
            std::cerr << "Required sqlite3 functions were not found.\n";
            return false;
        }
        return true;
    }
};

// ---------------------------------------------------------------------------
// Utility: HEX, random data, password hashing (PBKDF2-HMAC-SHA256)
// ---------------------------------------------------------------------------

std::string hexEncode(const unsigned char* data, std::size_t length) {
    static const char* kDigits = "0123456789abcdef";
    std::string out;
    out.resize(length * 2);
    for (std::size_t i = 0; i < length; ++i) {
        out[i * 2] = kDigits[(data[i] >> 4) & 0x0f];
        out[i * 2 + 1] = kDigits[data[i] & 0x0f];
    }
    return out;
}

std::string randomHex(std::size_t byteCount) {
    std::vector<unsigned char> buffer(byteCount);
    const NTSTATUS status = BCryptGenRandom(nullptr, buffer.data(),
                                            static_cast<ULONG>(buffer.size()),
                                            BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (status < 0) {
        throw std::runtime_error("BCryptGenRandom failed");
    }
    return hexEncode(buffer.data(), buffer.size());
}

std::string derivePasswordHash(const std::string& password, const std::string& salt) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM,
                                                  nullptr, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (status < 0) {
        throw std::runtime_error("BCryptOpenAlgorithmProvider failed");
    }

    unsigned char digest[32] = {};
    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        reinterpret_cast<PUCHAR>(const_cast<char*>(password.data())),
        static_cast<ULONG>(password.size()),
        reinterpret_cast<PUCHAR>(const_cast<char*>(salt.data())),
        static_cast<ULONG>(salt.size()),
        10000,
        digest,
        static_cast<ULONG>(sizeof(digest)),
        0);
    BCryptCloseAlgorithmProvider(algorithm, 0);

    if (status < 0) {
        throw std::runtime_error("BCryptDeriveKeyPBKDF2 failed");
    }
    return hexEncode(digest, sizeof(digest));
}

bool constantTimeEquals(const std::string& left, const std::string& right) {
    if (left.size() != right.size()) {
        return false;
    }
    unsigned char diff = 0;
    for (std::size_t i = 0; i < left.size(); ++i) {
        diff = static_cast<unsigned char>(diff | (static_cast<unsigned char>(left[i]) ^
                                                  static_cast<unsigned char>(right[i])));
    }
    return diff == 0;
}

// SQLite and cpp-httplib expect UTF-8 paths, while Win32 *W APIs use UTF-16.
// Keep path discovery in UTF-16 and convert at the library boundaries.
std::string wideToUtf8(const std::wstring& wideText) {
    if (wideText.empty()) {
        return std::string();
    }

    const int utf8Length = WideCharToMultiByte(
        CP_UTF8, 0, wideText.data(), static_cast<int>(wideText.size()),
        nullptr, 0, nullptr, nullptr);
    if (utf8Length <= 0) {
        throw std::runtime_error("WideCharToMultiByte(CP_UTF8) failed");
    }

    std::string utf8Text(static_cast<std::size_t>(utf8Length), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, wideText.data(),
                            static_cast<int>(wideText.size()),
                            &utf8Text[0], utf8Length, nullptr, nullptr) <= 0) {
        throw std::runtime_error("WideCharToMultiByte(CP_UTF8) failed");
    }
    return utf8Text;
}

// ---------------------------------------------------------------------------
// User database
// ---------------------------------------------------------------------------

struct UserRecord {
    int id = 0;
    std::string username;
    std::string passwordHash;
    std::string salt;
    std::string role;
};

enum class CreateUserResult {
    Ok,
    UsernameTaken,
    Error,
};

class AuthDatabase {
public:
    AuthDatabase(SqliteApi& api, const std::string& path)
        : api_(api), path_(path) {}

    ~AuthDatabase() {
        if (db_ != nullptr) {
            api_.closeDb(db_);
            db_ = nullptr;
        }
    }

    bool initialize(std::string& error) {
        // The caller passes an already UTF-8 encoded path for SQLite.
        if (api_.openDb(path_.c_str(), &db_) != kSqliteOk) {
            error = lastError();
            return false;
        }

        const char* sql[] = {
            "PRAGMA foreign_keys = ON;",
            "PRAGMA journal_mode = WAL;",
            "CREATE TABLE IF NOT EXISTS users ("
            "id INTEGER PRIMARY KEY AUTOINCREMENT, "
            "username TEXT NOT NULL COLLATE NOCASE UNIQUE, "
            "password_hash TEXT NOT NULL, "
            "salt TEXT NOT NULL, "
            "role TEXT NOT NULL DEFAULT 'user' CHECK(role IN ('admin','guard','user')), "
            "created_at TEXT NOT NULL);",
        };

        for (const char* statement : sql) {
            if (api_.execSql(db_, statement, nullptr, nullptr, nullptr) != kSqliteOk) {
                error = lastError();
                return false;
            }
        }

        if (!seedUser("admin", "admin123", "admin", error) ||
            !seedUser("guard", "guard123", "guard", error)) {
            return false;
        }
        return true;
    }

    CreateUserResult createUser(const std::string& username,
                                const std::string& password,
                                const std::string& role,
                                std::string& error) {
        std::string salt;
        std::string hash;
        try {
            salt = randomHex(16);
            hash = derivePasswordHash(password, salt);
        } catch (const std::exception& ex) {
            error = ex.what();
            return CreateUserResult::Error;
        }

        std::lock_guard<std::mutex> lock(mutex_);
        void* statement = nullptr;
        const char* sql =
            "INSERT INTO users(username, password_hash, salt, role, created_at) "
            "VALUES (?, ?, ?, ?, datetime('now'));";
        if (api_.prepare(db_, sql, -1, &statement, nullptr) != kSqliteOk) {
            error = lastError();
            return CreateUserResult::Error;
        }

        if (api_.bindText(statement, 1, username.c_str(),
                          static_cast<int>(username.size()), kSqliteTransient) != kSqliteOk ||
            api_.bindText(statement, 2, hash.c_str(),
                          static_cast<int>(hash.size()), kSqliteTransient) != kSqliteOk ||
            api_.bindText(statement, 3, salt.c_str(),
                          static_cast<int>(salt.size()), kSqliteTransient) != kSqliteOk ||
            api_.bindText(statement, 4, role.c_str(),
                          static_cast<int>(role.size()), kSqliteTransient) != kSqliteOk) {
            api_.finalize(statement);
            error = lastError();
            return CreateUserResult::Error;
        }

        const int rc = api_.step(statement);
        api_.finalize(statement);
        if (rc == kSqliteDone) {
            return CreateUserResult::Ok;
        }

        error = lastError();
        if (error.find("UNIQUE") != std::string::npos) {
            return CreateUserResult::UsernameTaken;
        }
        return CreateUserResult::Error;
    }

    bool findUser(const std::string& username, UserRecord& user) {
        std::lock_guard<std::mutex> lock(mutex_);
        void* statement = nullptr;
        const char* sql =
            "SELECT id, username, password_hash, salt, role FROM users "
            "WHERE username = ? COLLATE NOCASE;";
        if (api_.prepare(db_, sql, -1, &statement, nullptr) != kSqliteOk) {
            lastError();
            return false;
        }

        if (api_.bindText(statement, 1, username.c_str(),
                          static_cast<int>(username.size()), kSqliteTransient) != kSqliteOk) {
            api_.finalize(statement);
            lastError();
            return false;
        }

        bool found = false;
        if (api_.step(statement) == kSqliteRow) {
            user.id = api_.columnInt(statement, 0);
            user.username = readText(statement, 1);
            user.passwordHash = readText(statement, 2);
            user.salt = readText(statement, 3);
            user.role = readText(statement, 4);
            found = true;
        }
        api_.finalize(statement);
        return found;
    }

    bool verifyLogin(const std::string& username,
                     const std::string& password,
                     UserRecord& user) {
        UserRecord found;
        if (!findUser(username, found)) {
            return false;
        }
        try {
            const std::string hash = derivePasswordHash(password, found.salt);
            if (!constantTimeEquals(hash, found.passwordHash)) {
                return false;
            }
        } catch (const std::exception&) {
            return false;
        }
        user = found;
        return true;
    }

    bool countUsers(int& count) {
        std::lock_guard<std::mutex> lock(mutex_);
        void* statement = nullptr;
        if (api_.prepare(db_, "SELECT COUNT(*) FROM users;", -1, &statement, nullptr) != kSqliteOk) {
            lastError();
            return false;
        }
        bool ok = false;
        if (api_.step(statement) == kSqliteRow) {
            count = api_.columnInt(statement, 0);
            ok = true;
        }
        api_.finalize(statement);
        return ok;
    }

private:
    std::string readText(void* statement, int column) {
        const unsigned char* text = api_.columnText(statement, column);
        return text != nullptr ? reinterpret_cast<const char*>(text) : std::string();
    }

    std::string lastError() const {
        return db_ != nullptr ? std::string(api_.errMsg(db_)) : std::string("database not opened");
    }

    bool seedUser(const std::string& username,
                  const std::string& password,
                  const std::string& role,
                  std::string& error) {
        std::string ignored;
        const CreateUserResult result = createUser(username, password, role, ignored);
        if (result == CreateUserResult::Error) {
            error = ignored;
            return false;
        }
        return true;
    }

    SqliteApi& api_;
    std::string path_;
    void* db_ = nullptr;
    std::mutex mutex_;
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

struct SessionData {
    int id = 0;
    std::string username;
    std::string role;
};

bool fileExists(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

bool directoryExists(const std::wstring& path) {
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

std::wstring parentDirectory(std::wstring path) {
    while (!path.empty() && (path.back() == L'\\' || path.back() == L'/')) {
        path.pop_back();
    }
    const std::size_t pos = path.find_last_of(L"\\/");
    if (pos == std::wstring::npos) {
        return std::wstring();
    }
    return path.substr(0, pos);
}

std::wstring currentDirectory() {
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = GetCurrentDirectoryW(MAX_PATH, buffer);
    return length > 0 ? std::wstring(buffer) : std::wstring();
}

std::wstring executableDirectory() {
    wchar_t buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return std::wstring();
    }
    std::wstring fullPath(buffer);
    const std::size_t pos = fullPath.find_last_of(L"\\/");
    return pos == std::wstring::npos ? std::wstring() : fullPath.substr(0, pos);
}

// Find the project folder by searching for frontend/dist/index.html, starting
// from the current directory and the executable's directory, then walking upwards.
std::wstring findProjectRoot() {
    std::vector<std::wstring> seeds;
    const std::wstring cwd = currentDirectory();
    if (!cwd.empty()) {
        seeds.push_back(cwd);
    }
    const std::wstring exeDir = executableDirectory();
    if (!exeDir.empty()) {
        seeds.push_back(exeDir);
    }

    for (const std::wstring& seed : seeds) {
        std::wstring directory = seed;
        for (int depth = 0; depth < 5; ++depth) {
            if (fileExists(directory + L"\\frontend\\dist\\index.html")) {
                return directory;
            }
            const std::wstring parent = parentDirectory(directory);
            if (parent.empty() || parent == directory) {
                break;
            }
            directory = parent;
        }
    }
    return std::wstring();
}

void sendJson(httplib::Response& response, const json& body, int status = 200) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
}

void sendError(httplib::Response& response, int status, const std::string& message) {
    sendJson(response, json{{"code", status}, {"message", message}}, status);
}

bool parseJsonBody(const httplib::Request& request, json& body) {
    try {
        body = json::parse(request.body);
        return body.is_object();
    } catch (const std::exception&) {
        return false;
    }
}

bool readString(const json& body, const char* key, std::string& value) {
    if (!body.is_object()) {
        return false;
    }
    const json::const_iterator it = body.find(key);
    if (it == body.end() || !it->is_string()) {
        return false;
    }
    value = it->get<std::string>();
    return true;
}

bool validUsername(const std::string& username) {
    if (username.size() < 3 || username.size() > 20) {
        return false;
    }
    for (std::string::const_iterator it = username.begin(); it != username.end(); ++it) {
        const unsigned char ch = static_cast<unsigned char>(*it);
        if (!std::isalnum(ch) && *it != '_') {
            return false;
        }
    }
    return true;
}

bool validPassword(const std::string& password) {
    return password.size() >= 6 && password.size() <= 64;
}

std::string bearerToken(const httplib::Request& request) {
    const std::string header = request.get_header_value("Authorization");
    const std::string prefix = "Bearer ";
    if (header.size() <= prefix.size()) {
        return std::string();
    }
    if (header.compare(0, prefix.size(), prefix) != 0) {
        return std::string();
    }
    return header.substr(prefix.size());
}

json userToJson(const SessionData& user) {
    return json{{"id", user.id}, {"username", user.username}, {"role", user.role}};
}

}  // namespace

int main(int argc, char** argv) {
    bool autoOpen = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--no-open") {
            autoOpen = false;
        }
    }

    SetConsoleOutputCP(CP_UTF8);

    const std::wstring projectRoot = findProjectRoot();
    if (projectRoot.empty()) {
        std::cerr << "Cannot find frontend\\dist\\index.html. Run the frontend build first.\n";
        return 1;
    }
    const std::wstring webRootWide = projectRoot + L"\\frontend\\dist";
    const std::wstring databaseDirectoryWide = projectRoot + L"\\database";
    if (!directoryExists(databaseDirectoryWide) &&
        !CreateDirectoryW(databaseDirectoryWide.c_str(), nullptr)) {
        std::cerr << "Cannot create database directory.\n";
        return 7;
    }
    const std::wstring databasePathWide = databaseDirectoryWide + L"\\community_visitor.db";

    std::string webRoot;
    std::string databasePath;
    try {
        webRoot = wideToUtf8(webRootWide);
        databasePath = wideToUtf8(databasePathWide);
    } catch (const std::exception& ex) {
        std::cerr << "Path conversion failed: " << ex.what() << "\n";
        return 7;
    }

    SqliteApi sqlite;
    if (!sqlite.load()) {
        return 2;
    }

    AuthDatabase database(sqlite, databasePath);
    std::string error;
    if (!database.initialize(error)) {
        std::cerr << "Database initialization failed: " << error << "\n";
        return 3;
    }

    httplib::Server server;
    std::map<std::string, SessionData> sessions;
    std::mutex sessionsMutex;

    server.Get("/api/health", [&](const httplib::Request&, httplib::Response& response) {
        int users = 0;
        if (!database.countUsers(users)) {
            sendError(response, 500, "数据库连接失败");
            return;
        }
        sendJson(response, json{
            {"code", 0},
            {"message", "ok"},
            {"data", json{{"database", "database/community_visitor.db"}, {"users", users}}},
        });
    });

    server.Post("/api/register", [&](const httplib::Request& request,
                                     httplib::Response& response) {
        json body;
        if (!parseJsonBody(request, body)) {
            sendError(response, 400, "请求格式错误");
            return;
        }

        std::string username;
        std::string password;
        if (!readString(body, "username", username) ||
            !readString(body, "password", password)) {
            sendError(response, 400, "请输入用户名和密码");
            return;
        }
        if (!validUsername(username)) {
            sendError(response, 400, "用户名需为 3-20 位字母、数字或下划线");
            return;
        }
        if (!validPassword(password)) {
            sendError(response, 400, "密码长度需为 6-64 位");
            return;
        }

        std::string createError;
        const CreateUserResult result = database.createUser(username, password, "user", createError);
        if (result == CreateUserResult::UsernameTaken) {
            sendError(response, 409, "用户名已存在");
            return;
        }
        if (result != CreateUserResult::Ok) {
            std::cerr << "register failed: " << createError << "\n";
            sendError(response, 500, "注册失败");
            return;
        }
        sendJson(response, json{{"code", 0}, {"message", "注册成功"}});
    });

    server.Post("/api/login", [&](const httplib::Request& request,
                                  httplib::Response& response) {
        json body;
        if (!parseJsonBody(request, body)) {
            sendError(response, 400, "请求格式错误");
            return;
        }

        std::string username;
        std::string password;
        if (!readString(body, "username", username) ||
            !readString(body, "password", password)) {
            sendError(response, 400, "请输入用户名和密码");
            return;
        }

        UserRecord user;
        if (!database.verifyLogin(username, password, user)) {
            sendError(response, 401, "用户名或密码错误");
            return;
        }

        std::string token;
        try {
            token = randomHex(32);
        } catch (const std::exception&) {
            sendError(response, 500, "登录失败");
            return;
        }

        SessionData session;
        session.id = user.id;
        session.username = user.username;
        session.role = user.role;
        {
            std::lock_guard<std::mutex> lock(sessionsMutex);
            sessions[token] = session;
        }

        sendJson(response, json{
            {"code", 0},
            {"message", "ok"},
            {"data", json{{"token", token}, {"user", userToJson(session)}}},
        });
    });

    server.Get("/api/me", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string token = bearerToken(request);
        if (token.empty()) {
            sendError(response, 401, "未登录");
            return;
        }

        SessionData session;
        {
            std::lock_guard<std::mutex> lock(sessionsMutex);
            const std::map<std::string, SessionData>::iterator it = sessions.find(token);
            if (it == sessions.end()) {
                sendError(response, 401, "登录已失效");
                return;
            }
            session = it->second;
        }
        sendJson(response, json{{"code", 0}, {"message", "ok"}, {"data", userToJson(session)}});
    });

    server.Post("/api/logout", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string token = bearerToken(request);
        if (!token.empty()) {
            std::lock_guard<std::mutex> lock(sessionsMutex);
            sessions.erase(token);
        }
        sendJson(response, json{{"code", 0}, {"message", "ok"}});
    });

    if (!server.set_mount_point("/", webRoot)) {
        std::cerr << "Cannot mount web root: " << webRoot << "\n";
        return 4;
    }

    if (!server.bind_to_port("127.0.0.1", 8080)) {
        std::cerr << "Failed to bind 127.0.0.1:8080. Is the port already in use?\n";
        return 5;
    }

    std::cout << "Community Visitor web server started.\n";
    std::cout << "Database: " << databasePath << "\n";
    std::cout << "Web root: " << webRoot << "\n";
    std::cout << "Open: http://127.0.0.1:8080/\n";
    std::cout << "Default accounts: admin/admin123, guard/guard123\n";

    if (autoOpen) {
        std::thread([]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(700));
            ShellExecuteA(nullptr, "open", "http://127.0.0.1:8080/",
                          nullptr, nullptr, SW_SHOWNORMAL);
        }).detach();
    }

    const bool served = server.listen_after_bind();
    if (!served) {
        std::cerr << "Server stopped with an error.\n";
        return 6;
    }
    return 0;
}
