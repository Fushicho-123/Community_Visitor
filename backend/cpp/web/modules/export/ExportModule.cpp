#include "web/modules/export/ExportModule.h"

#include <fstream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <string>

#include "web/ApiSupport.h"
#include "web/WebContext.h"

namespace cvs {
namespace web {

namespace {

std::string replaceExtension(const std::string& path, const std::string& extension) {
    const std::size_t slash = path.find_last_of("/\\");
    const std::size_t dot = path.find_last_of('.');
    if (dot != std::string::npos &&
        (slash == std::string::npos || dot > slash)) {
        return path.substr(0, dot) + extension;
    }
    return path + extension;
}

std::string readFile(const std::string& path, const std::string& errorMessage) {
    std::ifstream input(path.c_str(), std::ios::binary);
    if (!input) {
        throw std::runtime_error(errorMessage);
    }
    return std::string(std::istreambuf_iterator<char>(input),
                       std::istreambuf_iterator<char>());
}

} // namespace

void registerExportRoutes(httplib::Server& server, WebContext& context) {
    // 兼容旧接口：仅导出访客表 CSV。
    server.Get("/api/export/visits.csv",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            std::string csv;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                const std::string path =
                    context.exports.exportAll(context.exportFilePath);
                csv = readFile(path, "无法读取导出的 CSV 文件");
            }
            response.set_header("Content-Disposition",
                                "attachment; filename=\"visits_export.csv\"");
            response.set_content(csv, "text/csv; charset=utf-8");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });

    // 导出页面的一键导出：一个工作簿，两张工作表（访客表、异常事件表）。
    server.Get("/api/export/visits.xlsx",
               [&context](const httplib::Request& request,
                          httplib::Response& response) {
        User user;
        if (!authenticate(request, response, context, user, true)) {
            return;
        }
        try {
            std::string workbook;
            {
                std::lock_guard<std::mutex> lock(context.databaseMutex);
                const std::string target =
                    replaceExtension(context.exportFilePath, ".xlsx");
                const std::string path = context.exports.exportWorkbook(target);
                workbook = readFile(path, "无法读取导出的 Excel 文件");
            }
            response.set_header("Content-Disposition",
                                "attachment; filename=\"visits_export.xlsx\"");
            response.set_content(
                workbook,
                "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet");
        } catch (const std::exception& ex) {
            sendException(response, ex);
        }
    });
}

} // namespace web
} // namespace cvs
