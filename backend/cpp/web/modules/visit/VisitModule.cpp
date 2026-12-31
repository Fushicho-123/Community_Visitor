#include "web/modules/visit/VisitModule.h"

#include <mutex>
#include <string>
#include <vector>

#include "core/Models.h"
#include "web/ApiSupport.h"
#include "web/JsonUtil.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

namespace {

Json visitsToJson(const std::vector<VisitRecordView>& records) {
    Json list = Json::array();
    for (std::size_t i = 0; i < records.size(); ++i) {
        list.push_back(toJson(records[i]));
    }
    return list;
}

int visitScope(const User& user) {
    return user.role == "admin" ? 0 : user.id;
}

} // namespace

void registerVisitRoutes(httplib::Server& server, WebContext& context) {
    server.Post("/api/visits/checkin", [&context](const httplib::Request& request,
                                                  httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string visitorName;
            std::string phone;
            std::string company;
            std::string licensePlate;
            std::string purpose;
            int residentId = 0;
            if (!readString(body, "visitorName", visitorName) ||
                !readString(body, "phone", phone) ||
                !readString(body, "purpose", purpose) ||
                !readInt(body, "residentId", residentId)) {
                sendError(response, 400, "访客姓名、手机号和来访事由均不能为空");
                return;
            }
            if (!readString(body, "company", company)) {
                company = std::string();
            }
            if (!readString(body, "licensePlate", licensePlate)) {
                licensePlate = std::string();
            }

            CheckInRequest checkIn;
            checkIn.visitorName = visitorName;
            checkIn.phone = phone;
            checkIn.company = company;
            checkIn.licensePlate = licensePlate;
            checkIn.residentId = residentId;
            checkIn.purpose = purpose;

            CheckInResult result;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                result = context.visits.checkIn(checkIn, user.id);
            }
            Json data;
            data["recordId"] = result.recordId;
            data["checkInTime"] = result.checkInTime;
            data["visitorReused"] = result.visitorReused;
            sendSuccess(response, data, result.visitorReused
                ? "签入成功，已复用已有访客档案" : "签入成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/visits/checkout", [&context](const httplib::Request& request,
                                                   httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            int recordId = 0;
            if (!readInt(body, "recordId", recordId)) {
                sendError(response, 400, "缺少来访记录编号");
                return;
            }

            std::string checkOutTime;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                checkOutTime = context.visits.checkOut(
                    recordId, user.id, visitScope(user));
            }
            Json data;
            data["checkOutTime"] = checkOutTime;
            sendSuccess(response, data, "签离成功");
        } catch (const VisitPermissionError& ex) {
            sendError(response, 403, ex.what());
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Get("/api/visits/active", [&context](const httplib::Request& request,
                                                httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            std::vector<VisitRecordView> records;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                records = context.visits.activeVisits(visitScope(user));
            }
            sendSuccess(response, visitsToJson(records));
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Get("/api/visits/history", [&context](const httplib::Request& request,
                                                  httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            const std::string keyword = request.has_param("keyword")
                ? request.get_param_value("keyword")
                : std::string();

            int limit = 50;
            if (request.has_param("limit")) {
                try {
                    const int requested = std::stoi(request.get_param_value("limit"));
                    if (requested > 0 && requested <= 500) {
                        limit = requested;
                    }
                } catch (const std::exception&) {
                    limit = 50;
                }
            }

            std::vector<VisitRecordView> records;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                records = context.visits.searchHistory(
                    keyword, limit, visitScope(user));
            }
            sendSuccess(response, visitsToJson(records));
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 电脑端签入页面：按姓名+手机号查找历史访客信息，用于自动填充单位/车牌。
    server.Get("/api/visitor-profile",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            const std::string name = request.has_param("name")
                ? request.get_param_value("name")
                : std::string();
            const std::string phone = request.has_param("phone")
                ? request.get_param_value("phone")
                : std::string();
            Optional<Visitor> visitor;
            if (!name.empty() && !phone.empty()) {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                visitor = context.visits.findVisitorProfile(name, phone);
            }
            Json data;
            data["found"] = static_cast<bool>(visitor);
            data["company"] = visitor ? visitor->company : std::string();
            data["licensePlate"] =
                visitor ? visitor->licensePlate : std::string();
            sendSuccess(response, data);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
