#pragma once

#include <array>
#include <optional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace cppsdk::memory {

namespace pattern {
    namespace detail {
        consteval std::optional<byte> parse_hex(char c) {
            if (c >= '0' && c <= '9') {
                return c - '0';
            }
            c |= 32;
            if (c >= 'a' && c <= 'f') {
                return c - 'a' + 10;
            }
            return std::nullopt;
        }
    } // namespace detail

    template<size_t N>
    struct Pattern: public std::array<std::variant<byte, std::monostate>, N> {
        using Base = std::array<std::variant<byte, std::monostate>, N>;

        consteval Pattern(Base pat) : Base {std::move(pat)} {}

        bool match(std::span<byte> arrays) const {
            if (arrays.size() < this->size()) {
                return false;
            }
            return std::equal(
                this->begin(),
                this->end(),
                arrays.begin(),
                [](const std::variant<byte, std::monostate>& a, byte b) {
                    return std::holds_alternative<std::monostate>(a) || std::get<byte>(a) == b;
                }
            );
        }
    };

    template<size_t N>
    consteval Pattern<N / 3> parse(const char (&pattern)[N]) {
        std::array<std::variant<byte, std::monostate>, N / 3> pat;
        pat.fill(std::monostate {});
        for (size_t i = 0; i < N; i += 3) {
            std::optional<byte> high = detail::parse_hex(pattern[i]);
            std::optional<byte> low = detail::parse_hex(pattern[i + 1]);
            if (high && low) {
                pat[i / 3] = static_cast<byte>((*high << 4) | *low);
            }
        }
        return Pattern<N / 3> {pat};
    }

} // namespace pattern

template<typename Memory>
struct Scanner {
    Memory memory;

    Scanner(Memory memory) : memory {std::move(memory)} {}

    template<size_t N>
    std::vector<uintptr_t>
    find(const pattern::Pattern<N>& pattern, uintptr_t start, size_t size) const {
        LOGD("scanning {:#x} {:#x}", start, size);
        std::vector<byte> arrays(size);
        std::vector<uintptr_t> result;
        if (memory.read(start, arrays)) {
            for (size_t i = 0; i <= size - pattern.size(); ++i) {
                if (pattern.match({arrays.begin() + i, arrays.size() - i})) {
                    result.emplace_back(start + i);
                }
            }
        }
        return result;
    }
};
} // namespace cppsdk::memory
