#include "core/PasswordHasher.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace cvs {

namespace {
std::string toHex(std::uint64_t value) {
    std::ostringstream out;
    out << std::hex << std::setw(16) << std::setfill('0') << value;
    return out.str();
}

std::uint64_t fnv1a(std::uint64_t hash, const std::string& text) {
    constexpr std::uint64_t prime = 1099511628211ULL;
    for (unsigned char c : text) {
        hash ^= static_cast<std::uint64_t>(c);
        hash *= prime;
    }
    return hash;
}
} // namespace

std::string PasswordHasher::generateSalt() {
    std::random_device device;
    const auto seed = static_cast<std::uint64_t>(device()) ^
                      static_cast<std::uint64_t>(
                          std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::mt19937_64 generator(seed);
    return toHex(generator());
}

std::string PasswordHasher::hash(const std::string& password, const std::string& salt) {
    constexpr std::uint64_t offsetBasis = 1469598103934665603ULL;
    std::uint64_t hashValue = offsetBasis;
    // 迭代 2048 轮刻意拉长计算时间，降低离线暴力尝试的速度。
    // 正式系统仍应使用专用 KDF，而不是自己手写哈希。
    for (int round = 0; round < 2048; ++round) {
        hashValue = fnv1a(hashValue, salt);
        hashValue = fnv1a(hashValue, password);
        hashValue = fnv1a(hashValue, toHex(hashValue));
    }
    return toHex(hashValue);
}

bool PasswordHasher::verify(const std::string& password, const std::string& salt,
                            const std::string& expectedHash) {
    return hash(password, salt) == expectedHash;
}

} // namespace cvs
