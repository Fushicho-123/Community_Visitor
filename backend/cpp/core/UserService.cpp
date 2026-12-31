#include "core/UserService.h"

#include <stdexcept>

#include "core/PasswordHasher.h"
#include "core/TimeUtil.h"

namespace cvs {

Optional<User> UserService::login(const std::string& username,
                                  const std::string& password) {
    auto rows = database_.query(
        "SELECT id, username, role, salt, password_hash, created_at "
        "FROM users WHERE username = ? AND deleted_at = '';",
        {username});
    if (rows.empty()) {
        return Optional<User>();
    }
    const auto& row = rows.front();
    const std::string salt = row.at("salt");
    if (!PasswordHasher::verify(password, salt, row.at("password_hash"))) {
        return Optional<User>();
    }
    User user;
    user.id = std::stoi(row.at("id"));
    user.username = row.at("username");
    user.role = row.at("role");
    user.createdAt = row.at("created_at");
    return user;
}

int UserService::createUser(const std::string& username, const std::string& password,
                            const std::string& role, int operatorId) {
    if (username.empty()) {
        throw std::invalid_argument("用户名不能为空");
    }
    if (password.size() < 6) {
        throw std::invalid_argument("密码长度至少为 6 位");
    }
    if (role != "admin" && role != "guard") {
        throw std::invalid_argument("角色只能是 admin 或 guard");
    }
    if (role == "admin") {
        auto admins = database_.query(
            "SELECT id FROM users WHERE role = 'admin' AND deleted_at = '';");
        if (!admins.empty()) {
            throw std::runtime_error("系统只保留默认管理员账号，其他用户只能是门岗");
        }
    }

    auto existing = database_.query("SELECT id FROM users WHERE username = ?;", {username});
    if (!existing.empty()) {
        throw std::runtime_error("用户名已存在");
    }

    const std::string salt = PasswordHasher::generateSalt();
    const std::string hashed = PasswordHasher::hash(password, salt);
    const int affected = database_.execute(
        "INSERT INTO users(username, password_hash, salt, role, created_at) "
        "VALUES(?, ?, ?, ?, ?);",
        {username, hashed, salt, role, TimeUtil::now()});
    if (affected != 1) {
        throw std::runtime_error("创建用户失败");
    }
    (void)operatorId; // 预留给将来的操作审计表
    return static_cast<int>(database_.lastInsertId());
}

void UserService::updateUser(int userId, const std::string& newUsername,
                             const std::string& newPassword, int operatorId) {
    if (newUsername.empty()) {
        throw std::invalid_argument("用户名不能为空");
    }
    if (userId == operatorId) {
        throw std::runtime_error("当前登录账号请通过修改密码功能修改");
    }
    auto rows = database_.query(
        "SELECT role FROM users WHERE id = ? AND deleted_at = '';", {userId});
    if (rows.empty()) {
        throw std::runtime_error("用户不存在");
    }
    if (rows.front().at("role") == "admin") {
        throw std::runtime_error("默认管理员账号不能在用户管理中修改");
    }
    if (!newPassword.empty() && newPassword.size() < 6) {
        throw std::invalid_argument("密码长度至少为 6 位");
    }
    auto existing = database_.query(
        "SELECT id FROM users WHERE username = ? AND id <> ?;",
        {newUsername, userId});
    if (!existing.empty()) {
        throw std::runtime_error("用户名已存在");
    }

    if (newPassword.empty()) {
        const int affected = database_.execute(
            "UPDATE users SET username = ? WHERE id = ? AND deleted_at = '';",
            {newUsername, userId});
        if (affected != 1) {
            throw std::runtime_error("修改用户失败");
        }
        return;
    }

    const std::string salt = PasswordHasher::generateSalt();
    const std::string hashed = PasswordHasher::hash(newPassword, salt);
    const int affected = database_.execute(
        "UPDATE users SET username = ?, password_hash = ?, salt = ? "
        "WHERE id = ? AND deleted_at = '';",
        {newUsername, hashed, salt, userId});
    if (affected != 1) {
        throw std::runtime_error("修改用户失败");
    }
}

void UserService::deleteUser(int userId, int operatorId) {
    if (userId == operatorId) {
        throw std::runtime_error("不能删除当前登录账号");
    }
    auto rows = database_.query(
        "SELECT role, username FROM users WHERE id = ? AND deleted_at = '';",
        {userId});
    if (rows.empty()) {
        throw std::runtime_error("用户不存在");
    }
    if (rows.front().at("role") == "admin") {
        throw std::runtime_error("默认管理员账号不能删除");
    }

    // 保留用户行，只做软删除，避免破坏历史来访记录中的登记人信息。
    const int affected = database_.execute(
        "UPDATE users SET deleted_at = ? WHERE id = ? AND deleted_at = '';",
        {TimeUtil::now(), userId});
    if (affected != 1) {
        throw std::runtime_error("删除用户失败");
    }
}

std::vector<User> UserService::listUsers() {
    auto rows = database_.query(
        "SELECT id, username, role, created_at FROM users "
        "WHERE deleted_at = '' ORDER BY id;");
    std::vector<User> users;
    users.reserve(rows.size());
    for (const auto& row : rows) {
        User user;
        user.id = std::stoi(row.at("id"));
        user.username = row.at("username");
        user.role = row.at("role");
        user.createdAt = row.at("created_at");
        users.push_back(std::move(user));
    }
    return users;
}

void UserService::changePassword(int userId, const std::string& oldPassword,
                                 const std::string& newPassword) {
    if (newPassword.size() < 6) {
        throw std::invalid_argument("新密码长度至少为 6 位");
    }
    auto rows = database_.query(
        "SELECT salt, password_hash FROM users WHERE id = ? AND deleted_at = '';",
        {userId});
    if (rows.empty()) {
        throw std::runtime_error("用户不存在");
    }
    if (!PasswordHasher::verify(oldPassword, rows.front().at("salt"),
                                rows.front().at("password_hash"))) {
        throw std::runtime_error("原密码不正确");
    }

    const std::string newSalt = PasswordHasher::generateSalt();
    const std::string newHash = PasswordHasher::hash(newPassword, newSalt);
    const int affected = database_.execute(
        "UPDATE users SET password_hash = ?, salt = ? WHERE id = ?;",
        {newHash, newSalt, userId});
    if (affected != 1) {
        throw std::runtime_error("修改密码失败");
    }
}

} // namespace cvs
