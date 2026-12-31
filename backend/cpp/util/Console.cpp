#include "util/Console.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace cvs {

namespace {

std::uint32_t decodeUtf8(const std::string& text, std::size_t& index) {
    const auto c = static_cast<unsigned char>(text[index]);
    if (c < 0x80) {
        ++index;
        return c;
    }
    if ((c >> 5) == 0x06 && index + 1 < text.size()) {
        const auto cp = ((c & 0x1F) << 6) |
                        (static_cast<unsigned char>(text[index + 1]) & 0x3F);
        index += 2;
        return cp;
    }
    if ((c >> 4) == 0x0E && index + 2 < text.size()) {
        const auto cp = ((c & 0x0F) << 12) |
                        ((static_cast<unsigned char>(text[index + 1]) & 0x3F) << 6) |
                        (static_cast<unsigned char>(text[index + 2]) & 0x3F);
        index += 3;
        return cp;
    }
    if ((c >> 3) == 0x1E && index + 3 < text.size()) {
        const auto cp = ((c & 0x07) << 18) |
                        ((static_cast<unsigned char>(text[index + 1]) & 0x3F) << 12) |
                        ((static_cast<unsigned char>(text[index + 2]) & 0x3F) << 6) |
                        (static_cast<unsigned char>(text[index + 3]) & 0x3F);
        index += 4;
        return cp;
    }
    ++index;
    return 0xFFFD;
}

bool isWide(std::uint32_t cp) {
    return (cp >= 0x1100 && cp <= 0x115F) ||
           (cp >= 0x2E80 && cp <= 0xA4CF) ||
           (cp >= 0xAC00 && cp <= 0xD7A3) ||
           (cp >= 0xF900 && cp <= 0xFAFF) ||
           (cp >= 0xFE10 && cp <= 0xFE19) ||
           (cp >= 0xFE30 && cp <= 0xFE6F) ||
           (cp >= 0xFF00 && cp <= 0xFF60) ||
           (cp >= 0xFFE0 && cp <= 0xFFE6) ||
           (cp >= 0x1F300 && cp <= 0x1FAFF);
}

} // namespace

void Console::init() {
#ifdef _WIN32
    // 让控制台与程序内部的 UTF-8 字符串保持一致。
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
}

std::string Console::trim(const std::string& text) {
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

std::string Console::readLine(const std::string& prompt, bool allowEmpty) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!std::getline(std::cin, line)) {
            throw std::runtime_error("输入已结束");
        }
        line = trim(line);
        if (allowEmpty || !line.empty()) {
            return line;
        }
        std::cout << "输入不能为空，请重新输入。\n";
    }
}

int Console::readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        const std::string text = readLine(prompt, false);
        try {
            std::size_t used = 0;
            const long long value = std::stoll(text, &used);
            if (used == text.size() && value >= minValue && value <= maxValue) {
                return static_cast<int>(value);
            }
        } catch (const std::exception&) {
            // 落入统一提示。
        }
        std::cout << "请输入 " << minValue << " 到 " << maxValue
                  << " 之间的整数。\n";
    }
}

void Console::printTitle(const std::string& title, int width) {
    printLine('=', width);
    const int padding = std::max(0, (width - visualWidth(title)) / 2);
    std::cout << std::string(static_cast<std::size_t>(padding), ' ')
              << title << "\n";
    printLine('=', width);
}

void Console::printLine(char ch, int width) {
    std::cout << std::string(static_cast<std::size_t>(width), ch) << "\n";
}

void Console::printInfo(const std::string& text) {
    std::cout << "[信息] " << text << "\n";
}

void Console::printSuccess(const std::string& text) {
    std::cout << "[成功] " << text << "\n";
}

void Console::printError(const std::string& text) {
    std::cout << "[错误] " << text << "\n";
}

int Console::visualWidth(const std::string& text) {
    int width = 0;
    for (std::size_t i = 0; i < text.size();) {
        const std::uint32_t cp = decodeUtf8(text, i);
        width += isWide(cp) ? 2 : 1;
    }
    return width;
}

std::string Console::padRight(const std::string& text, int width) {
    const int padding = width - visualWidth(text);
    if (padding <= 0) {
        return text;
    }
    return text + std::string(static_cast<std::size_t>(padding), ' ');
}

} // namespace cvs
