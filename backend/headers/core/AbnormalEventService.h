#pragma once

#include <string>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"

namespace cvs {

// 异常事件处理登记：管理员和门岗都可以新增、查看和填写处理结果。
class AbnormalEventService {
public:
    explicit AbnormalEventService(Database& database) : database_(database) {}

    int add(const std::string& eventTime, const std::string& location,
            const std::string& eventType, const std::string& description,
            const std::string& handlingResult, int operatorId);
    void update(int eventId, const std::string& eventTime,
                const std::string& location, const std::string& eventType,
                const std::string& description,
                const std::string& handlingResult);
    // limit <= 0 表示导出等场景获取全部记录；默认只取最近 200 条。
    std::vector<AbnormalEvent> list(int limit = 200);

private:
    Database& database_;
};

} // namespace cvs
