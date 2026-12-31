#pragma once

#include <string>
#include <vector>

#include "core/AbnormalEventService.h"
#include "core/Database.h"
#include "core/ExportService.h"
#include "core/Models.h"
#include "core/ReportService.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "util/Optional.h"

namespace cvs {

// 表现层与业务流程编排。
// 服务对象只负责业务规则/数据访问，App 负责菜单、输入提示和结果展示。
class App {
public:
    explicit App(const std::string& databasePath);
    int run();

private:
    Database database_;
    std::string databasePath_;
    UserService users_;
    ResidentService residents_;
    VisitService visits_;
    ReportService reports_;
    AbnormalEventService abnormalEvents_;
    ExportService exports_;

    Optional<User> currentUser_;
    bool seededDemoData_ = false;

    void initialize();
    int visitOwnerScope() const;

    void printAdminMenu() const;
    void printGuardMenu() const;
    void runSession();

    void handleCheckIn();
    void handleCheckOut();
    void handleActiveVisits();
    void handleHistorySearch();
    void handleResidentsMenu();
    void handleUsersMenu();
    void handleAbnormalEventsMenu();
    void handleStatistics();
    void handleExport();
    void handleChangePassword();

    Optional<Resident> chooseResident();
    void printResidents();
    void printVisits(const std::vector<VisitRecordView>& records);
};

} // namespace cvs
