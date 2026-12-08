#pragma once

#include <Windows.h>

#include <concepts>
#include <type_traits>
#include <utility>

template <typename Fn>
    requires std::invocable<Fn>
class Defer {
   public:
    explicit Defer(Fn fn) : m_fn(std::move(fn)) {}
    ~Defer() noexcept {
        if (m_active) {
            m_fn();
        }
    }
    Defer(const Defer&) = delete;
    Defer& operator=(const Defer&) = delete;
    Defer(Defer&&) = delete;
    Defer& operator=(Defer&&) = delete;

    /// 放弃本次清理(资源所有权已移交)
    void dismiss() noexcept { m_active = false; }

   private:
    Fn m_fn;
    bool m_active = true;
};

template <typename Fn>
[[nodiscard]] auto defer(Fn&& fn) {
    return Defer<std::decay_t<Fn>>(std::forward<Fn>(fn));
}

class UniqueHandle {
   public:
    UniqueHandle() = default;
    explicit UniqueHandle(HANDLE h) : m_h(h) {}
    ~UniqueHandle() { reset(); }
    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;
    UniqueHandle(UniqueHandle&& other) noexcept : m_h(std::exchange(other.m_h, nullptr)) {}
    UniqueHandle& operator=(UniqueHandle&& other) noexcept {
        if (this != &other) {
            reset(std::exchange(other.m_h, nullptr));
        }
        return *this;
    }

    void reset(HANDLE h = nullptr) {
        if (m_h != nullptr && m_h != INVALID_HANDLE_VALUE) {
            CloseHandle(m_h);
        }
        m_h = h;
    }
    [[nodiscard]] HANDLE release() { return std::exchange(m_h, nullptr); }
    [[nodiscard]] HANDLE get() const { return m_h; }
    explicit operator bool() const { return m_h != nullptr && m_h != INVALID_HANDLE_VALUE; }

   private:
    HANDLE m_h = nullptr;
};

class UniqueSvc {
   public:
    explicit UniqueSvc(SC_HANDLE h = nullptr) : m_h(h) {}
    ~UniqueSvc() { reset(); }
    UniqueSvc(const UniqueSvc&) = delete;
    UniqueSvc& operator=(const UniqueSvc&) = delete;
    UniqueSvc(UniqueSvc&& other) noexcept : m_h(std::exchange(other.m_h, nullptr)) {}
    UniqueSvc& operator=(UniqueSvc&& other) noexcept {
        if (this != &other) {
            reset(std::exchange(other.m_h, nullptr));
        }
        return *this;
    }

    void reset(SC_HANDLE h = nullptr) {
        if (m_h != nullptr) {
            CloseServiceHandle(m_h);
        }
        m_h = h;
    }
    [[nodiscard]] SC_HANDLE release() { return std::exchange(m_h, nullptr); }
    [[nodiscard]] SC_HANDLE get() const { return m_h; }
    explicit operator bool() const { return m_h != nullptr; }

   private:
    SC_HANDLE m_h = nullptr;
};
