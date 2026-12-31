#include "web/JsonUtil.h"

namespace cvs {
namespace web {

Json toJson(const User& user) {
    Json body;
    body["id"] = user.id;
    body["username"] = user.username;
    body["role"] = user.role;
    body["roleLabel"] = roleLabel(user.role);
    body["createdAt"] = user.createdAt;
    return body;
}

Json toJson(const Resident& resident) {
    Json body;
    body["id"] = resident.id;
    body["name"] = resident.name;
    body["building"] = resident.building;
    body["unit"] = resident.unit;
    body["room"] = resident.room;
    body["phone"] = resident.phone;
    return body;
}

Json toJson(const VisitRecordView& visit) {
    Json body;
    body["recordId"] = visit.recordId;
    body["visitorId"] = visit.visitorId;
    body["visitorName"] = visit.visitorName;
    body["phone"] = visit.phone;
    body["company"] = visit.company;
    body["licensePlate"] = visit.licensePlate;
    body["residentId"] = visit.residentId;
    body["residentName"] = visit.residentName;
    body["building"] = visit.building;
    body["unit"] = visit.unit;
    body["room"] = visit.room;
    body["purpose"] = visit.purpose;
    body["checkInTime"] = visit.checkInTime;
    body["checkOutTime"] = visit.checkOutTime;
    body["status"] = visit.status;
    body["statusLabel"] = statusLabel(visit.status);
    body["checkInUser"] = visit.checkInUser;
    body["checkOutUser"] = visit.checkOutUser;
    return body;
}

Json toJson(const AbnormalEvent& event) {
    Json body;
    body["id"] = event.id;
    body["eventTime"] = event.eventTime;
    body["location"] = event.location;
    body["eventType"] = event.eventType;
    body["description"] = event.description;
    body["handlingResult"] = event.handlingResult;
    body["handlerUserId"] = event.handlerUserId;
    body["handlerUsername"] = event.handlerUsername;
    body["createdAt"] = event.createdAt;
    body["updatedAt"] = event.updatedAt;
    return body;
}

Json toJson(const VisitStatistics& statistics) {
    Json body;
    body["totalVisitors"] = statistics.totalVisitors;
    body["totalRecords"] = statistics.totalRecords;
    body["activeVisits"] = statistics.activeVisits;
    body["todayCheckIns"] = statistics.todayCheckIns;
    body["todayCheckOuts"] = statistics.todayCheckOuts;
    body["abnormalEventCount"] = statistics.abnormalEventCount;
    body["averageMinutes"] = statistics.averageMinutes;

    Json buildings = Json::array();
    for (std::size_t i = 0; i < statistics.topBuildings.size(); ++i) {
        Json item;
        item["label"] = statistics.topBuildings[i].first;
        item["count"] = statistics.topBuildings[i].second;
        buildings.push_back(item);
    }
    body["topBuildings"] = buildings;

    Json purposes = Json::array();
    for (std::size_t i = 0; i < statistics.topPurposes.size(); ++i) {
        Json item;
        item["label"] = statistics.topPurposes[i].first;
        item["count"] = statistics.topPurposes[i].second;
        purposes.push_back(item);
    }
    body["topPurposes"] = purposes;
    return body;
}

} // namespace web
} // namespace cvs
