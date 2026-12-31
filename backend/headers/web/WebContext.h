#pragma once

#include <mutex>
#include <string>

#include "core/AbnormalEventService.h"
#include "core/Database.h"
#include "core/ExportService.h"
#include "core/ReportService.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "web/CaptchaStore.h"
#include "web/SessionStore.h"

namespace cvs {
namespace web {

// 成员三阶段 Web 层共享对象：账号、居民、来访、异常事件、统计和导出。
class WebContext {
public:
    WebContext(Database& databaseRef,
               UserService& userService,
               ResidentService& residentService,
               VisitService& visitService,
               ReportService& reportService,
               ExportService& exportService,
               const std::string& exportFilePathValue)
        : database(databaseRef),
          users(userService),
          residents(residentService),
          visits(visitService),
          reports(reportService),
          exports(exportService),
          abnormalEvents(databaseRef),
          exportFilePath(exportFilePathValue) {}

    Database& database;
    UserService& users;
    ResidentService& residents;
    VisitService& visits;
    ReportService& reports;
    ExportService& exports;
    AbnormalEventService abnormalEvents;
    SessionStore sessions;
    CaptchaStore captchas;
    std::mutex databaseMutex;
    std::string exportFilePath;

private:
    WebContext(const WebContext&);
    WebContext& operator=(const WebContext&);
};

} // namespace web
} // namespace cvs
