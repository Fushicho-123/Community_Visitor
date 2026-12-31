#include "web/JsonUtil.h"

namespace cvs {
namespace web {

Json toJson(const User& user) {
    Json body;
    body["id"] = user.id;
    body["username"] = user.username;
    body["role"] = user.role;
    body["roleLabel"] = roleLabel(user.role);
    body["createdAt"] = user.createdAt;
    return body;
}

} // namespace web
} // namespace cvs
