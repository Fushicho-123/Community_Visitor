#pragma once

#include <string>

namespace cvs {

// 成员一阶段只包含账号与权限模型；居民、访客、来访和异常事件模型由后续成员加入。
struct User {
    int id = 0;
    std::string username;
    std::string role;       // admin / guard
    std::string createdAt;
};

inline std::string roleLabel(const std::string& role) {
    if (role == "admin") return "管理员";
    if (role == "guard") return "门岗";
    return role;
}

} // namespace cvs
