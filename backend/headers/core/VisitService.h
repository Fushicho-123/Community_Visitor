#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"
#include "util/Optional.h"

namespace cvs {

// 门岗操作了其他门岗登记的来访记录时抛出。
class VisitPermissionError : public std::runtime_error {
public:
    explicit VisitPermissionError(const std::string& message)
        : std::runtime_error(message) {}
};

// 访客登记核心业务：
//   - checkIn：按姓名+手机号复用/更新访客信息、在访唯一性校验、写入来访记录
//   - checkOut：只允许对“在访”记录签离，可按登记门岗校验归属
//   - activeVisits / searchHistory / allRecords：查询与导出
//   - 传入 scopeCheckinUserId > 0 时只返回该门岗登记的记录；0 表示管理员查看全部
class VisitService {
public:
    explicit VisitService(Database& database) : database_(database) {}

    CheckInResult checkIn(const CheckInRequest& request, int operatorId);
    std::string checkOut(int recordId, int operatorId,
                         int scopeCheckinUserId = 0);

    std::vector<VisitRecordView> activeVisits(int scopeCheckinUserId = 0);
    std::vector<VisitRecordView> searchHistory(const std::string& keyword,
                                               int limit = 50,
                                               int scopeCheckinUserId = 0);
    std::vector<VisitRecordView> allRecords();

    // 访客信息档案的自动填充和手工修改更新都以“姓名 + 手机号”为键。
    Optional<Visitor> findVisitorProfile(const std::string& name,
                                         const std::string& phone);
    void upsertVisitorProfile(const std::string& name, const std::string& phone,
                              const std::string& company,
                              const std::string& licensePlate);

private:
    Database& database_;

    std::vector<VisitRecordView> queryViews(const std::string& whereClause,
                                            const std::vector<SqlParam>& params,
                                            int limit);
    static VisitRecordView mapRow(const DbRow& row);
};

} // namespace cvs
