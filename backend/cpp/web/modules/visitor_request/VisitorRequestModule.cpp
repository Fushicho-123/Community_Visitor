#include "web/modules/visitor_request/VisitorRequestModule.h"

#include <mutex>
#include <string>
#include <vector>

#include "core/Models.h"
#include "core/VisitorRequestService.h"
#include "web/ApiSupport.h"
#include "web/JsonUtil.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

namespace {

Json requestToJson(const VisitorRequest& request) {
    Json item;
    item["id"] = request.id;
    item["name"] = request.name;
    item["phone"] = request.phone;
    item["company"] = request.company;
    item["licensePlate"] = request.licensePlate;
    item["purpose"] = request.purpose;
    item["residentId"] = request.residentId;
    item["residentName"] = request.residentName;
    item["building"] = request.building;
    item["unit"] = request.unit;
    item["room"] = request.room;
    item["status"] = request.status;
    item["rejectReason"] = request.rejectReason;
    item["visitRecordId"] = request.visitRecordId;
    item["reviewedBy"] = request.reviewedBy;
    item["reviewedByUsername"] = request.reviewedByUsername;
    item["submittedAt"] = request.submittedAt;
    item["reviewedAt"] = request.reviewedAt;
    return item;
}

std::string validStatus(const std::string& raw) {
    if (raw == "PENDING" || raw == "APPROVED" ||
        raw == "REJECTED" || raw == "ALL") {
        return raw;
    }
    return "PENDING";
}

} // namespace

void registerVisitorRequestRoutes(httplib::Server& server, WebContext& context) {
    // 电脑端二维码页面每 10 秒调用一次，生成新的短期二维码令牌。
    server.Get("/api/visitor-qr-token",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            std::string token;
            const int expiresIn = context.visitorQr.issueQrToken(token);
            Json data;
            data["token"] = token;
            data["expiresIn"] = expiresIn;
            sendSuccess(response, data);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 独立二维码投屏页不需要管理员登录，手机访客使用的令牌由该公开接口生成。
    server.Get("/api/public/visitor-qr-token",
               [&context](const httplib::Request&,
                          httplib::Response& response) {
        try {
            std::string token;
            const int expiresIn = context.visitorQr.issueQrToken(token);
            Json data;
            data["token"] = token;
            data["expiresIn"] = expiresIn;
            sendSuccess(response, data);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 手机扫描二维码后，用二维码令牌换取较长的表单会话令牌。
    server.Post("/api/public/qr-sessions",
                [&context](const httplib::Request& request,
                           httplib::Response& response) {
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            std::string qrToken;
            if (!readString(body, "qrToken", qrToken)) {
                sendError(response, 400, "缺少二维码令牌");
                return;
            }
            std::string formToken;
            int expiresIn = 0;
            if (!context.visitorQr.exchangeQrToken(
                    qrToken, formToken, expiresIn)) {
                sendError(response, 400,
                          "二维码已过期或无效，请重新扫描门岗屏幕上的二维码");
                return;
            }
            Json data;
            data["formToken"] = formToken;
            data["expiresIn"] = expiresIn;
            sendSuccess(response, data);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 手机端只读：返回未删除居民的最小字段，不返回联系电话。
    server.Get("/api/public/residents", [&context](const httplib::Request&,
                                                   httplib::Response& response) {
        try {
            std::vector<Resident> residents;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                residents = context.residents.listAll();
            }
            Json list = Json::array();
            for (std::size_t i = 0; i < residents.size(); ++i) {
                Json item;
                item["id"] = residents[i].id;
                item["building"] = residents[i].building;
                item["unit"] = residents[i].unit;
                item["room"] = residents[i].room;
                list.push_back(item);
            }
            sendSuccess(response, list);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 手机端输入姓名和手机号后，按组合查找历史访客信息用于自动填充。
    server.Post("/api/public/visitor-profile",
                [&context](const httplib::Request& request,
                           httplib::Response& response) {
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            std::string formToken;
            if (!readString(body, "formToken", formToken) ||
                !context.visitorQr.verifyFormToken(formToken)) {
                sendError(response, 400,
                          "访客登记二维码已过期，请重新扫描门岗屏幕上的二维码");
                return;
            }
            std::string name;
            std::string phone;
            readString(body, "name", name);
            readString(body, "phone", phone);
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

    server.Post("/api/public/visitor-requests",
                [&context](const httplib::Request& request,
                           httplib::Response& response) {
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string formToken;
            if (!readString(body, "formToken", formToken) ||
                !context.visitorQr.verifyFormToken(formToken)) {
                sendError(response, 400,
                          "访客登记二维码已过期，请重新扫描门岗屏幕上的二维码");
                return;
            }

            std::string name;
            std::string phone;
            std::string company;
            std::string licensePlate;
            std::string purpose;
            std::string captchaId;
            std::string captchaCode;
            int residentId = 0;
            if (!readString(body, "name", name) ||
                !readString(body, "phone", phone) ||
                !readString(body, "purpose", purpose) ||
                !readString(body, "captchaId", captchaId) ||
                !readString(body, "captchaCode", captchaCode) ||
                !readInt(body, "residentId", residentId)) {
                sendError(response, 400, "请完整填写访客资料、被访居民和验证码");
                return;
            }
            if (!readString(body, "company", company)) {
                company = std::string();
            }
            if (!readString(body, "licensePlate", licensePlate)) {
                licensePlate = std::string();
            }
            if (name.empty() || phone.empty() || purpose.empty()) {
                sendError(response, 400, "姓名、手机号和来访事由不能为空");
                return;
            }
            if (!context.captchas.verify(captchaId, captchaCode)) {
                sendError(response, 400, "验证码错误或已过期，请刷新后重试");
                return;
            }

            int requestId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                requestId = context.visitorRequests.createPending(
                    name, phone, company, licensePlate, purpose, residentId,
                    context.visits);
            }
            Json data;
            data["requestId"] = requestId;
            data["status"] = "PENDING";
            sendSuccess(response, data,
                        "登记申请已提交，请等待门岗或管理员审核");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 电脑端审核队列：管理员和门岗都可以查看和处理。
    server.Get("/api/visitor-requests",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        try {
            const std::string status = validStatus(
                request.has_param("status")
                    ? request.get_param_value("status")
                    : std::string("PENDING"));

            std::vector<VisitorRequest> requests;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                requests = context.visitorRequests.list(status);
            }

            Json list = Json::array();
            for (std::size_t i = 0; i < requests.size(); ++i) {
                list.push_back(requestToJson(requests[i]));
            }
            sendSuccess(response, list);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/visitor-requests/approve",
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
            int requestId = 0;
            if (!readInt(body, "id", requestId)) {
                sendError(response, 400, "缺少访客申请编号");
                return;
            }

            int recordId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                recordId = context.visitorRequests.approve(
                    requestId, user.id, context.visits);
            }
            Json data;
            data["recordId"] = recordId;
            sendSuccess(response, data, "审核通过，已生成签入记录");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/visitor-requests/reject",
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
            int requestId = 0;
            if (!readInt(body, "id", requestId)) {
                sendError(response, 400, "缺少访客申请编号");
                return;
            }
            std::string reason;
            if (!readString(body, "reason", reason)) {
                reason = std::string();
            }

            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.visitorRequests.reject(requestId, reason, user.id);
            }
            sendSuccess(response, Json::object(), "已拒绝该访客申请");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
