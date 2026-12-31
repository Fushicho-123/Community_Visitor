#pragma once

#include <string>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"
#include "util/Optional.h"

namespace cvs {

// 用户与认证模块：登录、创建账号、修改账号、软删除账号、修改密码。
class UserService {
public:
    explicit UserService(Database& database) : database_(database) {}

    Optional<User> login(const std::string& username, const std::string& password);
    int createUser(const std::string& username, const std::string& password,
                   const std::string& role, int operatorId);
    void updateUser(int userId, const std::string& newUsername,
                    const std::string& newPassword, int operatorId);
    void deleteUser(int userId, int operatorId);
    std::vector<User> listUsers();
    void changePassword(int userId, const std::string& oldPassword,
                        const std::string& newPassword);

private:
    Database& database_;
};

} // namespace cvs
