#pragma once

/// 快照总数、PID、可执行文件名、按名称过滤
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "result.h"

namespace info {

struct Process {
    uint32_t pid;      ///< 进程 ID
    std::string name;  ///< 可执行文件名(不含路径)
};

struct ProcessList {
    uint32_t total;              ///< 快照中的进程总数, 不受过滤条件影响
    std::vector<Process> items;  ///< 进程列表; 传入过滤条件时只保留匹配项

    /// @brief 枚举当前所有进程
    /// @param name_filter 非空时按可执行文件名过滤(不区分大小写)
    Result<ProcessList> load(std::string_view name_filter = {});
};

}  // namespace info
