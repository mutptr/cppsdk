#pragma once

#include <Windows.h>

#include <concepts>

namespace cppsdk::memory::traits {
template<typename T>
concept HandleLike = requires(T t) {
    { static_cast<HANDLE>(t) } -> std::convertible_to<HANDLE>;
};

template<typename T>
concept HandlePtrLike = requires(T t) {
    { static_cast<HANDLE>(*t) } -> std::convertible_to<HANDLE>;
};

template<typename T>
concept Readable = requires(
    T t,
    LPCVOID lpBaseAddress,
    LPVOID lpBuffer,
    size_t nSize,
    size_t* lpNumberOfBytesRead
) {
    {
        t.ReadProcessMemory(lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesRead)
    } -> std::convertible_to<BOOL>;
};

template<typename T>
concept Writeable = requires(
    T t,
    LPVOID lpBaseAddress,
    LPCVOID lpBuffer,
    size_t nSize,
    size_t* lpNumberOfBytesWritten
) {
    {
        t.WriteProcessMemory(lpBaseAddress, lpBuffer, nSize, lpNumberOfBytesWritten)
    } -> std::convertible_to<BOOL>;
};

template<typename T>
concept ContainerLike = requires(T t) {
    { t.data() } -> std::convertible_to<const void*>;
    { t.size() } -> std::convertible_to<size_t>;
};
} // namespace traits
