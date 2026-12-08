#include "system.h"

#include <Windows.h>
#include <basetsd.h>
#include <errhandlingapi.h>
#include <winerror.h>

#include <string_view>

#include "result.h"
#include "utf8.h"

static Result<uint32_t> get_build_number() {
    using RtlGetVersionFn = LONG(WINAPI*)(OSVERSIONINFOW*);

    HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    if (!ntdll) {
        return fail(GetLastError(), "load ntdll.dll");
    }

    auto rtl_get_version =
        reinterpret_cast<RtlGetVersionFn>(GetProcAddress(ntdll, "RtlGetVersion"));
    if (!rtl_get_version) {
        return fail(GetLastError(), "resolve RtlGetVersion");
    }

    OSVERSIONINFOW vi{};
    vi.dwOSVersionInfoSize = sizeof(vi);  // 必须先填，否则返回 STATUS_INVALID_PARAMETER
    LONG status = rtl_get_version(&vi);
    if (status != 0) {
        return fail(static_cast<uint32_t>(status), "RtlGetVersion failed");
    }

    return ok(static_cast<uint32_t>(vi.dwBuildNumber));
}

Result<info::System> info::System::load() {
    System s;

    wchar_t name[MAX_COMPUTERNAME_LENGTH + 1]{};
    DWORD name_size = _countof(name);
    if (!GetComputerNameW(name, &name_size)) {
        return fail(GetLastError(), "failed to get computer name");
    }
    s.computer_name = from_utf16(std::wstring_view(name, name_size));

    ML_TRY_ASSIGN(uint32_t build_number, get_build_number());
    s.build_number = build_number;
    return ok(s);
}
