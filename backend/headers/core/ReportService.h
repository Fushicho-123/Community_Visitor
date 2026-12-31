#pragma once

#include <string>
#include <utility>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"

namespace cvs {

// 报表统计模块：聚合查询尽量下推到 SQLite，C++ 只做结果封装。
class ReportService {
public:
    explicit ReportService(Database& database) : database_(database) {}

    VisitStatistics computeStatistics();

private:
    Database& database_;

    int scalarInt(const std::string& sql, const std::vector<SqlParam>& params = {});
    std::vector<std::pair<std::string, int>> topPairs(const std::string& sql);
};

} // namespace cvs
