/// 名称、架构、逻辑处理器数量；处理器组明细为进阶
#pragma once

#include <cstdint>
#include <string>

#include "result.h"

namespace info {

enum class Arch { X64_86, Amd64, Ia64, Arm, Arm64 };
struct Cpu {
    std::string name;  ///< 处理器名称
    Arch arch;         ///< 处理器架构
    uint32_t count{};  ///< 全机活跃逻辑处理器数量(按全机口径, 跨处理器组)

   public:
    Result<Cpu> load();
};

};  // namespace info
