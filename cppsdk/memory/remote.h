#pragma once

#include <Windows.h>

#include "basic.h"
#include "memory.h"

namespace cppsdk::memory {
template<typename H>
struct Remote: public Basic, public Memory {
    H handle;

    Remote(H handle) : handle {std::move(handle)} {}

    BOOL ReadProcessMemory(
        LPCVOID lpBaseAddress,
        LPVOID lpBuffer,
        size_t nSize,
        size_t* lpNumberOfBytesRead
    ) const {
        using ReadProcessMemory = decltype(&::ReadProcessMemory);
        return LI_FN_DEF(ReadProcessMemory)
            .cached()(handle, lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesRead);
    }

    BOOL WriteProcessMemory(
        LPVOID lpBaseAddress,
        LPCVOID lpBuffer,
        size_t nSize,
        size_t* lpNumberOfBytesWritten
    ) const {
        using WriteProcessMemory = decltype(&::WriteProcessMemory);
        return LI_FN_DEF(WriteProcessMemory)
            .cached()(handle, lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesWritten);
    }
};
}
