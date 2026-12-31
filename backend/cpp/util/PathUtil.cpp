#include "util/PathUtil.h"

#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace cvs {

std::string PathUtil::parentDirectory(const std::string& filePath) {
    const std::size_t pos = filePath.find_last_of("/\\");
    if (pos == std::string::npos) {
        return std::string();
    }
    if (pos == 0) {
        return filePath.substr(0, 1);
    }
    return filePath.substr(0, pos);
}

std::string PathUtil::join(const std::string& directory, const std::string& name) {
    if (directory.empty()) {
        return name;
    }
    const char last = directory[directory.size() - 1];
    if (last == '/' || last == '\\') {
        return directory + name;
    }
    return directory + "/" + name;
}

namespace {
void createDirectory(const std::string& path) {
#ifdef _WIN32
    CreateDirectoryA(path.c_str(), NULL);
#else
    mkdir(path.c_str(), 0755);
#endif
}
} // namespace

void PathUtil::ensureParentDirectory(const std::string& filePath) {
    const std::string dir = parentDirectory(filePath);
    if (dir.empty()) {
        return;
    }
    std::string current;
    for (std::size_t i = 0; i < dir.size(); ++i) {
        const char ch = dir[i];
        current.push_back(ch);
        if ((ch == '\\' || ch == '/') && i + 1 < dir.size()) {
            if (!(current.size() == 2 && current[1] == ':')) {
                createDirectory(current);
            }
        }
    }
    createDirectory(dir);
}

std::string PathUtil::toUtf8(const std::string& path) {
#ifdef _WIN32
    if (path.empty()) {
        return path;
    }
    const int wideLength = MultiByteToWideChar(
        CP_ACP, 0, path.data(), static_cast<int>(path.size()), NULL, 0);
    if (wideLength <= 0) {
        return path;
    }
    std::vector<wchar_t> wide(static_cast<std::size_t>(wideLength));
    if (MultiByteToWideChar(CP_ACP, 0, path.data(), static_cast<int>(path.size()),
                            &wide[0], wideLength) <= 0) {
        return path;
    }
    const int utf8Length = WideCharToMultiByte(
        CP_UTF8, 0, &wide[0], wideLength, NULL, 0, NULL, NULL);
    if (utf8Length <= 0) {
        return path;
    }
    std::string utf8(static_cast<std::size_t>(utf8Length), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, &wide[0], wideLength,
                            &utf8[0], utf8Length, NULL, NULL) <= 0) {
        return path;
    }
    return utf8;
#else
    // 非 Windows 平台的文件系统路径通常已经是 UTF-8。
    return path;
#endif
}

std::string PathUtil::absolute(const std::string& path) {
#ifdef _WIN32
    const DWORD needed = GetFullPathNameA(path.c_str(), 0, NULL, NULL);
    if (needed == 0) {
        return path;
    }
    std::vector<char> buffer(static_cast<std::size_t>(needed), '\0');
    const DWORD actual = GetFullPathNameA(path.c_str(), needed, &buffer[0], NULL);
    if (actual == 0 || actual >= needed) {
        return path;
    }
    return std::string(&buffer[0]);
#else
    if (!path.empty() && path[0] == '/') {
        return path;
    }
    char cwd[4096];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        return path;
    }
    return join(cwd, path);
#endif
}

} // namespace cvs
