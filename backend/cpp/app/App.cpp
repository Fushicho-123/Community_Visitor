#include "app/App.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "util/Console.h"
#include "core/Bootstrap.h"
#include "util/PathUtil.h"

namespace cvs {

namespace {

constexpr int kMaxSelectableId = 1000000;
} // namespace

App::App(const std::string& databasePath)
    : database_(databasePath),
      databasePath_(databasePath),
      users_(database_),
      residents_(database_),
      visits_(database_),
      reports_(database_),
      abnormalEvents_(database_),
      exports_(visits_, abnormalEvents_) {
    initialize();
}

void App::initialize() {
    // 每次启动都执行 IF NOT EXISTS，兼容首次运行和升级新增表/索引。
    const DatabaseSeedResult seed = initializeDatabase(database_, users_, residents_);
    seededDemoData_ = seed.usersSeeded;
}

int App::run() {
    Console::printTitle("社区访客登记管理系统");
    if (seededDemoData_) {
        Console::printInfo("首次运行已创建演示账号和 3 条居民档案。");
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
    std::cout << "  1. 访客签入\n";
    std::cout << "  2. 访客签离\n";
    std::cout << "  3. 当前在访访客\n";
    std::cout << "  4. 历史记录查询\n";
    std::cout << "  5. 居民档案管理\n";
    std::cout << "  6. 用户管理\n";
    std::cout << "  7. 异常事件处理登记\n";
    std::cout << "  8. 统计报表\n";
    std::cout << "  9. 导出 CSV\n";
    std::cout << " 10. 修改密码\n";
    std::cout << "  0. 退出登录\n";
}

void App::printGuardMenu() const {
    Console::printLine();
    std::cout << "当前用户：" << currentUser_->username << "（门岗）\n";
    std::cout << "  （在访和历史只显示本人登记的来访记录）\n";
    std::cout << "  1. 访客签入\n";
    std::cout << "  2. 访客签离\n";
    std::cout << "  3. 当前在访访客\n";
    std::cout << "  4. 历史记录查询\n";
    std::cout << "  5. 异常事件处理登记\n";
    std::cout << "  6. 修改密码\n";
    std::cout << "  0. 退出登录\n";
}

int App::visitOwnerScope() const {
    if (!currentUser_ || currentUser_->role == "admin") {
        return 0;
    }
    return currentUser_->id;
}

void App::runSession() {
    const bool isAdmin = currentUser_->role == "admin";
    while (currentUser_) {
        if (isAdmin) {
            printAdminMenu();
        } else {
            printGuardMenu();
        }
        const int choice = Console::readInt("请选择: ", 0, isAdmin ? 10 : 6);
        if (choice == 0) {
            currentUser_.reset();
            return;
        }

        try {
            switch (choice) {
                case 1: handleCheckIn(); break;
                case 2: handleCheckOut(); break;
                case 3: handleActiveVisits(); break;
                case 4: handleHistorySearch(); break;
                case 5:
                    if (isAdmin) {
                        handleResidentsMenu();
                    } else {
                        handleAbnormalEventsMenu();
                    }
                    break;
                case 6:
                    if (isAdmin) {
                        handleUsersMenu();
                    } else {
                        handleChangePassword();
                    }
                    break;
                case 7:
                    if (isAdmin) handleAbnormalEventsMenu();
                    break;
                case 8:
                    if (isAdmin) handleStatistics();
                    break;
                case 9:
                    if (isAdmin) handleExport();
                    break;
                case 10:
                    if (isAdmin) handleChangePassword();
                    break;
                default:
                    break;
            }
        } catch (const std::exception& e) {
            Console::printError(e.what());
        }
    }
}

void App::printResidents() {
    const auto residents = residents_.listAll();
    if (residents.empty()) {
        Console::printInfo("暂无居民档案");
        return;
    }
    std::cout << Console::padRight("ID", 6)
              << Console::padRight("姓名", 16)
              << Console::padRight("楼栋", 12)
              << Console::padRight("单元", 10)
              << Console::padRight("房间", 10)
              << "电话\n";
    for (const auto& resident : residents) {
        std::cout << Console::padRight(std::to_string(resident.id), 6)
                  << Console::padRight(resident.name, 16)
                  << Console::padRight(resident.building, 12)
                  << Console::padRight(resident.unit, 10)
                  << Console::padRight(resident.room, 10)
                  << resident.phone << "\n";
    }
}

Optional<Resident> App::chooseResident() {
    printResidents();
    while (true) {
        const int residentId = Console::readInt(
            "被访居民ID（输入0取消）: ", 0, kMaxSelectableId);
        if (residentId == 0) {
            return Optional<Resident>();
        }
        auto resident = residents_.findById(residentId);
        if (resident) {
            return resident;
        }
        Console::printError("居民ID不存在，请重新输入");
    }
}

void App::printVisits(const std::vector<VisitRecordView>& records) {
    if (records.empty()) {
        Console::printInfo("暂无来访记录");
        return;
    }
    for (const auto& record : records) {
        std::cout << "[记录 " << record.recordId << "] "
                  << record.visitorName << " | 电话 " << record.phone;
        if (!record.licensePlate.empty()) {
            std::cout << " | 车牌 " << record.licensePlate;
        }
        std::cout << "\n";
        std::cout << "    被访：" << record.building << record.unit << record.room
                  << " " << record.residentName
                  << " | 事由：" << record.purpose << "\n";
        std::cout << "    进入：" << record.checkInTime;
        if (!record.checkOutTime.empty()) {
            std::cout << " | 离开：" << record.checkOutTime;
        }
        std::cout << " | 状态：" << statusLabel(record.status);
        if (!record.checkInUser.empty()) {
            std::cout << " | 登记：" << record.checkInUser;
        }
        if (!record.checkOutUser.empty()) {
            std::cout << " | 签离：" << record.checkOutUser;
        }
        std::cout << "\n";
    }
}

void App::handleCheckIn() {
    auto existingResidents = residents_.listAll();
    if (existingResidents.empty()) {
        Console::printError("暂无居民档案，请先由管理员添加居民");
        return;
    }

    auto resident = chooseResident();
    if (!resident) {
        return;
    }

    std::string visitorName = Console::readLine("访客姓名: ");
    std::string phone = Console::readLine("手机号: ");
    const Optional<Visitor> existing =
        visits_.findVisitorProfile(visitorName, phone);
    if (existing) {
        Console::printInfo("发现历史访客信息，可回车沿用单位/车牌，也可输入新值更新。");
    }
    std::string company = Console::readLine(
        existing && !existing->company.empty()
            ? "单位（回车沿用：" + existing->company + "）: "
            : "单位（可留空）: ",
        true);
    if (company.empty() && existing) {
        company = existing->company;
    }
    std::string licensePlate = Console::readLine(
        existing && !existing->licensePlate.empty()
            ? "车牌（回车沿用：" + existing->licensePlate + "）: "
            : "车牌（可留空）: ",
        true);
    if (licensePlate.empty() && existing) {
        licensePlate = existing->licensePlate;
    }
    std::string purpose = Console::readLine("来访事由: ");

    CheckInRequest request;
    request.visitorName = visitorName;
    request.phone = phone;
    request.company = company;
    request.licensePlate = licensePlate;
    request.residentId = resident->id;
    request.purpose = purpose;

    const auto result = visits_.checkIn(request, currentUser_->id);
    Console::printSuccess("签入成功，记录编号：" + std::to_string(result.recordId) +
                          "，进入时间：" + result.checkInTime +
                          (result.visitorReused ? "（复用已有访客档案）" : ""));
}

void App::handleCheckOut() {
    const auto active = visits_.activeVisits(visitOwnerScope());
    if (active.empty()) {
        Console::printInfo("当前没有在访访客");
        return;
    }
    printVisits(active);
    const int recordId = Console::readInt(
        "请输入要签离的记录ID（输入0取消）: ", 0, kMaxSelectableId);
    if (recordId == 0) {
        return;
    }
    const std::string time =
        visits_.checkOut(recordId, currentUser_->id, visitOwnerScope());
    Console::printSuccess("签离成功，离开时间：" + time);
}

void App::handleActiveVisits() {
    printVisits(visits_.activeVisits(visitOwnerScope()));
}

void App::handleHistorySearch() {
    const std::string keyword = Console::readLine(
        "关键词（姓名/电话/车牌/楼栋/房间/事由，留空查看最近记录）: ", true);
    auto records = visits_.searchHistory(keyword, 50, visitOwnerScope());
    printVisits(records);
    Console::printInfo("最多显示最近 50 条记录。");
}

void App::handleResidentsMenu() {
    while (true) {
        Console::printLine();
        std::cout << "居民档案管理\n";
        std::cout << "  1. 添加居民\n";
        std::cout << "  2. 查看居民\n";
        std::cout << "  3. 修改居民\n";
        std::cout << "  4. 删除居民\n";
        std::cout << "  0. 返回\n";
        const int choice = Console::readInt("请选择: ", 0, 4);
        if (choice == 0) {
            return;
        }
        try {
            if (choice == 1) {
                const std::string name = Console::readLine("居民姓名: ");
                const std::string building = Console::readLine("楼栋（如 1号楼）: ");
                const std::string unit = Console::readLine("单元（如 1单元）: ");
                const std::string room = Console::readLine("房间号（如 101）: ");
                const std::string phone = Console::readLine("联系电话（可留空）: ", true);
                const int id = residents_.addResident(name, building, unit, room, phone);
                Console::printSuccess("居民档案创建成功，ID：" + std::to_string(id));
            } else if (choice == 2) {
                printResidents();
            } else if (choice == 3) {
                printResidents();
                const int id = Console::readInt("要修改的居民ID（输入0取消）: ",
                                                0, kMaxSelectableId);
                if (id == 0) {
                    continue;
                }
                const Optional<Resident> existing = residents_.findById(id);
                if (!existing) {
                    throw std::runtime_error("居民档案不存在");
                }
                const std::string name = Console::readLine(
                    "新姓名（留空保留原值）: ", true);
                const std::string building = Console::readLine(
                    "新楼栋（留空保留原值）: ", true);
                const std::string unit = Console::readLine(
                    "新单元（留空保留原值）: ", true);
                const std::string room = Console::readLine(
                    "新房间号（留空保留原值）: ", true);
                const std::string phone = Console::readLine(
                    "新联系电话（留空保留原值）: ", true);
                residents_.updateResident(
                    id,
                    name.empty() ? existing->name : name,
                    building.empty() ? existing->building : building,
                    unit.empty() ? existing->unit : unit,
                    room.empty() ? existing->room : room,
                    phone.empty() ? existing->phone : phone);
                Console::printSuccess("居民档案修改成功");
            } else {
                printResidents();
                const int id = Console::readInt("要删除的居民ID（输入0取消）: ",
                                                0, kMaxSelectableId);
                if (id == 0) {
                    continue;
                }
                residents_.deleteResident(id);
                Console::printSuccess("居民档案删除成功");
            }
        } catch (const std::exception& e) {
            Console::printError(e.what());
        }
    }
}

void App::handleAbnormalEventsMenu() {
    while (true) {
        Console::printLine();
        std::cout << "异常事件处理登记\n";
        std::cout << "  1. 新增异常事件\n";
        std::cout << "  2. 查看异常事件\n";
        std::cout << "  3. 填写处理结果\n";
        std::cout << "  0. 返回\n";
        const int choice = Console::readInt("请选择: ", 0, 3);
        if (choice == 0) {
            return;
        }
        try {
            if (choice == 1) {
                const std::string eventTime =
                    Console::readLine("事件时间（回车为当前时间）: ", true);
                const std::string location =
                    Console::readLine("地点（可留空）: ", true);
                const std::string eventType = Console::readLine("事件类型: ");
                const std::string description = Console::readLine("事件描述: ");
                const std::string result =
                    Console::readLine("处理结果（可留空）: ", true);
                const int id = abnormalEvents_.add(eventTime, location, eventType,
                                                   description, result,
                                                   currentUser_->id);
                Console::printSuccess("异常事件登记成功，编号：" +
                                      std::to_string(id));
            } else if (choice == 2) {
                const auto events = abnormalEvents_.list();
                if (events.empty()) {
                    Console::printInfo("暂无异常事件");
                } else {
                    for (const auto& event : events) {
                        std::cout << "[异常事件 " << event.id << "] "
                                  << event.eventTime << " | " << event.location
                                  << " | " << event.eventType << "\n";
                        std::cout << "    描述：" << event.description << "\n";
                        std::cout << "    处理结果：" << event.handlingResult
                                  << " | 登记人：" << event.handlerUsername
                                  << "\n";
                    }
                }
            } else {
                const auto events = abnormalEvents_.list();
                if (events.empty()) {
                    Console::printInfo("暂无异常事件");
                    continue;
                }
                for (const auto& event : events) {
                    std::cout << "[" << event.id << "] " << event.eventTime
                              << " | " << event.eventType << " | "
                              << event.description << "\n";
                }
                const int id = Console::readInt(
                    "要填写处理结果的事件ID（输入0取消）: ", 0,
                    kMaxSelectableId);
                if (id == 0) {
                    continue;
                }
                const AbnormalEvent* target = nullptr;
                for (const auto& event : events) {
                    if (event.id == id) {
                        target = &event;
                        break;
                    }
                }
                if (!target) {
                    Console::printError("异常事件编号不存在");
                    continue;
                }
                const std::string result = Console::readLine("处理结果: ");
                abnormalEvents_.update(target->id, target->eventTime,
                                       target->location, target->eventType,
                                       target->description, result);
                Console::printSuccess("异常事件处理结果已更新");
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

void App::handleStatistics() {
    const auto statistics = reports_.computeStatistics();
    std::ostringstream average;
    average << std::fixed << std::setprecision(1) << statistics.averageMinutes;

    Console::printLine();
    std::cout << "统计报表\n";
    std::cout << "  访客档案总数：" << statistics.totalVisitors << "\n";
    std::cout << "  来访记录总数：" << statistics.totalRecords << "\n";
    std::cout << "  当前在访人数：" << statistics.activeVisits << "\n";
    std::cout << "  今日签入次数：" << statistics.todayCheckIns << "\n";
    std::cout << "  今日签离次数：" << statistics.todayCheckOuts << "\n";
    std::cout << "  异常事件数：  " << statistics.abnormalEventCount << "\n";
    std::cout << "  已签离平均停留：" << average.str() << " 分钟\n";

    std::cout << "  热门楼栋：";
    if (statistics.topBuildings.empty()) {
        std::cout << "暂无";
    } else {
        for (std::size_t i = 0; i < statistics.topBuildings.size(); ++i) {
            if (i) std::cout << "，";
            std::cout << statistics.topBuildings[i].first << "（"
                      << statistics.topBuildings[i].second << "次）";
        }
    }
    std::cout << "\n";

    std::cout << "  热门事由：";
    if (statistics.topPurposes.empty()) {
        std::cout << "暂无";
    } else {
        for (std::size_t i = 0; i < statistics.topPurposes.size(); ++i) {
            if (i) std::cout << "，";
            std::cout << statistics.topPurposes[i].first << "（"
                      << statistics.topPurposes[i].second << "次）";
        }
    }
    std::cout << "\n";
}

void App::handleExport() {
    const std::string parent = PathUtil::parentDirectory(databasePath_);
    const std::string directory = parent.empty() ? "data" : parent;
    const std::string target = PathUtil::join(directory, "visits_export.csv");
    const std::string saved = exports_.exportAll(target);
    Console::printSuccess("已导出访客记录：" + PathUtil::absolute(saved));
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
