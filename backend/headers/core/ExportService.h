#pragma once

#include <string>

#include "core/AbnormalEventService.h"
#include "core/VisitService.h"

namespace cvs {

// 导出模块：
//   - exportAll：旧的带 UTF-8 BOM CSV（仅访客表，供兼容和控制台使用）
//   - exportWorkbook：一键导出的 Excel 工作簿，包含“访客表”和“异常事件表”两个工作表
class ExportService {
public:
    ExportService(VisitService& visits, AbnormalEventService& abnormalEvents)
        : visits_(visits), abnormalEvents_(abnormalEvents) {}

    std::string exportAll(const std::string& target);
    std::string exportWorkbook(const std::string& target);

private:
    VisitService& visits_;
    AbnormalEventService& abnormalEvents_;
};

} // namespace cvs
