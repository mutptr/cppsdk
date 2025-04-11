#pragma once

#include <Windows.h>
#include <stdint.h>

#include <string>

#include <cppsdk/memory/block.h>
#include <cppsdk/memory/memory.h>

namespace cppsdk::injection {
template<typename Memory>
struct LoadLibraryW {
    Memory memory;

    LoadLibraryW(Memory memory) : memory {std::move(memory)} {}

    bool inject(std::wstring_view path) {
        auto str = memory.alloc<uintptr_t>(path.length() * sizeof(path[0]));
        if (!str) {
            return false;
        }
        if (!memory.write(str->ptr, path)) {
            return false;
        }

        memory.create_thread(::LoadLibraryW, str->ptr).wait();
        return true;
    }

};
} // namespace cppsdk::injection
