#pragma once

namespace cvs {

// 返回 SQLite 建表脚本。独立成模块，便于测试和未来替换数据库时定位。
const char* schemaSql();

} // namespace cvs
