#include "core/VisitorRequestService.h"

#include <stdexcept>

#include "core/Models.h"
#include "core/TimeUtil.h"
#include "core/VisitService.h"

namespace cvs {

namespace {

const char* const kSelectSql =
    "SELECT vr.id, vr.name, vr.phone, vr.company, vr.license_plate, "
    "vr.purpose, vr.resident_id, COALESCE(r.name, '') AS resident_name, "
    "COALESCE(r.building, '') AS building, COALESCE(r.unit, '') AS unit, "
    "COALESCE(r.room, '') AS room, vr.status, vr.reject_reason, "
    "vr.visit_record_id, vr.reviewed_by, "
    "COALESCE(u.username, '') AS reviewer_username, "
    "vr.submitted_at, vr.reviewed_at "
    "FROM visitor_requests vr "
    "LEFT JOIN residents r ON r.id = vr.resident_id "
    "LEFT JOIN users u ON u.id = vr.reviewed_by ";

VisitorRequest fromRow(const DbRow& row) {
    VisitorRequest request;
    request.id = std::stoi(row.at("id"));
    request.name = row.at("name");
    request.phone = row.at("phone");
    request.company = row.at("company");
    request.licensePlate = row.at("license_plate");
    request.purpose = row.at("purpose");
    request.residentId = std::stoi(row.at("resident_id"));
    request.residentName = row.at("resident_name");
    request.building = row.at("building");
    request.unit = row.at("unit");
    request.room = row.at("room");
    request.status = row.at("status");
    request.rejectReason = row.at("reject_reason");
    if (row.count("visit_record_id") &&
        !row.at("visit_record_id").empty()) {
        request.visitRecordId = std::stoi(row.at("visit_record_id"));
    }
    if (row.count("reviewed_by") && !row.at("reviewed_by").empty()) {
        request.reviewedBy = std::stoi(row.at("reviewed_by"));
    }
    request.reviewedByUsername = row.at("reviewer_username");
    request.submittedAt = row.at("submitted_at");
    request.reviewedAt = row.at("reviewed_at");
    return request;
}

} // namespace

int VisitorRequestService::createPending(
    const std::string& name, const std::string& phone,
    const std::string& company, const std::string& licensePlate,
    const std::string& purpose, int residentId, VisitService& visits) {
    if (name.empty() || phone.empty() || purpose.empty()) {
        throw std::invalid_argument("姓名、手机号和来访事由不能为空");
    }
    if (residentId <= 0) {
        throw std::invalid_argument("请选择被访居民");
    }

    const auto resident = database_.query(
        "SELECT id FROM residents WHERE id = ? AND deleted_at = '';",
        {residentId});
    if (resident.empty()) {
        throw std::runtime_error("被访居民不存在或已删除");
    }

    const auto pending = database_.query(
        "SELECT id FROM visitor_requests "
        "WHERE name = ? AND phone = ? AND status = 'PENDING';",
        {name, phone});
    if (!pending.empty()) {
        throw std::runtime_error("该访客姓名和手机号已有待审核申请，请等待门岗或管理员处理");
    }

    // 访客信息表按姓名+手机号复用；访客手动修改单位或车牌时在这里更新。
    visits.upsertVisitorProfile(name, phone, company, licensePlate);

    const int affected = database_.execute(
        "INSERT INTO visitor_requests"
        "(name, phone, company, license_plate, purpose, resident_id, submitted_at) "
        "VALUES(?, ?, ?, ?, ?, ?, ?);",
        {name, phone, company, licensePlate, purpose, residentId, TimeUtil::now()});
    if (affected != 1) {
        throw std::runtime_error("提交访客登记申请失败");
    }
    return static_cast<int>(database_.lastInsertId());
}

std::vector<VisitorRequest> VisitorRequestService::list(
    const std::string& statusFilter) {
    std::string sql = std::string(kSelectSql);
    std::vector<SqlParam> params;
    if (!statusFilter.empty() && statusFilter != "ALL") {
        sql += "WHERE vr.status = ? ";
        params.push_back(statusFilter);
    }
    sql += "ORDER BY vr.id DESC LIMIT 200;";

    const auto rows = database_.query(sql, params);
    std::vector<VisitorRequest> requests;
    requests.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        requests.push_back(fromRow(rows[i]));
    }
    return requests;
}

Optional<VisitorRequest> VisitorRequestService::findById(int requestId) {
    const auto rows = database_.query(
        std::string(kSelectSql) + "WHERE vr.id = ?;", {requestId});
    if (rows.empty()) {
        return Optional<VisitorRequest>();
    }
    return Optional<VisitorRequest>(fromRow(rows.front()));
}

int VisitorRequestService::approve(int requestId, int operatorId,
                                   VisitService& visits) {
    const Optional<VisitorRequest> request = findById(requestId);
    if (!request) {
        throw std::runtime_error("访客申请不存在");
    }
    if (request->status != "PENDING") {
        throw std::runtime_error("该申请已处理，不能重复审核");
    }

    CheckInRequest checkIn;
    checkIn.visitorName = request->name;
    checkIn.phone = request->phone;
    checkIn.company = request->company;
    checkIn.licensePlate = request->licensePlate;
    checkIn.purpose = request->purpose;
    checkIn.residentId = request->residentId;

    const CheckInResult result = visits.checkIn(checkIn, operatorId);
    const int affected = database_.execute(
        "UPDATE visitor_requests SET status = 'APPROVED', "
        "reject_reason = '', visit_record_id = ?, reviewed_by = ?, "
        "reviewed_at = ? WHERE id = ? AND status = 'PENDING';",
        {result.recordId, operatorId, TimeUtil::now(), requestId});
    if (affected != 1) {
        throw std::runtime_error("更新访客申请审核状态失败");
    }
    return result.recordId;
}

void VisitorRequestService::reject(int requestId, const std::string& reason,
                                   int operatorId) {
    const Optional<VisitorRequest> request = findById(requestId);
    if (!request) {
        throw std::runtime_error("访客申请不存在");
    }
    if (request->status != "PENDING") {
        throw std::runtime_error("该申请已处理，不能重复审核");
    }
    const std::string finalReason =
        reason.empty() ? std::string("未说明原因") : reason;
    const int affected = database_.execute(
        "UPDATE visitor_requests SET status = 'REJECTED', reject_reason = ?, "
        "reviewed_by = ?, reviewed_at = ? WHERE id = ? AND status = 'PENDING';",
        {finalReason, operatorId, TimeUtil::now(), requestId});
    if (affected != 1) {
        throw std::runtime_error("更新访客申请审核状态失败");
    }
}

} // namespace cvs
