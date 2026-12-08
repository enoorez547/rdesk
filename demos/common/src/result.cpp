#include "result.h"

#include <windows.h>

#include <format>
#include <string>

namespace detail {

std::string win32_msg(uint32_t error_code) {
    char* buffer = nullptr;
    const DWORD chars = FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, error_code, 0, reinterpret_cast<LPSTR>(&buffer), 0, nullptr);
    if (chars == 0 || buffer == nullptr) {
        return std::format("Win32 error {}", error_code);
    }

    std::string message(buffer, chars);
    LocalFree(buffer);
    while (!message.empty() && (message.back() == L'\r' || message.back() == L'\n')) {
        message.pop_back();
    }

    // 系统消息本身就是文本: 转换失败时不把错误再包成错误, 退回空串
    return message;
}

}  // namespace detail
