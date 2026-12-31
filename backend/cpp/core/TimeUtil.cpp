#include "core/TimeUtil.h"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace cvs {

std::string TimeUtil::now() {
    std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::ostringstream out;
    out << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return out.str();
}

std::string TimeUtil::today() {
    return now().substr(0, 10);
}

} // namespace cvs
