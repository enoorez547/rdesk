#include "utf8.h"

#include <windows.h>

std::wstring to_utf16(const std::string_view utf8) {
    // 空输入是合法输入(空串转空串), 不必进 API: 那里的 0 长度既是失败也是空串
    if (utf8.empty()) {
        return {};
    }

    const int len =
        MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (len <= 0) {
        return {};
    }

    std::wstring result(static_cast<size_t>(len), L'\0');
    if (MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), result.data(),
                            len) <= 0) {
        return {};
    }
    return result;
}

std::string from_utf16(const std::wstring_view utf16) {
    if (utf16.empty()) {
        return {};
    }

    const int len = WideCharToMultiByte(CP_UTF8, 0, utf16.data(), static_cast<int>(utf16.size()),
                                        nullptr, 0, nullptr, nullptr);
    if (len <= 0) {
        return {};
    }

    std::string result(static_cast<size_t>(len), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, utf16.data(), static_cast<int>(utf16.size()), result.data(),
                            len, nullptr, nullptr) <= 0) {
        return {};
    }
    return result;
}

std::optional<std::string> to_acp(const std::wstring_view utf16) {
    if (utf16.empty()) {
        return std::string{};
    }

    // 不使用最佳匹配字符: 出现无法表示的字符时置 used_default, 调用方据此回退
    BOOL used_default = FALSE;
    const int len =
        WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, utf16.data(),
                            static_cast<int>(utf16.size()), nullptr, 0, nullptr, &used_default);
    if (len <= 0 || used_default != FALSE) {
        return std::nullopt;
    }

    std::string result(static_cast<size_t>(len), '\0');
    if (WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, utf16.data(),
                            static_cast<int>(utf16.size()), result.data(), len, nullptr,
                            &used_default) <= 0 ||
        used_default != FALSE) {
        return std::nullopt;
    }
    return result;
}

std::wstring from_acp(const std::string_view ansi) {
    if (ansi.empty()) {
        return {};
    }

    const int len =
        MultiByteToWideChar(CP_ACP, 0, ansi.data(), static_cast<int>(ansi.size()), nullptr, 0);
    if (len <= 0) {
        return {};
    }

    std::wstring result(static_cast<size_t>(len), L'\0');
    if (MultiByteToWideChar(CP_ACP, 0, ansi.data(), static_cast<int>(ansi.size()), result.data(),
                            len) <= 0) {
        return {};
    }
    return result;
}
