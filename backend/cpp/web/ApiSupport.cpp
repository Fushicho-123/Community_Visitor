#include "web/ApiSupport.h"

#include <stdexcept>

#include "web/WebContext.h"

namespace cvs {
namespace web {

void sendJson(httplib::Response& response, const Json& body, int status) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
}

void sendSuccess(httplib::Response& response, const Json& data,
                 const std::string& message) {
    Json body;
    body["code"] = 0;
    body["message"] = message;
    body["data"] = data;
    sendJson(response, body);
}

void sendError(httplib::Response& response, int status, const std::string& message) {
    Json body;
    body["code"] = status;
    body["message"] = message;
    sendJson(response, body, status);
}

void sendException(httplib::Response& response, const std::exception& ex) {
    sendError(response, 400, ex.what());
}

bool parseJsonBody(const httplib::Request& request, Json& body) {
    try {
        body = Json::parse(request.body);
        return body.is_object();
    } catch (const std::exception&) {
        return false;
    }
}

bool readString(const Json& body, const char* key, std::string& value) {
    if (!body.is_object()) {
        return false;
    }
    const Json::const_iterator it = body.find(key);
    if (it == body.end() || !it->is_string()) {
        return false;
    }
    value = it->get<std::string>();
    return true;
}

bool readInt(const Json& body, const char* key, int& value) {
    if (!body.is_object()) {
        return false;
    }
    const Json::const_iterator it = body.find(key);
    if (it == body.end()) {
        return false;
    }
    try {
        if (it->is_number_integer()) {
            value = it->get<int>();
            return true;
        }
        if (it->is_number_unsigned()) {
            value = static_cast<int>(it->get<unsigned int>());
            return true;
        }
        if (it->is_string()) {
            const std::string text = it->get<std::string>();
            std::size_t used = 0;
            const int parsed = std::stoi(text, &used);
            if (used == text.size()) {
                value = parsed;
                return true;
            }
        }
    } catch (const std::exception&) {
    }
    return false;
}

std::string bearerToken(const httplib::Request& request) {
    const std::string header = request.get_header_value("Authorization");
    const std::string prefix = "Bearer ";
    if (header.size() <= prefix.size()) {
        return std::string();
    }
    if (header.compare(0, prefix.size(), prefix) != 0) {
        return std::string();
    }
    return header.substr(prefix.size());
}

bool authenticate(const httplib::Request& request,
                  httplib::Response& response,
                  WebContext& context,
                  User& user,
                  bool requireAdmin) {
    const std::string token = bearerToken(request);
    if (token.empty()) {
        sendError(response, 401, "未登录");
        return false;
    }
    if (!context.sessions.find(token, user)) {
        sendError(response, 401, "登录已失效，请重新登录");
        return false;
    }
    if (requireAdmin && user.role != "admin") {
        sendError(response, 403, "无权限");
        return false;
    }
    return true;
}

} // namespace web
} // namespace cvs
