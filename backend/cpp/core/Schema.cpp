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

CREATE TABLE IF NOT EXISTS visitors (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL,
    phone TEXT NOT NULL DEFAULT '',
    company TEXT NOT NULL DEFAULT '',
    license_plate TEXT NOT NULL DEFAULT '',
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL DEFAULT ''
);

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

CREATE INDEX IF NOT EXISTS idx_visitors_phone ON visitors(phone);
CREATE UNIQUE INDEX IF NOT EXISTS idx_visitors_name_phone
ON visitors(name, phone);
CREATE UNIQUE INDEX IF NOT EXISTS idx_residents_active_room
ON residents(building, unit, room) WHERE deleted_at = '';
CREATE INDEX IF NOT EXISTS idx_visit_status ON visit_records(status);
CREATE INDEX IF NOT EXISTS idx_visit_visitor ON visit_records(visitor_id);
CREATE INDEX IF NOT EXISTS idx_visit_checkin ON visit_records(check_in_time);
CREATE UNIQUE INDEX IF NOT EXISTS idx_visit_one_active
ON visit_records(visitor_id) WHERE status = 'IN';
)SQL";
    return kSchema;
}

} // namespace cvs
