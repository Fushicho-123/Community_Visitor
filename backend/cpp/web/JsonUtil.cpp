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

} // namespace web
} // namespace cvs
