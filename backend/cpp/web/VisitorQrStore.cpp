#include "web/VisitorQrStore.h"

#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace cvs {
namespace web {

namespace {

const int kQrTokenLifetimeSeconds = 30;
const int kFormTokenLifetimeSeconds = 30 * 60;

std::uint64_t seedGenerator() {
    std::random_device device;
    return (static_cast<std::uint64_t>(device()) << 32) ^
           static_cast<std::uint64_t>(device()) ^
           static_cast<std::uint64_t>(
               std::chrono::high_resolution_clock::now().time_since_epoch().count());
}

} // namespace

std::string VisitorQrStore::randomToken() {
    std::mt19937_64 generator(seedGenerator());
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (int i = 0; i < 4; ++i) {
        out << std::setw(16) << generator();
    }
    return out.str();
}

void VisitorQrStore::removeExpired(
    std::chrono::steady_clock::time_point now) {
    for (std::map<std::string, Entry>::iterator it = qrTokens_.begin();
         it != qrTokens_.end();) {
        if (it->second.expiresAt <= now) {
            it = qrTokens_.erase(it);
        } else {
            ++it;
        }
    }
    for (std::map<std::string, Entry>::iterator it = formTokens_.begin();
         it != formTokens_.end();) {
        if (it->second.expiresAt <= now) {
            it = formTokens_.erase(it);
        } else {
            ++it;
        }
    }
}

int VisitorQrStore::issueQrToken(std::string& token) {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    removeExpired(now);
    token = randomToken();
    Entry entry;
    entry.expiresAt = now + std::chrono::seconds(kQrTokenLifetimeSeconds);
    qrTokens_[token] = entry;
    return kQrTokenLifetimeSeconds;
}

bool VisitorQrStore::exchangeQrToken(const std::string& qrToken,
                                     std::string& formToken,
                                     int& expiresInSeconds) {
    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    removeExpired(now);
    const std::map<std::string, Entry>::iterator it = qrTokens_.find(qrToken);
    if (it == qrTokens_.end() || it->second.expiresAt <= now) {
        return false;
    }
    formToken = randomToken();
    Entry entry;
    entry.expiresAt = now + std::chrono::seconds(kFormTokenLifetimeSeconds);
    formTokens_[formToken] = entry;
    expiresInSeconds = kFormTokenLifetimeSeconds;
    return true;
}

bool VisitorQrStore::verifyFormToken(const std::string& formToken) {
    if (formToken.empty()) {
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    removeExpired(now);
    const std::map<std::string, Entry>::iterator it = formTokens_.find(formToken);
    if (it == formTokens_.end()) {
        return false;
    }
    return it->second.expiresAt > now;
}

} // namespace web
} // namespace cvs
