#pragma once

#include <string>

#include "core/Models.h"
#include "web/ApiSupport.h"

namespace cvs {
namespace web {

Json toJson(const User& user);
Json toJson(const Resident& resident);
Json toJson(const VisitRecordView& visit);
Json toJson(const AbnormalEvent& event);
Json toJson(const VisitStatistics& statistics);

} // namespace web
} // namespace cvs
