#include "core/ResidentService.h"

#include <stdexcept>

#include "core/TimeUtil.h"

namespace cvs {

int ResidentService::addResident(const std::string& name, const std::string& building,
                                const std::string& unit, const std::string& room,
                                const std::string& phone) {
    if (name.empty() || building.empty() || unit.empty() || room.empty()) {
        throw std::invalid_argument("姓名、楼栋、单元、房间号均不能为空");
    }
    auto existing = database_.query(
        "SELECT id FROM residents "
        "WHERE building = ? AND unit = ? AND room = ? AND deleted_at = '';",
        {building, unit, room});
    if (!existing.empty()) {
        throw std::runtime_error("该房间已有居民档案，不能重复添加");
    }

    const int affected = database_.execute(
        "INSERT INTO residents(name, building, unit, room, phone, created_at) "
        "VALUES(?, ?, ?, ?, ?, ?);",
        {name, building, unit, room, phone, TimeUtil::now()});
    if (affected != 1) {
        throw std::runtime_error("创建居民档案失败");
    }
    return static_cast<int>(database_.lastInsertId());
}

void ResidentService::updateResident(int residentId, const std::string& name,
                                     const std::string& building,
                                     const std::string& unit,
                                     const std::string& room,
                                     const std::string& phone) {
    if (name.empty() || building.empty() || unit.empty() || room.empty()) {
        throw std::invalid_argument("姓名、楼栋、单元、房间号均不能为空");
    }
    const auto existing = database_.query(
        "SELECT id FROM residents WHERE id = ? AND deleted_at = '';",
        {residentId});
    if (existing.empty()) {
        throw std::runtime_error("居民档案不存在");
    }
    const auto duplicate = database_.query(
        "SELECT id FROM residents "
        "WHERE building = ? AND unit = ? AND room = ? AND id <> ? "
        "AND deleted_at = '';",
        {building, unit, room, residentId});
    if (!duplicate.empty()) {
        throw std::runtime_error("该房间已有居民档案，不能重复添加");
    }

    const int affected = database_.execute(
        "UPDATE residents SET name = ?, building = ?, unit = ?, room = ?, "
        "phone = ? WHERE id = ?;",
        {name, building, unit, room, phone, residentId});
    if (affected != 1) {
        throw std::runtime_error("修改居民档案失败");
    }
}

void ResidentService::deleteResident(int residentId) {
    const int affected = database_.execute(
        "UPDATE residents SET deleted_at = ? WHERE id = ? AND deleted_at = '';",
        {TimeUtil::now(), residentId});
    if (affected != 1) {
        throw std::runtime_error("居民档案不存在");
    }
}

std::vector<Resident> ResidentService::listAll() {
    auto rows = database_.query(
        "SELECT id, name, building, unit, room, phone FROM residents "
        "WHERE deleted_at = '' ORDER BY building, unit, room;");
    std::vector<Resident> residents;
    residents.reserve(rows.size());
    for (const auto& row : rows) {
        Resident resident;
        resident.id = std::stoi(row.at("id"));
        resident.name = row.at("name");
        resident.building = row.at("building");
        resident.unit = row.at("unit");
        resident.room = row.at("room");
        resident.phone = row.at("phone");
        residents.push_back(std::move(resident));
    }
    return residents;
}

Optional<Resident> ResidentService::findById(int residentId) {
    auto rows = database_.query(
        "SELECT id, name, building, unit, room, phone FROM residents "
        "WHERE id = ? AND deleted_at = '';",
        {residentId});
    if (rows.empty()) {
        return Optional<Resident>();
    }
    const auto& row = rows.front();
    Resident resident;
    resident.id = std::stoi(row.at("id"));
    resident.name = row.at("name");
    resident.building = row.at("building");
    resident.unit = row.at("unit");
    resident.room = row.at("room");
    resident.phone = row.at("phone");
    return resident;
}

} // namespace cvs
