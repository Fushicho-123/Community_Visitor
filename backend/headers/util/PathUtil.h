#pragma once

#include <string>

namespace cvs {

// C++11 兼容的路径工具：只处理本项目需要的几件事，
// 避免依赖 C++17 的 std::filesystem。
class PathUtil {
public:
    static std::string parentDirectory(const std::string& filePath);
    static std::string join(const std::string& directory, const std::string& name);
    static void ensureParentDirectory(const std::string& filePath);
    static std::string absolute(const std::string& path);

    // 把 Windows 命令行/文件系统使用 ANSI 编码的路径转换为 UTF-8。
    // SQLite 的 open_v2 期望 UTF-8 路径，中文项目路径需要这一步转换。
    static std::string toUtf8(const std::string& path);
};

} // namespace cvs
