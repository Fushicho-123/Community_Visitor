#pragma once

#include <mutex>
#include <string>

#include "core/AbnormalEventService.h"
#include "core/Database.h"
#include "core/ExportService.h"
#include "core/ReportService.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitorRequestService.h"
#include "core/VisitService.h"
#include "web/CaptchaStore.h"
#include "web/SessionStore.h"
#include "web/VisitorQrStore.h"

namespace cvs {
namespace web {

// Web 层共享对象：把数据库、业务服务和会话放在一起，供各接口模块使用。
// 数据库连接对外只保留一个，因此所有请求处理都用 databaseMutex 串行化。
class WebContext {
public:
    WebContext(Database& databaseRef,
               UserService& userService,
               ResidentService& residentService,
               VisitService& visitService,
               ReportService& reportService,
               ExportService& exportService,
               const std::string& exportFilePath)
        : database(databaseRef),
          users(userService),
          residents(residentService),
          visits(visitService),
          reports(reportService),
          exports(exportService),
          visitorRequests(databaseRef),
          abnormalEvents(databaseRef),
          exportFilePath(exportFilePath) {}

    Database& database;
    UserService& users;
    ResidentService& residents;
    VisitService& visits;
    ReportService& reports;
    ExportService& exports;
    VisitorRequestService visitorRequests;
    AbnormalEventService abnormalEvents;
    SessionStore sessions;
    CaptchaStore captchas;
    VisitorQrStore visitorQr;
    std::mutex databaseMutex;
    std::string exportFilePath;

private:
    WebContext(const WebContext&);
    WebContext& operator=(const WebContext&);
};

} // namespace web
} // namespace cvs
