#include "proecss.h"

#include <tlhelp32.h>
#include <windows.h>

#include <string>
#include <string_view>
#include <vector>

#include "result.h"
#include "utf8.h"

namespace {

/// 可执行文件名与过滤串比较, 不区分大小写
bool name_equals(const wchar_t* name, std::wstring_view filter) {
    return CompareStringOrdinal(name, -1, filter.data(), static_cast<int>(filter.size()), TRUE) ==
           CSTR_EQUAL;
}

}  // namespace

Result<info::ProcessList> info::ProcessList::load(std::string_view name_filter) {
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return fail(GetLastError(), "CreateToolhelp32Snapshot");
    }

    // 过滤串只转一次; 空串表示不过滤
    const std::wstring filter = to_utf16(name_filter);

    ProcessList list{};
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (!Process32FirstW(snapshot, &entry)) {
        const DWORD error = GetLastError();
        CloseHandle(snapshot);
        if (error == ERROR_NO_MORE_FILES) {
            return ok(list);  // 空快照是合法结果
        }
        return fail(error, "Process32First");
    }

    while (true) {
        ++list.total;
        if (filter.empty() || name_equals(entry.szExeFile, filter)) {
            list.items.push_back(
                {static_cast<uint32_t>(entry.th32ProcessID), from_utf16(entry.szExeFile)});
        }

        // 紧接着读错误码, 避免 from_utf16 里的转换 API 覆盖 last error
        if (!Process32NextW(snapshot, &entry)) {
            const DWORD error = GetLastError();
            CloseHandle(snapshot);
            if (error == ERROR_NO_MORE_FILES) {
                return ok(list);  // 正常枚举结束
            }
            return fail(error, "Process32Next");
        }
    }
}
