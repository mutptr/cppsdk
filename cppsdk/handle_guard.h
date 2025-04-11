#pragma once

#include <Windows.h>

namespace cppsdk {
struct HandleGuard {
    HANDLE handle;

    HandleGuard(HANDLE handle) : handle {handle} {}

    HandleGuard(const HandleGuard&) = delete;
    HandleGuard& operator=(const HandleGuard&) = delete;

    HandleGuard(HandleGuard&& other) : handle {other.release()} {}

    HandleGuard& operator=(HandleGuard&& other) {
        handle = other.release();
        return *this;
    }

    operator bool() const {
        return handle && handle != INVALID_HANDLE_VALUE;
    }

    ~HandleGuard() {
        if (operator bool()) {
            CloseHandle(handle);
        }
    }

    operator HANDLE() const {
        return handle;
    }

    HANDLE release() {
        HANDLE handle = this->handle;
        this->handle = nullptr;
        return handle;
    }
};

struct HandleGuardPtr {
    std::shared_ptr<HandleGuard> impl;

    HandleGuardPtr(HANDLE handle) : impl {std::make_shared<HandleGuard>(handle)} {}

    operator bool() const {
        return impl && impl->operator bool();
    }

    operator HANDLE() const {
        return impl->handle;
    }

    HandleGuard& operator*() {
        return *impl;
    }

    HandleGuard& operator->() {
        return *impl;
    }
};

} // namespace cppsdk
