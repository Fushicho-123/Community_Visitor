#pragma once

#include <string>

namespace cvs {

struct User {
    int id = 0;
    std::string username;
    std::string role;       // admin / guard
    std::string createdAt;
};

struct Resident {
    int id = 0;
    std::string name;
    std::string building;
    std::string unit;
    std::string room;
    std::string phone;
};

// 访客信息档案：按“姓名 + 手机号”唯一标识，不再保存证件号码。
struct Visitor {
    int id = 0;
    std::string name;
    std::string phone;
    std::string company;
    std::string licensePlate;
    std::string createdAt;
    std::string updatedAt;
};

// 视图对象：一次 JOIN 查询得到的结果，专门给查询/显示使用。
struct VisitRecordView {
    int recordId = 0;
    int visitorId = 0;
    std::string visitorName;
    std::string phone;
    std::string company;
    std::string licensePlate;
    int residentId = 0;
    std::string residentName;
    std::string building;
    std::string unit;
    std::string room;
    std::string purpose;
    std::string checkInTime;
    std::string checkOutTime;
    std::string status;        // IN / OUT
    std::string checkInUser;
    std::string checkOutUser;
};

struct CheckInRequest {
    std::string visitorName;
    std::string phone;
    std::string company;
    std::string licensePlate;
    int residentId = 0;
    std::string purpose;
};

struct CheckInResult {
    int recordId = 0;
    std::string checkInTime;
    bool visitorReused = false;
};

inline std::string roleLabel(const std::string& role) {
    if (role == "admin") return "管理员";
    if (role == "guard") return "门岗";
    return role;
}

inline std::string statusLabel(const std::string& status) {
    if (status == "IN") return "在访";
    if (status == "OUT") return "已签离";
    return status;
}

} // namespace cvs
