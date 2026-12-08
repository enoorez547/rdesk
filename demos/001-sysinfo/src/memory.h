#pragma once

/// 物理总量、可用量、使用率、提交限额和用户态虚拟地址空间
#include <cstdint>

#include "result.h"

namespace info {

struct Memory {
    uint64_t total_physical;  ///< 物理内存总量(字节)
    uint64_t free_physical;   ///< 可用物理内存(字节)
    uint32_t used_percent;    ///< 内存使用率(0-100)
    uint64_t commit_limit;   ///< 提交限额(字节), 当前进程可提交的上限, 通常等于或略低于系统提交限额
    uint64_t virtual_space;  ///< 当前进程用户态虚拟地址空间总量(字节)

   public:
    Result<Memory> load();
};

};  // namespace info
