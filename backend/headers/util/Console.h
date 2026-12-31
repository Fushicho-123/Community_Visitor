#pragma once

#include <string>

namespace cvs {

// 控制台交互与显示辅助。
class Console {
public:
    static void init();

    static std::string trim(const std::string& text);
    static std::string readLine(const std::string& prompt, bool allowEmpty = false);
    static int readInt(const std::string& prompt, int minValue, int maxValue);

    static void printTitle(const std::string& title, int width = 72);
    static void printLine(char ch = '-', int width = 72);
    static void printInfo(const std::string& text);
    static void printSuccess(const std::string& text);
    static void printError(const std::string& text);

    // 中文在控制台通常占两列，普通 std::setw 会错位；这里按显示宽度补齐。
    static int visualWidth(const std::string& text);
    static std::string padRight(const std::string& text, int width);
};

} // namespace cvs
