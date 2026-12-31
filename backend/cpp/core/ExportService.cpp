#include "core/ExportService.h"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "util/PathUtil.h"

namespace cvs {

namespace {

std::string csvField(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos) {
        return value;
    }
    std::string escaped = "\"";
    for (char c : value) {
        if (c == '"') {
            escaped += "\"\"";
        } else {
            escaped += c;
        }
    }
    escaped += "\"";
    return escaped;
}

std::string xmlEscape(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (std::size_t i = 0; i < value.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(value[i]);
        switch (c) {
        case '&':
            escaped += "&amp;";
            break;
        case '<':
            escaped += "&lt;";
            break;
        case '>':
            escaped += "&gt;";
            break;
        case '"':
            escaped += "&quot;";
            break;
        case '\'':
            escaped += "&apos;";
            break;
        default:
            // XML 不能包含除制表、换行、回车外的控制字符。
            if (c >= 0x20 || c == '\t' || c == '\n' || c == '\r') {
                escaped += static_cast<char>(c);
            }
            break;
        }
    }
    return escaped;
}

std::string columnName(std::size_t zeroBasedIndex) {
    std::size_t n = zeroBasedIndex + 1;
    std::string name;
    while (n > 0) {
        --n;
        name.insert(name.begin(), static_cast<char>('A' + (n % 26)));
        n /= 26;
    }
    return name;
}

std::string makeSheetXml(const std::vector<std::vector<std::string> >& rows) {
    std::string xml =
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
        "<sheetData>";
    for (std::size_t r = 0; r < rows.size(); ++r) {
        xml += "<row r=\"" + std::to_string(r + 1) + "\">";
        for (std::size_t c = 0; c < rows[r].size(); ++c) {
            xml += "<c r=\"" + columnName(c) + std::to_string(r + 1) +
                   "\" t=\"inlineStr\"><is><t xml:space=\"preserve\">" +
                   xmlEscape(rows[r][c]) + "</t></is></c>";
        }
        xml += "</row>";
    }
    xml += "</sheetData></worksheet>";
    return xml;
}

std::string makeWorkbookXml() {
    return
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<workbook xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\" "
        "xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">"
        "<sheets>"
        "<sheet name=\"访客表\" sheetId=\"1\" r:id=\"rId1\"/>"
        "<sheet name=\"异常事件表\" sheetId=\"2\" r:id=\"rId2\"/>"
        "</sheets></workbook>";
}

void writeU16(std::ofstream& output, std::uint16_t value) {
    char bytes[2];
    bytes[0] = static_cast<char>(value & 0xFF);
    bytes[1] = static_cast<char>((value >> 8) & 0xFF);
    output.write(bytes, 2);
}

void writeU32(std::ofstream& output, std::uint32_t value) {
    char bytes[4];
    bytes[0] = static_cast<char>(value & 0xFF);
    bytes[1] = static_cast<char>((value >> 8) & 0xFF);
    bytes[2] = static_cast<char>((value >> 16) & 0xFF);
    bytes[3] = static_cast<char>((value >> 24) & 0xFF);
    output.write(bytes, 4);
}

std::uint32_t crc32(const std::string& data) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < data.size(); ++i) {
        crc ^= static_cast<unsigned char>(data[i]);
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
        }
    }
    return ~crc;
}

// 轻量 ZIP（只使用 store 方法）写入器，避免引入额外的压缩库。
// 最终文件内容都是 XML，体积足够小，Excel 可直接打开。
class ZipWriter {
public:
    void add(const std::string& name, const std::string& content) {
        Entry entry;
        entry.name = name;
        entry.content = content;
        entry.crc = crc32(content);
        entries_.push_back(entry);
    }

    void write(const std::string& target) {
        std::ofstream output(target.c_str(), std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("无法创建导出文件: " + target);
        }

        const std::uint16_t dosTime = 0;
        const std::uint16_t dosDate = 0x21; // 1980-01-01；固定值便于重现。
        std::vector<std::uint32_t> offsets;
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            offsets.push_back(static_cast<std::uint32_t>(output.tellp()));
            writeLocalHeader(output, entries_[i], dosTime, dosDate);
        }
        const std::uint32_t centralOffset =
            static_cast<std::uint32_t>(output.tellp());
        for (std::size_t i = 0; i < entries_.size(); ++i) {
            writeCentralHeader(output, entries_[i], offsets[i], dosTime, dosDate);
        }
        const std::uint32_t centralSize =
            static_cast<std::uint32_t>(output.tellp()) - centralOffset;
        writeEndOfCentral(output, static_cast<std::uint16_t>(entries_.size()),
                          centralSize, centralOffset);
        if (!output) {
            throw std::runtime_error("写入导出文件失败: " + target);
        }
    }

private:
    struct Entry {
        std::string name;
        std::string content;
        std::uint32_t crc;
    };

    std::vector<Entry> entries_;

    static void writeLocalHeader(std::ofstream& output, const Entry& entry,
                                 std::uint16_t dosTime, std::uint16_t dosDate) {
        writeU32(output, 0x04034b50u);
        writeU16(output, 20); // version needed to extract
        writeU16(output, 0);  // general purpose flags
        writeU16(output, 0);  // compression method: store
        writeU16(output, dosTime);
        writeU16(output, dosDate);
        writeU32(output, entry.crc);
        writeU32(output, static_cast<std::uint32_t>(entry.content.size()));
        writeU32(output, static_cast<std::uint32_t>(entry.content.size()));
        writeU16(output, static_cast<std::uint16_t>(entry.name.size()));
        writeU16(output, 0);  // extra field length
        output.write(entry.name.data(), entry.name.size());
        output.write(entry.content.data(), entry.content.size());
    }

    static void writeCentralHeader(std::ofstream& output, const Entry& entry,
                                   std::uint32_t localOffset,
                                   std::uint16_t dosTime, std::uint16_t dosDate) {
        writeU32(output, 0x02014b50u);
        writeU16(output, 20); // version made by
        writeU16(output, 20); // version needed
        writeU16(output, 0);  // flags
        writeU16(output, 0);  // method
        writeU16(output, dosTime);
        writeU16(output, dosDate);
        writeU32(output, entry.crc);
        writeU32(output, static_cast<std::uint32_t>(entry.content.size()));
        writeU32(output, static_cast<std::uint32_t>(entry.content.size()));
        writeU16(output, static_cast<std::uint16_t>(entry.name.size()));
        writeU16(output, 0);  // extra
        writeU16(output, 0);  // comment
        writeU16(output, 0);  // disk number start
        writeU16(output, 0);  // internal attributes
        writeU32(output, 0);  // external attributes
        writeU32(output, localOffset);
        output.write(entry.name.data(), entry.name.size());
    }

    static void writeEndOfCentral(std::ofstream& output, std::uint16_t count,
                                  std::uint32_t centralSize,
                                  std::uint32_t centralOffset) {
        writeU32(output, 0x06054b50u);
        writeU16(output, 0);
        writeU16(output, 0);
        writeU16(output, count);
        writeU16(output, count);
        writeU32(output, centralSize);
        writeU32(output, centralOffset);
        writeU16(output, 0);
    }
};

} // namespace

std::string ExportService::exportAll(const std::string& target) {
    PathUtil::ensureParentDirectory(target);
    std::ofstream output(target.c_str(), std::ios::binary | std::ios::trunc);
    if (!output) {
        throw std::runtime_error("无法创建导出文件: " + target);
    }

    // UTF-8 BOM：Windows Excel 直接双击打开 UTF-8 CSV 时中文不乱码。
    output.write("\xEF\xBB\xBF", 3);
    output << "记录编号,访客姓名,手机号,单位,车牌号,被访居民,楼栋,单元,房间,"
              "来访事由,进入时间,离开时间,状态,登记人,签离人\r\n";

    const auto records = visits_.allRecords();
    for (const auto& record : records) {
        output << record.recordId << ','
               << csvField(record.visitorName) << ','
               << csvField(record.phone) << ','
               << csvField(record.company) << ','
               << csvField(record.licensePlate) << ','
               << csvField(record.residentName) << ','
               << csvField(record.building) << ','
               << csvField(record.unit) << ','
               << csvField(record.room) << ','
               << csvField(record.purpose) << ','
               << csvField(record.checkInTime) << ','
               << csvField(record.checkOutTime) << ','
               << csvField(statusLabel(record.status)) << ','
               << csvField(record.checkInUser) << ','
               << csvField(record.checkOutUser) << "\r\n";
    }
    return target;
}

std::string ExportService::exportWorkbook(const std::string& target) {
    PathUtil::ensureParentDirectory(target);

    std::vector<std::vector<std::string> > visitRows;
    std::vector<std::string> visitHeader;
    visitHeader.push_back("记录编号");
    visitHeader.push_back("访客姓名");
    visitHeader.push_back("手机号");
    visitHeader.push_back("单位");
    visitHeader.push_back("车牌号");
    visitHeader.push_back("被访居民");
    visitHeader.push_back("楼栋");
    visitHeader.push_back("单元");
    visitHeader.push_back("房间");
    visitHeader.push_back("来访事由");
    visitHeader.push_back("进入时间");
    visitHeader.push_back("离开时间");
    visitHeader.push_back("状态");
    visitHeader.push_back("登记人");
    visitHeader.push_back("签离人");
    visitRows.push_back(visitHeader);

    const auto records = visits_.allRecords();
    for (std::size_t i = 0; i < records.size(); ++i) {
        const VisitRecordView& record = records[i];
        std::vector<std::string> row;
        row.push_back(std::to_string(record.recordId));
        row.push_back(record.visitorName);
        row.push_back(record.phone);
        row.push_back(record.company);
        row.push_back(record.licensePlate);
        row.push_back(record.residentName);
        row.push_back(record.building);
        row.push_back(record.unit);
        row.push_back(record.room);
        row.push_back(record.purpose);
        row.push_back(record.checkInTime);
        row.push_back(record.checkOutTime);
        row.push_back(statusLabel(record.status));
        row.push_back(record.checkInUser);
        row.push_back(record.checkOutUser);
        visitRows.push_back(row);
    }

    std::vector<std::vector<std::string> > abnormalRows;
    std::vector<std::string> abnormalHeader;
    abnormalHeader.push_back("编号");
    abnormalHeader.push_back("事件时间");
    abnormalHeader.push_back("地点");
    abnormalHeader.push_back("事件类型");
    abnormalHeader.push_back("事件描述");
    abnormalHeader.push_back("处理结果");
    abnormalHeader.push_back("登记人");
    abnormalHeader.push_back("创建时间");
    abnormalHeader.push_back("更新时间");
    abnormalRows.push_back(abnormalHeader);

    const auto events = abnormalEvents_.list(-1);
    for (std::size_t i = 0; i < events.size(); ++i) {
        const AbnormalEvent& event = events[i];
        std::vector<std::string> row;
        row.push_back(std::to_string(event.id));
        row.push_back(event.eventTime);
        row.push_back(event.location);
        row.push_back(event.eventType);
        row.push_back(event.description);
        row.push_back(event.handlingResult);
        row.push_back(event.handlerUsername);
        row.push_back(event.createdAt);
        row.push_back(event.updatedAt);
        abnormalRows.push_back(row);
    }

    ZipWriter zip;
    zip.add("[Content_Types].xml",
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
            "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
            "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
            "<Override PartName=\"/xl/workbook.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
            "<Override PartName=\"/xl/worksheets/sheet1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
            "<Override PartName=\"/xl/worksheets/sheet2.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
            "<Override PartName=\"/xl/styles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
            "</Types>");
    zip.add("_rels/.rels",
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
            "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"xl/workbook.xml\"/>"
            "</Relationships>");
    zip.add("xl/workbook.xml", makeWorkbookXml());
    zip.add("xl/_rels/workbook.xml.rels",
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
            "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
            "<Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet\" Target=\"worksheets/sheet2.xml\"/>"
            "<Relationship Id=\"rId3\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
            "</Relationships>");
    zip.add("xl/worksheets/sheet1.xml", makeSheetXml(visitRows));
    zip.add("xl/worksheets/sheet2.xml", makeSheetXml(abnormalRows));
    zip.add("xl/styles.xml",
            "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
            "<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
            "<fonts count=\"1\"><font><sz val=\"11\"/><name val=\"Calibri\"/></font></fonts>"
            "<fills count=\"2\"><fill><patternFill patternType=\"none\"/></fill>"
            "<fill><patternFill patternType=\"gray125\"/></fill></fills>"
            "<borders count=\"1\"><border><left/><right/><top/><bottom/><diagonal/></border></borders>"
            "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>"
            "<cellXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/></cellXfs>"
            "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles>"
            "</styleSheet>");

    zip.write(target);
    return target;
}

} // namespace cvs
