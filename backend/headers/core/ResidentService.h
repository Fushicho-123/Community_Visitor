#pragma once

#include <string>
#include <vector>

#include "core/Database.h"
#include "core/Models.h"
#include "util/Optional.h"

namespace cvs {

// 居民档案模块：来访记录必须关联到小区居民，避免只保存“被访人姓名”
// 导致后续无法按楼栋/房间统计，也无法校验被访关系。
class ResidentService {
public:
    explicit ResidentService(Database& database) : database_(database) {}

    int addResident(const std::string& name, const std::string& building,
                    const std::string& unit, const std::string& room,
                    const std::string& phone);
    void updateResident(int residentId, const std::string& name,
                        const std::string& building, const std::string& unit,
                        const std::string& room, const std::string& phone);
    void deleteResident(int residentId);
    std::vector<Resident> listAll();
    Optional<Resident> findById(int residentId);

private:
    Database& database_;
};

} // namespace cvs
