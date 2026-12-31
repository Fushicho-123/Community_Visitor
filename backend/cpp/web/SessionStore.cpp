#include "web/SessionStore.h"

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace cvs {
namespace web {

std::string SessionStore::generateToken() {
    std::random_device device;
    const std::uint64_t seed =
        (static_cast<std::uint64_t>(device()) << 32) ^
        static_cast<std::uint64_t>(device()) ^
        static_cast<std::uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count());
    std::mt19937_64 generator(seed);

    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (int i = 0; i < 4; ++i) {
        out << std::setw(16) << generator();
    }
    return out.str();
}

std::string SessionStore::create(const User& user) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string token = generateToken();
    while (sessions_.find(token) != sessions_.end()) {
        token = generateToken();
    }
    sessions_[token] = user;
    return token;
}

bool SessionStore::find(const std::string& token, User& user) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::map<std::string, User>::const_iterator it = sessions_.find(token);
    if (it == sessions_.end()) {
        return false;
    }
    user = it->second;
    return true;
}

void SessionStore::remove(const std::string& token) {
    std::lock_guard<std::mutex> lock(mutex_);
    sessions_.erase(token);
}

void SessionStore::removeByUserId(int userId) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (std::map<std::string, User>::iterator it = sessions_.begin();
         it != sessions_.end();) {
        if (it->second.id == userId) {
            it = sessions_.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace web
} // namespace cvs
