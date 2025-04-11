#pragma once

#include <Windows.h>

#include <lazy_importer.hpp>

namespace cppsdk::overlay {
template<typename Memory>
bool hide_window(Memory& memory, HWND hwnd) {
    // clang-format off
    byte shellcode[] {
        0x48, 0x8B, 0xD9,       // mov rbx,rcx
        0x48, 0x8B, 0x0B,       // mov rcx,[rbx]
        0x8B, 0x53, 0x08,       // mov edx,[rbx+08]
        0x48, 0x8B, 0x43, 0x10, // mov rax,[rbx+10]
        0xFF, 0xE0              // jmp rax
    };
    // clang-format on

    struct {
        HWND hwnd;
        uint64_t affinity;
        uint64_t func;
    } params {
        hwnd,
        WDA_EXCLUDEFROMCAPTURE,
        reinterpret_cast<uint64_t>(LI_FN(SetWindowDisplayAffinity).get())
    };

    auto remote_code_alloc = memory.alloc<uintptr_t>(sizeof(params) + sizeof(shellcode));
    if (!remote_code_alloc) {
        return false;
    }

    uintptr_t remote_code = remote_code_alloc->ptr;
    if (!memory.write(remote_code, params)) {
        return false;
    }
    if (!memory.write(remote_code + sizeof(params), shellcode, sizeof(shellcode))) {
        return false;
    }
    memory.create_thread(remote_code + sizeof(params), remote_code).wait();
    return true;
}
} // namespace cppsdk::overlay
