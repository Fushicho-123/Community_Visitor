#include "web/modules/account/AccountModule.h"

#include <mutex>
#include <string>

#include "core/Models.h"
#include "web/ApiSupport.h"
#include "web/JsonUtil.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

namespace {

bool lockAndLogin(WebContext& context,
                  const std::string& username,
                  const std::string& password,
                  Optional<User>& login) {
    std::lock_guard<std::mutex> lock(context.databaseMutex);
    login = context.users.login(username, password);
    return static_cast<bool>(login);
}

bool readCaptcha(const Json& body,
                 std::string& captchaId,
                 std::string& captchaCode) {
    return readString(body, "captchaId", captchaId) &&
           readString(body, "captchaCode", captchaCode) &&
           !captchaId.empty() && !captchaCode.empty();
}

} // namespace

void registerAccountRoutes(httplib::Server& server, WebContext& context) {
    server.Get("/api/captcha", [&context](const httplib::Request&,
                                          httplib::Response& response) {
        try {
            const CaptchaChallenge challenge = context.captchas.create();
            Json data;
            data["captchaId"] = challenge.id;
            data["svg"] = challenge.svg;
            data["expiresIn"] = 300;
            response.set_header("Cache-Control", "no-store");
            sendSuccess(response, data);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/register", [&context](const httplib::Request& request,
                                           httplib::Response& response) {
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string username;
            std::string password;
            std::string captchaId;
            std::string captchaCode;
            if (!readString(body, "username", username) ||
                !readString(body, "password", password) ||
                !readCaptcha(body, captchaId, captchaCode)) {
                sendError(response, 400, "请输入用户名、密码和验证码");
                return;
            }
            if (username.empty() || password.empty()) {
                sendError(response, 400, "请输入用户名和密码");
                return;
            }
            if (password.size() < 6) {
                sendError(response, 400, "密码长度至少为 6 位");
                return;
            }
            if (!context.captchas.verify(captchaId, captchaCode)) {
                sendError(response, 400, "验证码错误或已过期，请刷新后重试");
                return;
            }

            int newUserId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                // 注册账号默认获得门岗权限；管理员只保留系统默认账号 admin。
                newUserId = context.users.createUser(username, password, "guard", 0);
            }
            Json data;
            data["id"] = newUserId;
            data["username"] = username;
            data["role"] = "guard";
            data["roleLabel"] = roleLabel("guard");
            sendSuccess(response, data, "注册成功，请使用新账号登录");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/login", [&context](const httplib::Request& request,
                                        httplib::Response& response) {
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string username;
            std::string password;
            std::string captchaId;
            std::string captchaCode;
            if (!readString(body, "username", username) ||
                !readString(body, "password", password) ||
                !readCaptcha(body, captchaId, captchaCode)) {
                sendError(response, 400, "请输入用户名、密码和验证码");
                return;
            }
            if (username.empty() || password.empty()) {
                sendError(response, 400, "请输入用户名和密码");
                return;
            }
            if (!context.captchas.verify(captchaId, captchaCode)) {
                sendError(response, 400, "验证码错误或已过期，请刷新后重试");
                return;
            }

            Optional<User> login;
            if (!lockAndLogin(context, username, password, login)) {
                sendError(response, 401, "用户名或密码错误");
                return;
            }

            const std::string token = context.sessions.create(*login);
            Json data;
            data["token"] = token;
            data["user"] = toJson(*login);
            sendSuccess(response, data, "登录成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/logout", [&context](const httplib::Request& request,
                                         httplib::Response& response) {
        const std::string token = bearerToken(request);
        if (!token.empty()) {
            context.sessions.remove(token);
        }
        sendSuccess(response, Json::object(), "已退出登录");
    });

    server.Get("/api/me", [&context](const httplib::Request& request,
                                     httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user)) {
            return;
        }
        sendSuccess(response, toJson(user));
    });

    server.Post("/api/change-password", [&context](const httplib::Request& request,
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

            std::string oldPassword;
            std::string newPassword;
            if (!readString(body, "oldPassword", oldPassword) ||
                !readString(body, "newPassword", newPassword)) {
                sendError(response, 400, "请输入原密码和新密码");
                return;
            }
            if (newPassword.size() < 6) {
                sendError(response, 400, "新密码长度至少为 6 位");
                return;
            }

            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.users.changePassword(user.id, oldPassword, newPassword);
            }
            sendSuccess(response, Json::object(), "密码修改成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Get("/api/users", [&context](const httplib::Request& request,
                                        httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            std::vector<User> users;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                users = context.users.listUsers();
            }
            Json list = Json::array();
            for (std::size_t i = 0; i < users.size(); ++i) {
                list.push_back(toJson(users[i]));
            }
            sendSuccess(response, list);
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/users", [&context](const httplib::Request& request,
                                         httplib::Response& response) {
        User operatorUser;
        if (!authenticate(request, response, context, operatorUser, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }

            std::string username;
            std::string password;
            std::string role;
            if (!readString(body, "username", username) ||
                !readString(body, "password", password) ||
                !readString(body, "role", role)) {
                sendError(response, 400, "请输入用户名、密码和角色");
                return;
            }
            if (role != "guard") {
                sendError(response, 400, "系统只保留默认管理员账号，新增用户只能是门岗");
                return;
            }

            int newUserId = 0;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                newUserId = context.users.createUser(username, password, role, operatorUser.id);
            }
            Json data;
            data["id"] = newUserId;
            sendSuccess(response, data, "门岗账号创建成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/users/update", [&context](const httplib::Request& request,
                                                httplib::Response& response) {
        User operatorUser;
        if (!authenticate(request, response, context, operatorUser, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            int userId = 0;
            std::string username;
            if (!readInt(body, "id", userId) ||
                !readString(body, "username", username)) {
                sendError(response, 400, "请输入用户编号和用户名");
                return;
            }
            std::string password;
            Json::const_iterator passwordIt = body.find("password");
            if (passwordIt != body.end()) {
                if (!passwordIt->is_string()) {
                    sendError(response, 400, "密码格式错误");
                    return;
                }
                password = passwordIt->get<std::string>();
            }

            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.users.updateUser(userId, username, password, operatorUser.id);
            }
            // 用户名或密码变更后，让被修改账号的旧会话退出，避免继续使用旧凭据。
            context.sessions.removeByUserId(userId);
            sendSuccess(response, Json::object(), "门岗账号修改成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    server.Post("/api/users/delete", [&context](const httplib::Request& request,
                                                httplib::Response& response) {
        User operatorUser;
        if (!authenticate(request, response, context, operatorUser, true)) {
            return;
        }
        try {
            Json body;
            if (!parseJsonBody(request, body)) {
                sendError(response, 400, "请求格式错误");
                return;
            }
            int userId = 0;
            if (!readInt(body, "id", userId)) {
                sendError(response, 400, "缺少要删除的用户编号");
                return;
            }

            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                context.users.deleteUser(userId, operatorUser.id);
            }
            // 如果被删除门岗正在其他浏览器中登录，立即让其会话失效。
            context.sessions.removeByUserId(userId);
            sendSuccess(response, Json::object(), "门岗账号删除成功");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
