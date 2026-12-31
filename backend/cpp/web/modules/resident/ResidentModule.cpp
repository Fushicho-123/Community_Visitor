#include "web/modules/resident/ResidentModule.h"

#include <mutex>
#include <string>
#include <vector>

#include "core/Models.h"
#include "web/ApiSupport.h"
#include "web/JsonUtil.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

void registerResidentRoutes(httplib::Server& server, WebContext& context) {
    server.Get("/api/residents", [&context](const httplib::Request& request,
                                            httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            std::vector<Resident> residents;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                residents = context.residents.listAll();
            }
            Json list = Json::array();
            for (std::size_t i = 0; i < residents.size(); ++i) {
                list.push_back(toJson(residents[i]));
            }
            sendSuccess(response, list);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/residents", [&context](const httplib::Request& request,
                                             httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string name;
            std::string building;
            std::string unit;
            std::string room;
            std::string phone;
            if (!readString(body, "name", name) ||
                !readString(body, "building", building) ||
                !readString(body, "unit", unit) ||
                !readString(body, "room", room)) {
                sendError(response, 400, "请输入居民姓名、楼栋、单元和房间号");
                return;
            }
            if (!readString(body, "phone", phone)) {
                phone = std::string();
            }

            int residentId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                residentId = context.residents.addResident(
                    name, building, unit, room, phone);
            }
            Json data;
            data["id"] = residentId;
            sendSuccess(response, data, "居民档案创建成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/residents/update", [&context](const httplib::Request& request,
                                                    httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            int residentId = 0;
            std::string name;
            std::string building;
            std::string unit;
            std::string room;
            std::string phone;
            if (!readInt(body, "id", residentId) ||
                !readString(body, "name", name) ||
                !readString(body, "building", building) ||
                !readString(body, "unit", unit) ||
                !readString(body, "room", room)) {
                sendError(response, 400, "请输入居民编号、姓名、楼栋、单元和房间号");
                return;
            }
            if (!readString(body, "phone", phone)) {
                phone = std::string();
            }

            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.residents.updateResident(
                    residentId, name, building, unit, room, phone);
            }
            sendSuccess(response, Json::object(), "居民档案修改成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/residents/delete", [&context](const httplib::Request& request,
                                                    httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            int residentId = 0;
            if (!readInt(body, "id", residentId)) {
                sendError(response, 400, "缺少要删除的居民编号");
                return;
            }
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.residents.deleteResident(residentId);
            }
            sendSuccess(response, Json::object(), "居民档案删除成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
