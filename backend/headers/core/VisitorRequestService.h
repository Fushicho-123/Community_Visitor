#pragma once

#include <string>
#include <vector>

#include "core/Database.h"
#include "util/Optional.h"

namespace cvs {

class VisitService;

struct VisitorRequest {
    int id = 0;
    std::string name;
    std::string phone;
    std::string company;
    std::string licensePlate;
    std::string purpose;
    int residentId = 0;
    std::string residentName;
    std::string building;
    std::string unit;
    std::string room;
    std::string status = "PENDING";
    std::string rejectReason;
    int visitRecordId = 0;
    int reviewedBy = 0;
    std::string reviewedByUsername;
    std::string submittedAt;
    std::string reviewedAt;
};

// 手机端访客登记申请：手机只提交申请，电脑端管理员/门岗审核后
// 才调用 VisitService::checkIn 生成正式来访记录。
class VisitorRequestService {
public:
    explicit VisitorRequestService(Database& database) : database_(database) {}

    int createPending(const std::string& name, const std::string& phone,
                      const std::string& company,
                      const std::string& licensePlate,
                      const std::string& purpose, int residentId,
                      VisitService& visits);
    std::vector<VisitorRequest> list(const std::string& statusFilter = "PENDING");
    Optional<VisitorRequest> findById(int requestId);
    int approve(int requestId, int operatorId, VisitService& visits);
    void reject(int requestId, const std::string& reason, int operatorId);

private:
    Database& database_;
};

} // namespace cvs
