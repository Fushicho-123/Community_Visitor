#pragma once

#include <exception>
#include <string>

#include "core/Models.h"
#include "third_party/httplib.h"
#include "third_party/nlohmann/json.hpp"

namespace cvs {
namespace web {

class WebContext;

using Json = nlohmann::json;

void sendJson(httplib::Response& response, const Json& body, int status = 200);
void sendSuccess(httplib::Response& response, const Json& data,
                 const std::string& message = "ok");
void sendError(httplib::Response& response, int status, const std::string& message);
void sendException(httplib::Response& response, const std::exception& ex);

bool parseJsonBody(const httplib::Request& request, Json& body);
bool readString(const Json& body, const char* key, std::string& value);
bool readInt(const Json& body, const char* key, int& value);

std::string bearerToken(const httplib::Request& request);

// 校验 Authorization: Bearer token；requireAdmin 为 true 时同时校验管理员角色。
bool authenticate(const httplib::Request& request,
                  httplib::Response& response,
                  WebContext& context,
                  User& user,
                  bool requireAdmin = false);

} // namespace web
} // namespace cvs
