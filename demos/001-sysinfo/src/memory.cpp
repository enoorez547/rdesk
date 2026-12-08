#include "memory.h"

#include <windows.h>

#include "result.h"

Result<info::Memory> info::Memory::load() {
    // GlobalMemoryStatusEx 一次拿全: 物理/页面文件/虚拟地址空间与使用率
    MEMORYSTATUSEX status{sizeof(status)};
    if (!GlobalMemoryStatusEx(&status)) {
        return fail(GetLastError(), "GlobalMemoryStatusEx");
    }

    Memory memory{};
    memory.total_physical = status.ullTotalPhys;
    memory.free_physical = status.ullAvailPhys;
    memory.used_percent = status.dwMemoryLoad;
    memory.commit_limit = status.ullTotalPageFile;
    memory.virtual_space = status.ullTotalVirtual;
    return ok(memory);
}
