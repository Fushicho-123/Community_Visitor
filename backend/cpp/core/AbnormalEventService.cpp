#include "core/AbnormalEventService.h"

#include <stdexcept>

#include "core/TimeUtil.h"

namespace cvs {

int AbnormalEventService::add(const std::string& eventTime,
                              const std::string& location,
                              const std::string& eventType,
                              const std::string& description,
                              const std::string& handlingResult,
                              int operatorId) {
    if (eventType.empty() || description.empty()) {
        throw std::invalid_argument("异常事件类型和描述不能为空");
    }
    const std::string now = TimeUtil::now();
    const std::string time = eventTime.empty() ? now : eventTime;
    const int affected = database_.execute(
        "INSERT INTO abnormal_events"
        "(event_time, location, event_type, description, handling_result, "
        " handler_user_id, created_at, updated_at) "
        "VALUES(?, ?, ?, ?, ?, ?, ?, ?);",
        {time, location, eventType, description, handlingResult, operatorId,
         now, now});
    if (affected != 1) {
        throw std::runtime_error("保存异常事件失败");
    }
    return static_cast<int>(database_.lastInsertId());
}

void AbnormalEventService::update(int eventId, const std::string& eventTime,
                                  const std::string& location,
                                  const std::string& eventType,
                                  const std::string& description,
                                  const std::string& handlingResult) {
    if (eventType.empty() || description.empty()) {
        throw std::invalid_argument("异常事件类型和描述不能为空");
    }
    const auto rows = database_.query(
        "SELECT id FROM abnormal_events WHERE id = ?;", {eventId});
    if (rows.empty()) {
        throw std::runtime_error("异常事件记录不存在");
    }
    const std::string now = TimeUtil::now();
    const int affected = database_.execute(
        "UPDATE abnormal_events SET event_time = ?, location = ?, "
        "event_type = ?, description = ?, handling_result = ?, updated_at = ? "
        "WHERE id = ?;",
        {eventTime, location, eventType, description, handlingResult, now,
         eventId});
    if (affected != 1) {
        throw std::runtime_error("更新异常事件失败");
    }
}

std::vector<AbnormalEvent> AbnormalEventService::list(int limit) {
    std::string sql =
        "SELECT e.id, e.event_time, e.location, e.event_type, e.description, "
        "       e.handling_result, COALESCE(e.handler_user_id, 0) AS handler_user_id, "
        "       COALESCE(u.username, '') AS handler_username, "
        "       e.created_at, e.updated_at "
        "FROM abnormal_events e "
        "LEFT JOIN users u ON u.id = e.handler_user_id "
        "ORDER BY e.event_time DESC, e.id DESC";
    std::vector<SqlParam> params;
    if (limit > 0) {
        sql += " LIMIT ?";
        params.emplace_back(limit);
    }
    const auto rows = database_.query(sql, params);
    std::vector<AbnormalEvent> events;
    events.reserve(rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const DbRow& row = rows[i];
        AbnormalEvent event;
        event.id = std::stoi(row.at("id"));
        event.eventTime = row.at("event_time");
        event.location = row.at("location");
        event.eventType = row.at("event_type");
        event.description = row.at("description");
        event.handlingResult = row.at("handling_result");
        event.handlerUserId = std::stoi(row.at("handler_user_id"));
        event.handlerUsername = row.at("handler_username");
        event.createdAt = row.at("created_at");
        event.updatedAt = row.at("updated_at");
        events.push_back(event);
    }
    return events;
}

} // namespace cvs
