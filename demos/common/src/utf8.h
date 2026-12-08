#pragma once
#include <optional>
#include <string>
#include <string_view>

/// @brief UTF-8 ↔ UTF-16 转换
/// @note 项目里唯一允许直接调用 MultiByteToWideChar/WideCharToMultiByte 的地方:
///       需要窄宽转换时一律走这里, 别在业务代码里再抄一份两段式调用。
/// @note 转换按系统默认(不启用严格校验): 非法序列会被替换字符顶替而不报错。
///       需要严格拒绝时只改本文件一处即可。

/// @brief UTF-8 转 UTF-16
/// @param utf8 输入; 空串是合法输入(得到空串), 不视为错误
/// @return 转换结果;
std::wstring to_utf16(const std::string_view utf8);

/// @brief UTF-16 转 UTF-8
/// @param utf16 输入; 空串是合法输入(得到空串), 不视为错误
/// @return 转换结果;
std::string from_utf16(const std::wstring_view utf16);

/// @brief UTF-16 转系统 ANSI(CP_ACP), 用于 A 版 API 的名称域
/// @param utf16 输入; 空串是合法输入
/// @return 转换结果; 存在当前代码页无法表示(且无最佳匹配)的字符时返回 nullopt
std::optional<std::string> to_acp(const std::wstring_view utf16);

/// @brief 系统 ANSI(CP_ACP) 转 UTF-16
/// @param ansi 输入; 空串是合法输入
/// @return 转换结果;
std::wstring from_acp(const std::string_view ansi);
