#pragma once

#include "core/Models.h"
#include "web/ApiSupport.h"

namespace cvs {
namespace web {

Json toJson(const User& user);
Json toJson(const Resident& resident);
Json toJson(const VisitRecordView& visit);

} // namespace web
} // namespace cvs
