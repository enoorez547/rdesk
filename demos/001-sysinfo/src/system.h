#pragma once

/// Windows 名称或版本、Build、系统架构、主机名
#include <string>

#include "result.h"

namespace info {

struct System {
    uint32_t build_number;      ///< 系统版本号
    std::string computer_name;  ///< 电脑名

   public:
    Result<System> load();
};

};  // namespace info
