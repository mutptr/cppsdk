#pragma once

#include <Windows.h>

namespace cppsdk::memory {
template<typename Memory, typename T>
struct Block {
    Memory memory;
    T ptr;
    size_t size;

    Block(Memory memory, T ptr, size_t size) : memory {memory}, ptr {ptr}, size {size} {}

    Block(const Block&) = delete;

    Block& operator=(const Block&) = delete;

    Block(Block&& other) :
        memory {other.memory},
        ptr {other.release()},
        size {other.size} {}

    Block& operator=(Block&& other) {
        memory = other.memory;
        ptr = other.release();
        size = other.size;
        return *this;
    }

    ~Block() {
        if (ptr) {
            memory.free(ptr);
        }
    }

    operator T() const {
        return ptr;
    }

    T release() {
        T ptr = this->ptr;
        this->ptr = T {};
        return ptr;
    }
};
} // namespace cppsdk::memory
