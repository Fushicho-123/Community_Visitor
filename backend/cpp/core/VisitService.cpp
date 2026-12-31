#include "core/VisitService.h"

#include <stdexcept>

#include "core/TimeUtil.h"

namespace cvs {

namespace {
const char* kSelectVisitorView =
    "SELECT vr.id AS record_id, vr.visitor_id AS visitor_id, "
    "       v.name AS visitor_name, v.phone AS phone, "
    "       v.company AS company, vr.license_plate AS license_plate, "
    "       vr.resident_id AS resident_id, "
    "       r.name AS resident_name, r.building AS building, r.unit AS unit, "
    "       r.room AS room, vr.purpose AS purpose, "
    "       vr.check_in_time AS check_in_time, vr.check_out_time AS check_out_time, "
    "       vr.status AS status, COALESCE(cu.username, '') AS checkin_user, "
    "       COALESCE(ou.username, '') AS checkout_user "
    "FROM visit_records vr "
    "JOIN visitors v ON v.id = vr.visitor_id "
    "JOIN residents r ON r.id = vr.resident_id "
    "LEFT JOIN users cu ON cu.id = vr.checkin_user_id "
    "LEFT JOIN users ou ON ou.id = vr.checkout_user_id ";
} // namespace

CheckInResult VisitService::checkIn(const CheckInRequest& request, int operatorId) {
    // 业务校验放在服务层，避免 CLI、Web 等入口各自实现一遍。
    if (request.visitorName.empty() || request.phone.empty() ||
        request.purpose.empty()) {
        throw std::invalid_argument("访客姓名、手机号和来访事由均不能为空");
    }
    if (request.residentId <= 0) {
        throw std::invalid_argument("必须选择被访居民");
    }

    auto resident = database_.query(
        "SELECT id FROM residents WHERE id = ? AND deleted_at = '';",
        {request.residentId});
    if (resident.empty()) {
        throw std::runtime_error("被访居民不存在");
    }

    const std::string now = TimeUtil::now();
    int visitorId = 0;
    int recordId = 0;
    bool visitorReused = false;

    database_.begin();
    try {
        // 同一姓名和手机号视为同一访客；若已有档案则更新单位、车牌等资料。
        auto visitorRows = database_.query(
            "SELECT id FROM visitors WHERE name = ? AND phone = ?;",
            {request.visitorName, request.phone});
        if (visitorRows.empty()) {
            database_.execute(
                "INSERT INTO visitors"
                "(name, phone, company, license_plate, created_at, updated_at) "
                "VALUES(?, ?, ?, ?, ?, ?);",
                {request.visitorName, request.phone, request.company,
                 request.licensePlate, now, now});
            visitorId = static_cast<int>(database_.lastInsertId());
        } else {
            visitorId = std::stoi(visitorRows.front().at("id"));
            visitorReused = true;
            database_.execute(
                "UPDATE visitors SET company = ?, license_plate = ?, "
                "updated_at = ? WHERE id = ?;",
                {request.company, request.licensePlate, now, visitorId});
        }

        // 一个访客同时只能有一条“在访”记录；数据库层还有部分唯一索引兜底。
        auto active = database_.query(
            "SELECT id FROM visit_records WHERE visitor_id = ? AND status = 'IN' LIMIT 1;",
            {visitorId});
        if (!active.empty()) {
            throw std::runtime_error("该访客还有未签离的来访记录，不能重复签入");
        }

        database_.execute(
            "INSERT INTO visit_records(visitor_id, resident_id, purpose, "
            "license_plate, check_in_time, check_out_time, status, checkin_user_id) "
            "VALUES(?, ?, ?, ?, ?, '', 'IN', ?);",
            {visitorId, request.residentId, request.purpose,
             request.licensePlate, now, operatorId});
        recordId = static_cast<int>(database_.lastInsertId());
        database_.commit();
    } catch (...) {
        try {
            database_.rollback();
        } catch (...) {
            // 保留原始异常；回滚失败时上层仍能看到真正的业务错误。
        }
        throw;
    }

    CheckInResult result;
    result.recordId = recordId;
    result.checkInTime = now;
    result.visitorReused = visitorReused;
    return result;
}

std::string VisitService::checkOut(int recordId, int operatorId,
                                   int scopeCheckinUserId) {
    auto rows = database_.query(
        "SELECT status, COALESCE(checkin_user_id, 0) AS checkin_user_id "
        "FROM visit_records WHERE id = ?;",
        {recordId});
    if (rows.empty()) {
        throw std::runtime_error("来访记录不存在");
    }
    if (scopeCheckinUserId > 0 &&
        std::stoi(rows.front().at("checkin_user_id")) != scopeCheckinUserId) {
        throw VisitPermissionError("只能管理自己登记的来访记录");
    }
    if (rows.front().at("status") == "OUT") {
        throw std::runtime_error("该记录已经签离，不能重复签离");
    }

    const std::string now = TimeUtil::now();
    database_.begin();
    try {
        const int affected = database_.execute(
            "UPDATE visit_records SET check_out_time = ?, status = 'OUT', "
            "checkout_user_id = ? WHERE id = ? AND status = 'IN';",
            {now, operatorId, recordId});
        if (affected != 1) {
            throw std::runtime_error("签离失败：记录状态已变化");
        }
        database_.commit();
    } catch (...) {
        try {
            database_.rollback();
        } catch (...) {
        }
        throw;
    }
    return now;
}

std::vector<VisitRecordView> VisitService::activeVisits(int scopeCheckinUserId) {
    if (scopeCheckinUserId > 0) {
        return queryViews("WHERE vr.status = 'IN' AND vr.checkin_user_id = ?",
                          {scopeCheckinUserId}, 500);
    }
    return queryViews("WHERE vr.status = 'IN'", {}, 500);
}

std::vector<VisitRecordView> VisitService::searchHistory(
    const std::string& keyword, int limit, int scopeCheckinUserId) {
    const std::string pattern = "%" + keyword + "%";
    std::string where =
        "WHERE (v.name LIKE ? OR v.phone LIKE ? OR v.license_plate LIKE ? OR "
        "vr.license_plate LIKE ? OR r.name LIKE ? OR r.building LIKE ? OR "
        "r.unit LIKE ? OR r.room LIKE ? OR vr.purpose LIKE ? OR "
        "CAST(vr.id AS TEXT) LIKE ?)";
    std::vector<SqlParam> params;
    for (int i = 0; i < 10; ++i) {
        params.emplace_back(pattern);
    }
    if (scopeCheckinUserId > 0) {
        where += " AND vr.checkin_user_id = ?";
        params.emplace_back(scopeCheckinUserId);
    }
    return queryViews(where, params, limit);
}

std::vector<VisitRecordView> VisitService::allRecords() {
    return queryViews("", {}, -1);
}

Optional<Visitor> VisitService::findVisitorProfile(const std::string& name,
                                                   const std::string& phone) {
    if (name.empty() || phone.empty()) {
        return Optional<Visitor>();
    }
    const auto rows = database_.query(
        "SELECT id, name, phone, company, license_plate, created_at, updated_at "
        "FROM visitors WHERE name = ? AND phone = ?;",
        {name, phone});
    if (rows.empty()) {
        return Optional<Visitor>();
    }
    Visitor visitor;
    visitor.id = std::stoi(rows.front().at("id"));
    visitor.name = rows.front().at("name");
    visitor.phone = rows.front().at("phone");
    visitor.company = rows.front().at("company");
    visitor.licensePlate = rows.front().at("license_plate");
    visitor.createdAt = rows.front().at("created_at");
    visitor.updatedAt = rows.front().at("updated_at");
    return Optional<Visitor>(visitor);
}

void VisitService::upsertVisitorProfile(const std::string& name,
                                        const std::string& phone,
                                        const std::string& company,
                                        const std::string& licensePlate) {
    if (name.empty() || phone.empty()) {
        throw std::invalid_argument("访客姓名和手机号不能为空");
    }
    const std::string now = TimeUtil::now();
    const auto rows = database_.query(
        "SELECT id FROM visitors WHERE name = ? AND phone = ?;",
        {name, phone});
    if (rows.empty()) {
        database_.execute(
            "INSERT INTO visitors"
            "(name, phone, company, license_plate, created_at, updated_at) "
            "VALUES(?, ?, ?, ?, ?, ?);",
            {name, phone, company, licensePlate, now, now});
    } else {
        database_.execute(
            "UPDATE visitors SET company = ?, license_plate = ?, updated_at = ? "
            "WHERE id = ?;",
            {company, licensePlate, now, std::stoi(rows.front().at("id"))});
    }
}

std::vector<VisitRecordView> VisitService::queryViews(
    const std::string& whereClause, const std::vector<SqlParam>& params, int limit) {
    std::string sql = kSelectVisitorView;
    if (!whereClause.empty()) {
        sql += whereClause;
        sql += " ";
    }
    sql += "ORDER BY vr.check_in_time DESC, vr.id DESC";
    std::vector<SqlParam> queryParams = params;
    if (limit > 0) {
        sql += " LIMIT ?";
        queryParams.emplace_back(limit);
    }

    auto rows = database_.query(sql, queryParams);
    std::vector<VisitRecordView> result;
    result.reserve(rows.size());
    for (const auto& row : rows) {
        result.push_back(mapRow(row));
    }
    return result;
}

VisitRecordView VisitService::mapRow(const DbRow& row) {
    VisitRecordView view;
    view.recordId = std::stoi(row.at("record_id"));
    view.visitorId = std::stoi(row.at("visitor_id"));
    view.visitorName = row.at("visitor_name");
    view.phone = row.at("phone");
    view.company = row.at("company");
    view.licensePlate = row.at("license_plate");
    view.residentId = std::stoi(row.at("resident_id"));
    view.residentName = row.at("resident_name");
    view.building = row.at("building");
    view.unit = row.at("unit");
    view.room = row.at("room");
    view.purpose = row.at("purpose");
    view.checkInTime = row.at("check_in_time");
    view.checkOutTime = row.at("check_out_time");
    view.status = row.at("status");
    view.checkInUser = row.at("checkin_user");
    view.checkOutUser = row.at("checkout_user");
    return view;
}

} // namespace cvs
