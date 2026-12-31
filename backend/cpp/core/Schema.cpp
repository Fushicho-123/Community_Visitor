#include "core/Schema.h"

namespace cvs {

const char* schemaSql() {
    static const char* const kSchema = R"SQL(
CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    username TEXT NOT NULL COLLATE NOCASE UNIQUE,
    password_hash TEXT NOT NULL,
    salt TEXT NOT NULL,
    role TEXT NOT NULL CHECK(role IN ('admin', 'guard')),
    created_at TEXT NOT NULL,
    deleted_at TEXT NOT NULL DEFAULT ''
);

CREATE TABLE IF NOT EXISTS residents (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    building TEXT NOT NULL,
    unit TEXT NOT NULL,
    room TEXT NOT NULL,
    phone TEXT NOT NULL DEFAULT '',
    created_at TEXT NOT NULL,
    deleted_at TEXT NOT NULL DEFAULT ''
);

-- 访客信息表：只保存访客档案；姓名 + 手机号作为同一访客的判断条件。
-- 不保存证件号码，避免个人信息在签入、导出或页面中泄露。
CREATE TABLE IF NOT EXISTS visitors (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    phone TEXT NOT NULL DEFAULT '',
    company TEXT NOT NULL DEFAULT '',
    license_plate TEXT NOT NULL DEFAULT '',
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL DEFAULT ''
);

-- 访客访入信息表：一次来访记录；被访居民、事由、车牌、时间、状态和经办人。
CREATE TABLE IF NOT EXISTS visit_records (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    visitor_id INTEGER NOT NULL,
    resident_id INTEGER NOT NULL,
    purpose TEXT NOT NULL,
    license_plate TEXT NOT NULL DEFAULT '',
    check_in_time TEXT NOT NULL,
    check_out_time TEXT NOT NULL DEFAULT '',
    status TEXT NOT NULL CHECK(status IN ('IN', 'OUT')),
    checkin_user_id INTEGER,
    checkout_user_id INTEGER,
    FOREIGN KEY(visitor_id) REFERENCES visitors(id),
    FOREIGN KEY(resident_id) REFERENCES residents(id),
    FOREIGN KEY(checkin_user_id) REFERENCES users(id),
    FOREIGN KEY(checkout_user_id) REFERENCES users(id)
);

CREATE TABLE IF NOT EXISTS visitor_requests (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    phone TEXT NOT NULL,
    company TEXT NOT NULL DEFAULT '',
    license_plate TEXT NOT NULL DEFAULT '',
    purpose TEXT NOT NULL,
    resident_id INTEGER NOT NULL,
    status TEXT NOT NULL DEFAULT 'PENDING'
        CHECK(status IN ('PENDING', 'APPROVED', 'REJECTED')),
    reject_reason TEXT NOT NULL DEFAULT '',
    visit_record_id INTEGER,
    reviewed_by INTEGER,
    reviewed_at TEXT NOT NULL DEFAULT '',
    submitted_at TEXT NOT NULL,
    FOREIGN KEY(resident_id) REFERENCES residents(id),
    FOREIGN KEY(visit_record_id) REFERENCES visit_records(id),
    FOREIGN KEY(reviewed_by) REFERENCES users(id)
);

-- 异常事件处理登记：管理员和门岗都可以登记，替代原黑名单功能。
CREATE TABLE IF NOT EXISTS abnormal_events (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    event_time TEXT NOT NULL,
    location TEXT NOT NULL DEFAULT '',
    event_type TEXT NOT NULL,
    description TEXT NOT NULL,
    handling_result TEXT NOT NULL DEFAULT '',
    handler_user_id INTEGER,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL DEFAULT '',
    FOREIGN KEY(handler_user_id) REFERENCES users(id)
);

CREATE INDEX IF NOT EXISTS idx_visitors_phone ON visitors(phone);
CREATE UNIQUE INDEX IF NOT EXISTS idx_visitors_name_phone
ON visitors(name, phone);
CREATE UNIQUE INDEX IF NOT EXISTS idx_residents_active_room
ON residents(building, unit, room) WHERE deleted_at = '';
CREATE INDEX IF NOT EXISTS idx_visit_status ON visit_records(status);
CREATE INDEX IF NOT EXISTS idx_visit_visitor ON visit_records(visitor_id);
CREATE INDEX IF NOT EXISTS idx_visit_checkin ON visit_records(check_in_time);
CREATE INDEX IF NOT EXISTS idx_visitor_requests_status
ON visitor_requests(status, submitted_at);
CREATE INDEX IF NOT EXISTS idx_abnormal_events_time
ON abnormal_events(event_time);

-- 同一“姓名 + 手机号”同时只能有一条待审核申请。
CREATE UNIQUE INDEX IF NOT EXISTS idx_visitor_requests_pending_name_phone
ON visitor_requests(name, phone) WHERE status = 'PENDING';

-- 一个访客同时只能有一条“在访”记录；业务服务查重，数据库索引兜底。
CREATE UNIQUE INDEX IF NOT EXISTS idx_visit_one_active
ON visit_records(visitor_id) WHERE status = 'IN';
)SQL";
    return kSchema;
}

} // namespace cvs
