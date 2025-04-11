#pragma once

#include <Windows.h>

#include <optional>

#include <lazy_importer.hpp>

namespace cppsdk {
template<typename H>
struct Thread {
    H handle;

    Thread(H handle) : handle {std::move(handle)} {}

    bool get_context(LPCONTEXT ctx) const {
        return LI_FN(GetThreadContext).cached()(handle, ctx);
    }

    bool set_context(LPCONTEXT ctx) const {
        return LI_FN(SetThreadContext).cached()(handle, ctx);
    }

    DWORD suspend() const {
        return LI_FN(SuspendThread).cached()(handle);
    }

    DWORD resume() const {
        return LI_FN(ResumeThread).cached()(handle);
    }

    DWORD wait(DWORD milliseconds = INFINITE) const {
        return LI_FN(WaitForSingleObject).cached()(handle, milliseconds);
    }
};
} // namespace cppsdk
