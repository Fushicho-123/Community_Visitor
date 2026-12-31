#pragma once

#include <string>

namespace cvs {

// 教学项目使用的“加盐慢哈希”演示实现（FNV-1a 迭代）。
// 它不是密码学安全算法，生产项目应换成 Argon2 / bcrypt / scrypt；
// 扩展指南里会专门说明这一点。
class PasswordHasher {
public:
    static std::string generateSalt();
    static std::string hash(const std::string& password, const std::string& salt);
    static bool verify(const std::string& password, const std::string& salt,
                       const std::string& expectedHash);
};

} // namespace cvs
