#include "web/modules/security/SecurityModule.h"

#include <mutex>
#include <string>
#include <vector>

#include "core/Models.h"
#include "web/ApiSupport.h"
#include "web/JsonUtil.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

void registerSecurityRoutes(httplib::Server& server, WebContext& context) {
    // 异常事件处理登记：管理员和门岗都可以新增、查看和填写处理结果。
    server.Get("/api/abnormal-events",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            std::vector<AbnormalEvent> events;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                events = context.abnormalEvents.list();
            }
            Json list = Json::array();
            for (std::size_t i = 0; i < events.size(); ++i) {
                list.push_back(toJson(events[i]));
            }
            sendSuccess(response, list);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/abnormal-events",
                [&context](const httplib::Request& request,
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
            std::string eventTime;
            std::string location;
            std::string eventType;
            std::string description;
            std::string handlingResult;
            readString(body, "eventTime", eventTime);
            readString(body, "location", location);
            readString(body, "eventType", eventType);
            readString(body, "description", description);
            readString(body, "handlingResult", handlingResult);
            if (eventType.empty() || description.empty()) {
                sendError(response, 400, "异常事件类型和描述不能为空");
                return;
            }
            int eventId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                eventId = context.abnormalEvents.add(
                    eventTime, location, eventType, description, handlingResult,
                    user.id);
            }
            Json data;
            data["id"] = eventId;
            sendSuccess(response, data, "异常事件已登记");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/abnormal-events/update",
                [&context](const httplib::Request& request,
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
            int eventId = 0;
            if (!readInt(body, "id", eventId) || eventId <= 0) {
                sendError(response, 400, "缺少异常事件编号");
                return;
            }
            std::string eventTime;
            std::string location;
            std::string eventType;
            std::string description;
            std::string handlingResult;
            readString(body, "eventTime", eventTime);
            readString(body, "location", location);
            readString(body, "eventType", eventType);
            readString(body, "description", description);
            readString(body, "handlingResult", handlingResult);
            if (eventType.empty() || description.empty()) {
                sendError(response, 400, "异常事件类型和描述不能为空");
                return;
            }
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.abnormalEvents.update(
                    eventId, eventTime, location, eventType, description,
                    handlingResult);
            }
            sendSuccess(response, Json::object(), "异常事件已更新");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Get("/api/reports/statistics", [&context](const httplib::Request& request,
                                                     httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            VisitStatistics statistics;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                statistics = context.reports.computeStatistics();
            }
            sendSuccess(response, toJson(statistics));
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
