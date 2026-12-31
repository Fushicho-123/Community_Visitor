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
)SQL";
    return kSchema;
}

} // namespace cvs
