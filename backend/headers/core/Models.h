#pragma once

#include <string>
#include <utility>
#include <vector>

namespace cvs {

// 数据模型只放“值对象”，不掺入 SQL 或界面逻辑。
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

// 异常事件处理登记。
struct AbnormalEvent {
    int id = 0;
    std::string eventTime;
    std::string location;
    std::string eventType;
    std::string description;
    std::string handlingResult;
    int handlerUserId = 0;
    std::string handlerUsername;
    std::string createdAt;
    std::string updatedAt;
};

// 签入请求：把一次业务操作需要的输入集中起来，避免函数参数过多。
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
    // 同一“姓名 + 手机号”再次签入时复用已有访客信息档案。
    bool visitorReused = false;
};

struct VisitStatistics {
    int totalVisitors = 0;
    int totalRecords = 0;
    int activeVisits = 0;
    int todayCheckIns = 0;
    int todayCheckOuts = 0;
    int abnormalEventCount = 0;
    double averageMinutes = 0.0;
    std::vector<std::pair<std::string, int>> topBuildings;
    std::vector<std::pair<std::string, int>> topPurposes;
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
