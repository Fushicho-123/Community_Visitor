#include "app/App.h"

#include <iostream>
#include <stdexcept>
#include <string>

#include "core/Bootstrap.h"
#include "util/Console.h"

namespace cvs {

namespace {

constexpr int kMaxSelectableId = 1000000;
} // namespace

App::App(const std::string& databasePath)
    : database_(databasePath),
      databasePath_(databasePath),
      users_(database_) {
    initialize();
}

void App::initialize() {
    const DatabaseSeedResult seed = initializeDatabase(database_, users_);
    seededUsers_ = seed.usersSeeded;
}

int App::run() {
    Console::printTitle("社区访客登记管理系统（成员一：账号与权限）");
    if (seededUsers_) {
        Console::printInfo("首次运行已创建演示账号。");
        std::cout << "  管理员：admin / admin123\n";
        std::cout << "  门岗：  guard / guard123\n";
    }
    Console::printInfo("数据文件：" + databasePath_ +
                       "（可用 --db 指定其他路径）");

    while (true) {
        std::cout << "\n1. 登录\n0. 退出\n";
        const int choice = Console::readInt("请选择: ", 0, 1);
        if (choice == 0) {
            break;
        }

        const std::string username = Console::readLine("用户名: ");
        const std::string password = Console::readLine("密码: ");
        try {
            auto user = users_.login(username, password);
            if (!user) {
                Console::printError("用户名或密码错误");
                continue;
            }
            currentUser_ = user;
            std::cout << "登录成功：" << user->username << "（"
                      << roleLabel(user->role) << "）\n";
            runSession();
            currentUser_.reset();
        } catch (const std::exception& e) {
            Console::printError(e.what());
        }
    }

    return 0;
}

void App::printAdminMenu() const {
    Console::printLine();
    std::cout << "当前用户：" << currentUser_->username << "（管理员）\n";
    std::cout << "  1. 用户管理\n";
    std::cout << "  2. 修改密码\n";
    std::cout << "  0. 退出登录\n";
}

void App::printGuardMenu() const {
    Console::printLine();
    std::cout << "当前用户：" << currentUser_->username << "（门岗）\n";
    std::cout << "  1. 修改密码\n";
    std::cout << "  0. 退出登录\n";
}

void App::runSession() {
    const bool isAdmin = currentUser_->role == "admin";
    while (currentUser_) {
        if (isAdmin) {
            printAdminMenu();
        } else {
            printGuardMenu();
        }
        const int choice = Console::readInt("请选择: ", 0, isAdmin ? 2 : 1);
        if (choice == 0) {
            currentUser_.reset();
            return;
        }

        try {
            if (isAdmin) {
                if (choice == 1) {
                    handleUsersMenu();
                } else if (choice == 2) {
                    handleChangePassword();
                }
            } else if (choice == 1) {
                handleChangePassword();
            }
        } catch (const std::exception& e) {
            Console::printError(e.what());
        }
    }
}

void App::handleUsersMenu() {
    while (true) {
        Console::printLine();
        std::cout << "用户管理\n";
        std::cout << "  1. 新增门岗\n";
        std::cout << "  2. 查看用户\n";
        std::cout << "  3. 修改门岗\n";
        std::cout << "  4. 删除门岗\n";
        std::cout << "  0. 返回\n";
        const int choice = Console::readInt("请选择: ", 0, 4);
        if (choice == 0) {
            return;
        }
        try {
            if (choice == 1) {
                Console::printInfo("系统只保留默认管理员 admin，新增用户只能是门岗。");
                const std::string username = Console::readLine("用户名: ");
                std::string password;
                std::string confirm;
                do {
                    password = Console::readLine("初始密码（至少6位）: ");
                    confirm = Console::readLine("确认密码: ");
                    if (password != confirm) {
                        Console::printError("两次密码输入不一致，请重新输入");
                    }
                } while (password != confirm);
                const int id = users_.createUser(
                    username, password, "guard", currentUser_->id);
                Console::printSuccess("门岗账号创建成功，ID：" + std::to_string(id));
            } else if (choice == 2) {
                for (const auto& user : users_.listUsers()) {
                    std::cout << "[" << user.id << "] " << user.username
                              << " | " << roleLabel(user.role)
                              << " | " << user.createdAt << "\n";
                }
            } else if (choice == 3) {
                for (const auto& user : users_.listUsers()) {
                    std::cout << "[" << user.id << "] " << user.username
                              << " | " << roleLabel(user.role)
                              << " | " << user.createdAt << "\n";
                }
                const int updateId = Console::readInt(
                    "要修改的门岗ID（输入0取消）: ", 0, kMaxSelectableId);
                if (updateId == 0) {
                    continue;
                }
                const std::string newUsername = Console::readLine("新用户名: ");
                const std::string newPassword = Console::readLine(
                    "新密码（留空表示不修改）: ", true);
                users_.updateUser(
                    updateId, newUsername, newPassword, currentUser_->id);
                Console::printSuccess("门岗账号修改成功");
            } else {
                for (const auto& user : users_.listUsers()) {
                    std::cout << "[" << user.id << "] " << user.username
                              << " | " << roleLabel(user.role)
                              << " | " << user.createdAt << "\n";
                }
                const int deleteId = Console::readInt(
                    "要删除的门岗ID（输入0取消）: ", 0, kMaxSelectableId);
                if (deleteId == 0) {
                    continue;
                }
                users_.deleteUser(deleteId, currentUser_->id);
                Console::printSuccess("门岗账号删除成功");
            }
        } catch (const std::exception& e) {
            Console::printError(e.what());
        }
    }
}

void App::handleChangePassword() {
    const std::string oldPassword = Console::readLine("原密码: ");
    std::string newPassword;
    std::string confirm;
    do {
        newPassword = Console::readLine("新密码（至少6位）: ");
        confirm = Console::readLine("确认新密码: ");
        if (newPassword != confirm) {
            Console::printError("两次密码输入不一致，请重新输入");
        }
    } while (newPassword != confirm);
    users_.changePassword(currentUser_->id, oldPassword, newPassword);
    Console::printSuccess("密码修改成功");
}

} // namespace cvs
