#pragma once

#include <string>

namespace cvs {

class TimeUtil {
public:
    // 统一使用本地时间字符串：YYYY-MM-DD HH:MM:SS。
    static std::string now();
    static std::string today();
};

} // namespace cvs
