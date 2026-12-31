#pragma once

#include "third_party/httplib.h"

namespace cvs {
namespace web {

class WebContext;

void registerVisitorRequestRoutes(httplib::Server& server, WebContext& context);

} // namespace web
} // namespace cvs
