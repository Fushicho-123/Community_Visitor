#pragma once

#include <string>

#include "core/Database.h"
#include "core/UserService.h"
#include "util/Optional.h"

namespace cvs {

// 成员一阶段控制台菜单：登录、用户管理、修改密码。
// 居民、来访、异常事件、报表和导出在后续成员中逐步加入。
class App {
public:
    explicit App(const std::string& databasePath);
    int run();

private:
    Database database_;
    std::string databasePath_;
    UserService users_;
    Optional<User> currentUser_;
    bool seededUsers_ = false;

    void initialize();
    void printAdminMenu() const;
    void printGuardMenu() const;
    void runSession();
    void handleUsersMenu();
    void handleChangePassword();
};

} // namespace cvs
