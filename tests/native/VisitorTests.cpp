#include "CppUnitTest.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/AbnormalEventService.h"
#include "core/Database.h"
#include "core/ExportService.h"
#include "core/PasswordHasher.h"
#include "core/ResidentService.h"
#include "core/Schema.h"
#include "core/UserService.h"
#include "core/VisitService.h"
#include "core/VisitorRequestService.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace VisitorNativeTests
{
    TEST_CLASS(PasswordHasherTests)
    {
    public:
        TEST_METHOD(HashIsDeterministic)
        {
            const std::string salt = "0011223344556677";
            const std::string first = cvs::PasswordHasher::hash("secret123", salt);
            const std::string second = cvs::PasswordHasher::hash("secret123", salt);
            Assert::IsTrue(first == second, L"同一密码和盐应得到相同哈希");
            Assert::IsTrue(first.size() == 16, L"当前演示哈希应为 16 位十六进制");
        }

        TEST_METHOD(VerifyAcceptsCorrectPasswordAndRejectsWrongPassword)
        {
            const std::string salt = "8877665544332211";
            const std::string stored = cvs::PasswordHasher::hash("secret123", salt);
            Assert::IsTrue(cvs::PasswordHasher::verify("secret123", salt, stored));
            Assert::IsTrue(!cvs::PasswordHasher::verify("secret124", salt, stored));
        }
    };

    TEST_CLASS(UserServiceTests)
    {
    public:
        TEST_METHOD(LoginSucceedsForSeedAccountAndFailsForWrongPassword)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            users.createUser("admin", "admin123", "admin", 0);

            cvs::Optional<cvs::User> login = users.login("admin", "admin123");
            Assert::IsTrue(static_cast<bool>(login), L"正确密码应登录成功");
            Assert::IsTrue(login->role == "admin", L"角色应为 admin");

            cvs::Optional<cvs::User> failed = users.login("admin", "wrong-pass");
            Assert::IsTrue(!static_cast<bool>(failed), L"错误密码不应登录成功");
        }

        TEST_METHOD(CannotCreateSecondAdmin)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            users.createUser("admin", "admin123", "admin", 0);

            bool rejected = false;
            try
            {
                users.createUser("admin2", "admin123", "admin", 0);
            }
            catch (const std::runtime_error&)
            {
                rejected = true;
            }
            Assert::IsTrue(rejected, L"系统只允许保留一个默认管理员账号");

            const int guardId = users.createUser("guard2", "guard123", "guard", 0);
            Assert::IsTrue(guardId > 0, L"新增门岗账号应成功");
        }

        TEST_METHOD(UpdateGuardChangesUsernameAndPassword)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            const int adminId = users.createUser("admin", "admin123", "admin", 0);
            const int guardId = users.createUser("guard2", "guard123", "guard", 0);

            users.updateUser(guardId, "guard3", "newpass123", adminId);
            const cvs::Optional<cvs::User> updated =
                users.login("guard3", "newpass123");
            Assert::IsTrue(static_cast<bool>(updated), L"修改后的门岗应能用新用户名和新密码登录");
            Assert::IsTrue(!static_cast<bool>(users.login("guard2", "guard123")),
                           L"旧用户名应不能再登录");
        }

        TEST_METHOD(DeleteGuardAndProtectDefaultAdmin)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            const int adminId = users.createUser("admin", "admin123", "admin", 0);
            const int guardId = users.createUser("guard2", "guard123", "guard", 0);

            bool adminProtected = false;
            try
            {
                users.deleteUser(adminId, adminId);
            }
            catch (const std::runtime_error&)
            {
                adminProtected = true;
            }
            Assert::IsTrue(adminProtected, L"默认管理员账号不能删除");

            users.deleteUser(guardId, adminId);
            Assert::IsTrue(users.listUsers().size() == static_cast<std::size_t>(1),
                           L"删除门岗后用户列表只剩管理员");
            Assert::IsTrue(!static_cast<bool>(users.login("guard2", "guard123")),
                           L"被删除的门岗不能再登录");
        }
    };

    TEST_CLASS(ResidentServiceTests)
    {
    public:
        TEST_METHOD(UpdateResidentChangesFields)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::ResidentService residents(db);
            const int residentId = residents.addResident(
                "原居民", "1号楼", "1单元", "101", "13800000000");

            residents.updateResident(
                residentId, "新居民", "2号楼", "2单元", "202", "13900000000");

            const cvs::Optional<cvs::Resident> updated = residents.findById(residentId);
            Assert::IsTrue(static_cast<bool>(updated), L"更新后居民档案应存在");
            Assert::IsTrue(updated->name == "新居民", L"居民姓名应更新");
            Assert::IsTrue(updated->building == "2号楼", L"楼栋应更新");
            Assert::IsTrue(updated->unit == "2单元", L"单元应更新");
            Assert::IsTrue(updated->room == "202", L"房间号应更新");
            Assert::IsTrue(updated->phone == "13900000000", L"联系电话应更新");
        }

        TEST_METHOD(UpdateResidentRejectsDuplicateRoom)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::ResidentService residents(db);
            residents.addResident("居民甲", "1号楼", "1单元", "101", "13800000000");
            const int secondId = residents.addResident(
                "居民乙", "2号楼", "2单元", "202", "13800000002");

            bool rejected = false;
            try
            {
                residents.updateResident(
                    secondId, "搬家后的居民乙", "1号楼", "1单元", "101", "13900000002");
            }
            catch (const std::runtime_error&)
            {
                rejected = true;
            }

            Assert::IsTrue(rejected, L"修改到已存在的房间号应被拒绝");
            const cvs::Optional<cvs::Resident> unchanged = residents.findById(secondId);
            Assert::IsTrue(unchanged->name == "居民乙", L"被拒绝的修改不应改变姓名");
            Assert::IsTrue(unchanged->room == "202", L"被拒绝的修改不应改变房间号");
        }

        TEST_METHOD(DeleteResidentHidesAndAllowsRoomReuse)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::ResidentService residents(db);
            const int oldId = residents.addResident(
                "居民甲", "1号楼", "1单元", "101", "13800000000");

            residents.deleteResident(oldId);
            Assert::IsTrue(residents.listAll().empty(), L"删除居民后列表不再显示");
            Assert::IsTrue(!static_cast<bool>(residents.findById(oldId)),
                           L"删除居民后按编号查询不到");

            const int newId = residents.addResident(
                "新居民", "1号楼", "1单元", "101", "13900000000");
            Assert::IsTrue(newId > 0, L"删除后同一房间可以添加新居民");
            Assert::IsTrue(residents.listAll().size() == static_cast<std::size_t>(1),
                           L"居民列表只显示新居民");
        }
    };

    TEST_CLASS(VisitServiceTests)
    {
    public:
        TEST_METHOD(CheckInAndCheckOutFlowWorks)
        {
            TestContext context;
            cvs::VisitService visits(context.db);
            cvs::CheckInRequest request =
                makeRequest(context.residentId, "测试访客", "13900000000",
                            "湘A12345");

            const cvs::CheckInResult result = visits.checkIn(request, context.userId);
            Assert::IsTrue(result.recordId > 0, L"签入应返回记录ID");
            Assert::IsTrue(!result.visitorReused, L"首次签入不应复用访客档案");
            Assert::IsTrue(visits.activeVisits().size() == static_cast<std::size_t>(1),
                           L"签入后应有一条在访记录");

            const cvs::Optional<cvs::Visitor> visitor =
                visits.findVisitorProfile("测试访客", "13900000000");
            Assert::IsTrue(static_cast<bool>(visitor), L"应能按姓名+手机号找到访客信息");
            Assert::IsTrue(visitor->licensePlate == "湘A12345", L"访客信息应保存车牌");

            const std::string checkOutTime =
                visits.checkOut(result.recordId, context.userId);
            Assert::IsTrue(!checkOutTime.empty(), L"签离应返回离开时间");
            Assert::IsTrue(visits.activeVisits().empty(), L"签离后在访记录应为空");
        }

        TEST_METHOD(DuplicateActiveVisitIsRejected)
        {
            TestContext context;
            cvs::VisitService visits(context.db);
            cvs::CheckInRequest request =
                makeRequest(context.residentId, "重复访客", "13900000001", "");
            visits.checkIn(request, context.userId);

            bool rejected = false;
            try
            {
                visits.checkIn(request, context.userId);
            }
            catch (const std::runtime_error&)
            {
                rejected = true;
            }
            Assert::IsTrue(rejected, L"同一姓名+手机号在访时再次签入应抛出业务异常");
            Assert::IsTrue(visits.activeVisits().size() == static_cast<std::size_t>(1),
                           L"被拒绝的重复签入不应新增记录");
        }

        TEST_METHOD(OwnerScopeFiltersVisitsAndProtectsCheckout)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            users.createUser("admin", "admin123", "admin", 0);
            const int guardA = users.createUser("guardA", "guard123", "guard", 0);
            const int guardB = users.createUser("guardB", "guard123", "guard", 0);
            cvs::ResidentService residents(db);
            const int residentId = residents.addResident(
                "测试居民", "9号楼", "1单元", "901", "13800000000");
            cvs::VisitService visits(db);

            const cvs::CheckInResult resultA = visits.checkIn(
                makeRequest(residentId, "访客A", "13900000011", ""), guardA);
            const cvs::CheckInResult resultB = visits.checkIn(
                makeRequest(residentId, "访客B", "13900000012", ""), guardB);

            Assert::IsTrue(visits.activeVisits(guardA).size() == static_cast<std::size_t>(1),
                           L"门岗A只能看到自己登记的在访记录");
            Assert::IsTrue(visits.activeVisits(guardB).size() == static_cast<std::size_t>(1),
                           L"门岗B只能看到自己登记的在访记录");
            Assert::IsTrue(visits.activeVisits(0).size() == static_cast<std::size_t>(2),
                           L"管理员可以看到全部在访记录");
            Assert::IsTrue(visits.searchHistory("访客A", 50, guardA).size() ==
                               static_cast<std::size_t>(1),
                           L"门岗A历史可以查到自己的记录");
            Assert::IsTrue(visits.searchHistory("访客A", 50, guardB).empty(),
                           L"门岗B历史查不到门岗A的记录");

            bool rejected = false;
            try
            {
                visits.checkOut(resultB.recordId, guardA, guardA);
            }
            catch (const cvs::VisitPermissionError&)
            {
                rejected = true;
            }
            Assert::IsTrue(rejected, L"门岗不能签离其他门岗登记的记录");

            const std::string checkOutTime =
                visits.checkOut(resultA.recordId, guardA, guardA);
            Assert::IsTrue(!checkOutTime.empty(), L"门岗可以签离自己登记的记录");
            Assert::IsTrue(visits.activeVisits(guardA).empty(),
                           L"签离后门岗A在访记录为空");
            Assert::IsTrue(visits.activeVisits(0).size() == static_cast<std::size_t>(1),
                           L"管理员仍能看到门岗B的在访记录");
        }

        TEST_METHOD(SameNamePhoneReusesProfileAndUpdatesInfo)
        {
            TestContext context;
            cvs::VisitService visits(context.db);
            cvs::CheckInRequest first =
                makeRequest(context.residentId, "复用访客", "13900000020", "湘A00001");
            first.company = "旧单位";
            const cvs::CheckInResult firstResult = visits.checkIn(first, context.userId);
            visits.checkOut(firstResult.recordId, context.userId);

            cvs::CheckInRequest second =
                makeRequest(context.residentId, "复用访客", "13900000020", "湘B00002");
            second.company = "新单位";
            const cvs::CheckInResult secondResult =
                visits.checkIn(second, context.userId);

            Assert::IsTrue(secondResult.visitorReused, L"同一姓名+手机号再次签入应复用访客信息");
            const cvs::Optional<cvs::Visitor> profile =
                visits.findVisitorProfile("复用访客", "13900000020");
            Assert::IsTrue(static_cast<bool>(profile), L"应存在访客信息档案");
            Assert::IsTrue(profile->company == "新单位", L"访客手动修改的单位应更新");
            Assert::IsTrue(profile->licensePlate == "湘B00002", L"访客手动修改的车牌应更新");

            const auto visitorColumns = context.db.query("PRAGMA table_info(visitors);");
            bool hasIdCard = false;
            for (std::size_t i = 0; i < visitorColumns.size(); ++i)
            {
                if (visitorColumns[i].at("name") == "id_card")
                {
                    hasIdCard = true;
                }
            }
            Assert::IsTrue(!hasIdCard, L"最终版访客信息表不应保存证件号码");
        }

    private:
        struct TestContext
        {
            cvs::Database db;
            int userId;
            int residentId;

            TestContext() : db(":memory:"), userId(0), residentId(0)
            {
                db.exec(cvs::schemaSql());
                cvs::UserService users(db);
                userId = users.createUser("tester", "tester123", "guard", 0);
                cvs::ResidentService residents(db);
                residentId = residents.addResident("测试居民", "9号楼", "1单元", "901", "13800000000");
            }
        };

        static cvs::CheckInRequest makeRequest(int residentId,
                                               const std::string& name,
                                               const std::string& phone,
                                               const std::string& licensePlate)
        {
            cvs::CheckInRequest request;
            request.visitorName = name;
            request.phone = phone;
            request.company = "测试单位";
            request.licensePlate = licensePlate;
            request.residentId = residentId;
            request.purpose = "单元测试";
            return request;
        }
    };

    TEST_CLASS(VisitorRequestServiceTests)
    {
    public:
        TEST_METHOD(SubmitApproveAndRejectFlow)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            users.createUser("admin", "admin123", "admin", 0);
            const int guardId = users.createUser("guard", "guard123", "guard", 0);
            cvs::ResidentService residents(db);
            const int residentId = residents.addResident(
                "测试居民", "9号楼", "1单元", "901", "13800000000");
            cvs::VisitService visits(db);
            cvs::VisitorRequestService requests(db);

            const int requestId = requests.createPending(
                "手机访客", "13900000031", "测试单位", "湘A12345",
                "手机端提交", residentId, visits);
            Assert::IsTrue(requests.list("PENDING").size() ==
                               static_cast<std::size_t>(1),
                           L"提交后应有一条待审核申请");

            const cvs::Optional<cvs::Visitor> profile =
                visits.findVisitorProfile("手机访客", "13900000031");
            Assert::IsTrue(static_cast<bool>(profile), L"提交申请时应保存访客信息");
            Assert::IsTrue(profile->licensePlate == "湘A12345", L"申请车牌应写入访客信息");

            bool duplicateRejected = false;
            try
            {
                requests.createPending(
                    "手机访客", "13900000031", "新单位", "",
                    "重复提交", residentId, visits);
            }
            catch (const std::runtime_error&)
            {
                duplicateRejected = true;
            }
            Assert::IsTrue(duplicateRejected, L"同一姓名+手机号不能重复待审核");

            const int recordId = requests.approve(requestId, guardId, visits);
            Assert::IsTrue(recordId > 0, L"审核通过应生成正式签入记录");
            const cvs::Optional<cvs::VisitorRequest> approved =
                requests.findById(requestId);
            Assert::IsTrue(approved->status == "APPROVED", L"申请状态应变为已通过");
            Assert::IsTrue(approved->visitRecordId == recordId, L"申请应关联正式记录");
            Assert::IsTrue(approved->reviewedBy == guardId, L"应记录审核人");
            Assert::IsTrue(approved->licensePlate == "湘A12345", L"申请应保留车牌");
            Assert::IsTrue(visits.activeVisits(guardId).size() ==
                               static_cast<std::size_t>(1),
                           L"门岗审核通过的记录应归该门岗");

            const int rejectedId = requests.createPending(
                "拒绝访客", "13900000032", "测试单位", "",
                "信息不完整", residentId, visits);
            requests.reject(rejectedId, "信息不完整", guardId);
            const cvs::Optional<cvs::VisitorRequest> rejected =
                requests.findById(rejectedId);
            Assert::IsTrue(rejected->status == "REJECTED", L"申请状态应变为已拒绝");
            Assert::IsTrue(rejected->rejectReason == "信息不完整", L"应保存拒绝原因");
        }

        TEST_METHOD(ManualInfoChangesUpdateVisitorProfile)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            users.createUser("admin", "admin123", "admin", 0);
            cvs::ResidentService residents(db);
            const int residentId = residents.addResident(
                "测试居民", "9号楼", "1单元", "901", "13800000000");
            cvs::VisitService visits(db);
            cvs::VisitorRequestService requests(db);

            const int firstId = requests.createPending(
                "改信息访客", "13900000033", "旧单位", "湘A11111",
                "第一次", residentId, visits);
            requests.reject(firstId, "重新提交", 1);
            const int requestId = requests.createPending(
                "改信息访客", "13900000033", "新单位", "湘B22222",
                "第二次", residentId, visits);
            const cvs::Optional<cvs::Visitor> profile =
                visits.findVisitorProfile("改信息访客", "13900000033");
            Assert::IsTrue(static_cast<bool>(profile), L"访客信息档案应存在");
            Assert::IsTrue(profile->company == "新单位", L"手动修改的单位应更新档案");
            Assert::IsTrue(profile->licensePlate == "湘B22222", L"手动修改的车牌应更新档案");
            requests.reject(requestId, "测试结束", 1);
        }
    };

    TEST_CLASS(AbnormalEventServiceTests)
    {
    public:
        TEST_METHOD(AddListAndUpdateHandlingResult)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            const int userId = users.createUser("admin", "admin123", "admin", 0);
            cvs::AbnormalEventService events(db);

            const int eventId = events.add(
                "2026-12-30 10:00:00", "东门", "访客纠纷",
                "访客与访客发生口角", "", userId);
            Assert::IsTrue(eventId > 0, L"异常事件应创建成功");
            Assert::IsTrue(events.list().size() == static_cast<std::size_t>(1),
                           L"异常事件列表应包含新记录");

            events.update(eventId, "2026-12-30 10:00:00", "东门",
                          "访客纠纷", "访客与访客发生口角", "已现场协调");
            const std::vector<cvs::AbnormalEvent> list = events.list();
            Assert::IsTrue(list[0].handlingResult == "已现场协调",
                           L"处理结果应更新");
            Assert::IsTrue(list[0].handlerUsername == "admin",
                           L"异常事件应显示登记人");
        }

        TEST_METHOD(RejectsEmptyEventTypeOrDescription)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            const int userId = users.createUser("admin", "admin123", "admin", 0);
            cvs::AbnormalEventService events(db);

            bool rejected = false;
            try
            {
                events.add("2026-12-30 10:00:00", "", "", "描述", "", userId);
            }
            catch (const std::invalid_argument&)
            {
                rejected = true;
            }
            Assert::IsTrue(rejected, L"空类型应被拒绝");
            Assert::IsTrue(events.list().empty(), L"失败登记不应产生记录");
        }
    };

    TEST_CLASS(ExportWorkbookTests)
    {
    public:
        TEST_METHOD(WorkbookContainsVisitorAndAbnormalEventSheets)
        {
            cvs::Database db(":memory:");
            db.exec(cvs::schemaSql());
            cvs::UserService users(db);
            const int userId = users.createUser("admin", "admin123", "admin", 0);
            cvs::ResidentService residents(db);
            const int residentId = residents.addResident(
                "导出居民", "9号楼", "1单元", "901", "13800000000");
            cvs::VisitService visits(db);
            cvs::CheckInRequest request;
            request.visitorName = "导出访客";
            request.phone = "13900000099";
            request.company = "导出单位";
            request.licensePlate = "湘A99999";
            request.residentId = residentId;
            request.purpose = "导出测试";
            visits.checkIn(request, userId);

            cvs::AbnormalEventService events(db);
            events.add("2026-12-30 10:00:00", "东门", "导出测试异常",
                       "导出测试异常描述", "已处理", userId);
            cvs::ExportService exports(visits, events);

            const std::string path = "visits_export_workbook_test.xlsx";
            std::remove(path.c_str());
            exports.exportWorkbook(path);

            std::ifstream input(path.c_str(), std::ios::binary);
            const std::string content((std::istreambuf_iterator<char>(input)),
                                      std::istreambuf_iterator<char>());
            input.close();

            Assert::IsTrue(content.size() > 4, L"工作簿文件不应为空");
            Assert::IsTrue(content[0] == 'P' && content[1] == 'K',
                           L"工作簿应为 ZIP/XLSX 格式");
            Assert::IsTrue(content.find("xl/workbook.xml") != std::string::npos,
                           L"工作簿应包含 workbook.xml");
            Assert::IsTrue(content.find("访客表") != std::string::npos,
                           L"工作簿应包含访客表");
            Assert::IsTrue(content.find("异常事件表") != std::string::npos,
                           L"工作簿应包含异常事件表");
            Assert::IsTrue(content.find("导出访客") != std::string::npos,
                           L"访客表应包含访客记录");
            Assert::IsTrue(content.find("导出测试异常") != std::string::npos,
                           L"异常事件表应包含异常事件记录");

            std::remove(path.c_str());
        }
    };
}
