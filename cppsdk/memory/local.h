#pragma once

#include <Windows.h>

#include "basic.h"
#include "memory.h"

namespace cppsdk::memory {
struct Local: public Basic, public Memory {
    HANDLE handle = GetCurrentProcess();

    BOOL ReadProcessMemory(
        LPCVOID lpBaseAddress,
        LPVOID lpBuffer,
        size_t nSize,
        size_t* lpNumberOfBytesRead
    ) const {
        __try {
            memcpy(lpBuffer, lpBaseAddress, nSize);
            return TRUE;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return FALSE;
        }
    }

    BOOL WriteProcessMemory(
        LPVOID lpBaseAddress,
        LPCVOID lpBuffer,
        size_t nSize,
        size_t* lpNumberOfBytesWritten
    ) const {
        __try {
            memcpy(lpBaseAddress, lpBuffer, nSize);
            return TRUE;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return FALSE;
        }
    }
};
} // namespace cppsdk::memory
