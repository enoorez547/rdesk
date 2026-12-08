#pragma once

#include <windows.h>

#include <cstdint>
#include <format>
#include <optional>
#include <source_location>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace detail {

/// @brief Win32 错误码转 UTF-8 的人读文本
[[nodiscard]] std::string win32_msg(uint32_t error_code);

}  // namespace detail

class Error {
   public:
    uint32_t code = 0;
    std::string msg;
    std::source_location root;
    std::vector<std::source_location> trace;

    Error() = default;
    Error(uint32_t error_code, std::string message,
          const std::source_location& location = std::source_location::current())
        : code(error_code), msg(std::move(message)), root(location) {}

    void add_trace(std::source_location location = std::source_location::current()) {
        trace.emplace_back(location);
    }
};

template <typename T>
class [[nodiscard]] Result {
   public:
    explicit Result(T value) : m_data(std::in_place_type<T>, std::move(value)) {}
    Result(Error failure) : m_data(std::in_place_type<Error>, std::move(failure)) {}

    [[nodiscard]] bool has_value() const { return std::holds_alternative<T>(m_data); }
    [[nodiscard]] explicit operator bool() const { return has_value(); }

    T& value() { return std::get<T>(m_data); }
    [[nodiscard]] const T& value() const { return std::get<T>(m_data); }
    [[nodiscard]] T&& take_value() { return std::move(std::get<T>(m_data)); }

    [[nodiscard]] Error& err() { return std::get<Error>(m_data); }
    [[nodiscard]] const Error& err() const { return std::get<Error>(m_data); }
    [[nodiscard]] Error&& take_error() { return std::move(std::get<Error>(m_data)); }

   private:
    std::variant<T, Error> m_data;
};

template <>
class [[nodiscard]] Result<void> {
   public:
    Result() = default;
    Result(Error failure) : m_err(std::move(failure)) {}

    [[nodiscard]] bool has_value() const { return !m_err.has_value(); }
    [[nodiscard]] explicit operator bool() const { return has_value(); }

    [[nodiscard]] Error& err() { return *m_err; }
    [[nodiscard]] const Error& err() const { return *m_err; }
    [[nodiscard]] Error&& take_error() { return std::move(*m_err); }

   private:
    std::optional<Error> m_err;
};

class [[nodiscard]] PropagatedFailure {
   public:
    PropagatedFailure(Error&& error,
                      std::source_location location = std::source_location::current())
        : m_err(std::move(error)) {
        m_err.add_trace(location);
    }

    template <typename T>
    operator Result<T>() && {
        return Result<T>(std::move(m_err));
    }

   private:
    Error m_err;
};

template <typename T>
Result<std::decay_t<T>> ok(T&& v) {
    return Result<std::decay_t<T>>(std::forward<T>(v));
}

inline Result<void> ok() { return {}; }

inline Error fail(uint32_t error_code, std::string message,
                  std::source_location location = std::source_location::current()) {
    return {error_code, std::move(message), location};
}

inline Error fail(uint32_t error_code,
                  std::source_location location = std::source_location::current()) {
    return {error_code, detail::win32_msg(error_code), location};
}

inline PropagatedFailure propagate(
    Error&& error, std::source_location location = std::source_location::current()) {
    return {std::move(error), location};
}

#define ML_DETAIL_CONCAT_IMPL(a, b) a##b
#define ML_DETAIL_CONCAT(a, b) ML_DETAIL_CONCAT_IMPL(a, b)
#define ML_DETAIL_UNIQUE(prefix) ML_DETAIL_CONCAT(prefix, __COUNTER__)

/// 对 Result<void> 求值, 失败时立即向上传播
#define ML_TRY(expr)                                                                         \
    do {                                                                                     \
        auto&& ml_detail_status = (expr);                                                    \
        static_assert(                                                                       \
            std::is_same_v<std::remove_cvref_t<decltype(ml_detail_status)>, ::Result<void>>, \
            "ML_TRY 只接受 Result<void>; 需要忽略 Result<T> 时请显式处理值");                \
        if (!ml_detail_status) {                                                             \
            return ::propagate(ml_detail_status.take_error());                               \
        }                                                                                    \
    } while (false)

/// 对 Result<T> 求值, 失败时立即向上传播, 成功时把值移入 decl
/// @note 展开为多条语句, 不能用作 if/else 的无括号分支体
#define ML_TRY_ASSIGN(decl, expr) \
    ML_TRY_ASSIGN_IMPL(ML_DETAIL_UNIQUE(ml_detail_result_), decl, expr)

#define ML_TRY_ASSIGN_IMPL(tmp, decl, expr)                                            \
    auto&& tmp = (expr);                                                               \
    static_assert(!std::is_same_v<std::remove_cvref_t<decltype(tmp)>, ::Result<void>>, \
                  "ML_TRY_ASSIGN 需要 Result<T>; Result<void> 请使用 ML_TRY");         \
    if (!tmp) {                                                                        \
        return ::propagate(tmp.take_error());                                          \
    }                                                                                  \
    decl = tmp.take_value()

template <>
class std::formatter<Error> {
   public:
    static constexpr auto parse(std::format_parse_context& context) { return context.begin(); }

    static auto format(const Error& error, std::format_context& context) {
        auto output =
            std::format_to(context.out(), "{} (code {})\n  at {}:{} `{}`", error.msg, error.code,
                           error.root.file_name(), error.root.line(), error.root.function_name());
        for (const auto& location : error.trace) {
            output = std::format_to(output, "\n  in  {}:{} `{}`", location.file_name(),
                                    location.line(), location.function_name());
        }
        return output;
    }
};

template <typename T>
class std::formatter<Result<T>> {
   public:
    static constexpr auto parse(std::format_parse_context& context) { return context.begin(); }

    static auto format(const Result<T>& result, std::format_context& context) {
        if (result.has_value()) {
            return std::format_to(context.out(), "Ok");
        }
        return std::format_to(context.out(), "{}", result.err());
    }
};
