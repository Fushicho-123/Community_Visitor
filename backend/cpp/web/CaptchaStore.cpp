#include "web/CaptchaStore.h"

#include <cctype>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>

namespace cvs {
namespace web {

namespace {

const int kCaptchaLifetimeSeconds = 300;

std::uint64_t seedGenerator() {
    std::random_device device;
    return (static_cast<std::uint64_t>(device()) << 32) ^
           static_cast<std::uint64_t>(device()) ^
           static_cast<std::uint64_t>(
               std::chrono::high_resolution_clock::now().time_since_epoch().count());
}

std::string randomHex(std::mt19937_64& generator) {
    std::ostringstream out;
    out << std::hex << std::setfill('0');
    for (int i = 0; i < 4; ++i) {
        out << std::setw(16) << generator();
    }
    return out.str();
}

std::string randomCode(std::mt19937_64& generator) {
    static const char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    const std::size_t alphabetSize = sizeof(alphabet) - 1;
    std::string code;
    code.reserve(4);
    for (int i = 0; i < 4; ++i) {
        code.push_back(alphabet[generator() % alphabetSize]);
    }
    return code;
}

std::string renderSvg(const std::string& code, std::mt19937_64& generator) {
    static const char* const colors[] = {
        "#1f4e79", "#2f6ca0", "#0b5e57", "#8b2f2f", "#5c3d91",
    };
    const int colorCount = static_cast<int>(sizeof(colors) / sizeof(colors[0]));

    std::ostringstream svg;
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"120\" height=\"40\" "
           "viewBox=\"0 0 120 40\">";
    svg << "<rect x=\"0\" y=\"0\" width=\"120\" height=\"40\" fill=\"#f3f8fd\"/>";

    for (int i = 0; i < 5; ++i) {
        const int x1 = static_cast<int>(generator() % 120);
        const int y1 = static_cast<int>(generator() % 40);
        const int x2 = static_cast<int>(generator() % 120);
        const int y2 = static_cast<int>(generator() % 40);
        svg << "<line x1=\"" << x1 << "\" y1=\"" << y1
            << "\" x2=\"" << x2 << "\" y2=\"" << y2
            << "\" stroke=\"" << colors[generator() % colorCount]
            << "\" stroke-width=\"1\" opacity=\"0.45\"/>";
    }

    for (int i = 0; i < 10; ++i) {
        const int cx = static_cast<int>(generator() % 120);
        const int cy = static_cast<int>(generator() % 40);
        svg << "<circle cx=\"" << cx << "\" cy=\"" << cy
            << "\" r=\"1\" fill=\"" << colors[generator() % colorCount]
            << "\" opacity=\"0.55\"/>";
    }

    for (std::size_t i = 0; i < code.size(); ++i) {
        const int x = 12 + static_cast<int>(i) * 25 +
                      static_cast<int>(generator() % 6);
        const int y = 26 + static_cast<int>(generator() % 5);
        const int angle = -12 + static_cast<int>(generator() % 25);
        svg << "<text x=\"" << x << "\" y=\"" << y
            << "\" transform=\"rotate(" << angle << " " << x << " " << y
            << ")\" font-family=\"Arial,Helvetica,sans-serif\" "
               "font-size=\"24\" font-weight=\"700\" fill=\""
            << colors[generator() % colorCount] << "\">"
            << code[i] << "</text>";
    }

    svg << "</svg>";
    return svg.str();
}

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    while (begin < text.size() &&
           std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool equalsIgnoreCase(const std::string& left, const std::string& right) {
    if (left.size() != right.size()) {
        return false;
    }
    for (std::size_t i = 0; i < left.size(); ++i) {
        const unsigned char a = static_cast<unsigned char>(left[i]);
        const unsigned char b = static_cast<unsigned char>(right[i]);
        if (std::toupper(a) != std::toupper(b)) {
            return false;
        }
    }
    return true;
}

} // namespace

void CaptchaStore::removeExpired(std::chrono::steady_clock::time_point now) {
    for (std::map<std::string, Entry>::iterator it = entries_.begin();
         it != entries_.end();) {
        if (it->second.expiresAt <= now) {
            it = entries_.erase(it);
        } else {
            ++it;
        }
    }
}

CaptchaChallenge CaptchaStore::create() {
    std::mt19937_64 generator(seedGenerator());
    const std::string code = randomCode(generator);
    const std::string id = randomHex(generator);
    const std::string svg = renderSvg(code, generator);

    std::lock_guard<std::mutex> lock(mutex_);
    const std::chrono::steady_clock::time_point now =
        std::chrono::steady_clock::now();
    removeExpired(now);
    Entry entry;
    entry.code = code;
    entry.expiresAt = now + std::chrono::seconds(kCaptchaLifetimeSeconds);
    entries_[id] = entry;

    CaptchaChallenge challenge;
    challenge.id = id;
    challenge.svg = svg;
    return challenge;
}

bool CaptchaStore::verify(const std::string& id, const std::string& input) {
    const std::string answer = trim(input);
    if (id.empty() || answer.empty()) {
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    const std::map<std::string, Entry>::iterator it = entries_.find(id);
    if (it == entries_.end()) {
        return false;
    }

    const std::string expected = it->second.code;
    const bool expired =
        it->second.expiresAt <= std::chrono::steady_clock::now();
    // 无论成功还是失败，一次尝试后都作废，防止重复使用。
    entries_.erase(it);
    if (expired) {
        return false;
    }
    return equalsIgnoreCase(expected, answer);
}

} // namespace web
} // namespace cvs
