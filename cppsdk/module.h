#pragma once

#include <stdint.h>

namespace cppsdk {
struct Module {
    uintptr_t ptr;
    size_t size;
    uintptr_t base_of_code;
    size_t size_of_code;
};
} // namespace cppsdk
