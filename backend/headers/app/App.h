#pragma once

#include <string>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"
#include "core/ResidentService.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "util/Optional.h"

namespace cvs {

// 成员二阶段控制台菜单：账号、居民调查、访客签入/签离、在访和历史查询。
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
    void handleChangePassword();
    Optional<Resident> chooseResident();
    void printResidents();
    void printVisits(const std::vector<VisitRecordView>& records);
};

} // namespace cvs
