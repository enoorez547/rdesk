#include "cpu.h"

#include <windows.h>

#include <cwchar>
#include <string>

#include "result.h"
#include "utf8.h"

namespace {

constexpr wchar_t kCpuKey[] = L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";

/// 从注册表读处理器名称, 免去 WMI/COM 依赖
Result<std::string> read_name() {
    DWORD bytes = 0;
    LSTATUS status = RegGetValueW(HKEY_LOCAL_MACHINE, kCpuKey, L"ProcessorNameString",
                                  RRF_RT_REG_SZ, nullptr, nullptr, &bytes);
    if (status != ERROR_SUCCESS) {
        return fail(status, "query ProcessorNameString size");
    }

    // 查询得到的字节数含结尾 NUL, 读入后按 wcslen 截掉
    std::wstring buffer(bytes / sizeof(wchar_t), L'\0');
    status = RegGetValueW(HKEY_LOCAL_MACHINE, kCpuKey, L"ProcessorNameString", RRF_RT_REG_SZ,
                          nullptr, buffer.data(), &bytes);
    if (status != ERROR_SUCCESS) {
        return fail(status, "read ProcessorNameString");
    }
    buffer.resize(std::wcslen(buffer.c_str()));

    return ok(from_utf16(buffer));
}

/// 原生架构即处理器架构; GetNativeSystemInfo 不受 WOW64 影响
Result<info::Arch> native_arch() {
    SYSTEM_INFO si{};
    GetNativeSystemInfo(&si);
    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64:
            return ok(info::Arch::Amd64);
        case PROCESSOR_ARCHITECTURE_ARM:
            return ok(info::Arch::Arm);
        case PROCESSOR_ARCHITECTURE_ARM64:
            return ok(info::Arch::Arm64);
        case PROCESSOR_ARCHITECTURE_IA64:
            return ok(info::Arch::Ia64);
        case PROCESSOR_ARCHITECTURE_INTEL:
            return ok(info::Arch::X64_86);
        default:
            return fail(ERROR_INVALID_PARAMETER, "unknown processor architecture");
    }
}

}  // namespace

Result<info::Cpu> info::Cpu::load() {
    Cpu cpu{};
    ML_TRY_ASSIGN(cpu.name, read_name());
    ML_TRY_ASSIGN(cpu.arch, native_arch());

    cpu.count = GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if (cpu.count == 0) {
        return fail(GetLastError(), "GetActiveProcessorCount");
    }

    return ok(cpu);
}
