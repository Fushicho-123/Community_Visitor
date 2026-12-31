#include "core/ReportService.h"

#include <stdexcept>

#include "core/TimeUtil.h"

namespace cvs {

int ReportService::scalarInt(const std::string& sql, const std::vector<SqlParam>& params) {
    const auto rows = database_.query(sql, params);
    if (rows.empty() || !rows.front().count("c")) {
        return 0;
    }
    return std::stoi(rows.front().at("c"));
}

std::vector<std::pair<std::string, int>> ReportService::topPairs(const std::string& sql) {
    const auto rows = database_.query(sql);
    std::vector<std::pair<std::string, int>> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.emplace_back(row.at("label"), std::stoi(row.at("c")));
    }
    return result;
}

VisitStatistics ReportService::computeStatistics() {
    VisitStatistics statistics;
    statistics.totalVisitors = scalarInt("SELECT COUNT(*) AS c FROM visitors;");
    statistics.totalRecords = scalarInt("SELECT COUNT(*) AS c FROM visit_records;");
    statistics.activeVisits = scalarInt(
        "SELECT COUNT(*) AS c FROM visit_records WHERE status = 'IN';");
    statistics.abnormalEventCount =
        scalarInt("SELECT COUNT(*) AS c FROM abnormal_events;");

    const std::string today = TimeUtil::today();
    statistics.todayCheckIns = scalarInt(
        "SELECT COUNT(*) AS c FROM visit_records "
        "WHERE substr(check_in_time, 1, 10) = ?;",
        {today});
    statistics.todayCheckOuts = scalarInt(
        "SELECT COUNT(*) AS c FROM visit_records "
        "WHERE status = 'OUT' AND substr(check_out_time, 1, 10) = ?;",
        {today});

    // 注意：这里依赖字符串时间格式统一为 YYYY-MM-DD HH:MM:SS；
    // julianday 能正确解析该格式。后续换成 MySQL 时可用 TIMESTAMPDIFF。
    auto averageRows = database_.query(
        "SELECT COALESCE(AVG((julianday(check_out_time) - "
        "julianday(check_in_time)) * 1440.0), 0) AS avg_min "
        "FROM visit_records WHERE status = 'OUT' AND check_out_time <> '';");
    if (!averageRows.empty()) {
        try {
            statistics.averageMinutes = std::stod(averageRows.front().at("avg_min"));
        } catch (const std::exception&) {
            statistics.averageMinutes = 0.0;
        }
    }

    statistics.topBuildings = topPairs(
        "SELECT r.building AS label, COUNT(*) AS c "
        "FROM visit_records vr JOIN residents r ON r.id = vr.resident_id "
        "GROUP BY r.building ORDER BY c DESC, r.building LIMIT 3;");
    statistics.topPurposes = topPairs(
        "SELECT purpose AS label, COUNT(*) AS c "
        "FROM visit_records GROUP BY purpose ORDER BY c DESC, purpose LIMIT 3;");
    return statistics;
}

} // namespace cvs
