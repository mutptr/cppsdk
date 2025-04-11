#pragma once

#include <Windows.h>

#include <optional>
#include <ranges>
#include <string>

#include "../thread.h"
#include "basic.h"
#include "block.h"
#include "traits.h"

namespace cppsdk::memory {

struct Memory {
    template<typename Address, typename Buffer, typename Self>
    bool read(this Self&& self, Address address, Buffer buffer, size_t size)
        requires traits::Readable<Self>
    {
        return self.ReadProcessMemory(
            reinterpret_cast<LPCVOID>(address),
            reinterpret_cast<LPVOID>(buffer),
            size,
            nullptr
        );
    }

    template<typename Address, traits::ContainerLike Buffer, typename Self>
    bool read(this Self&& self, Address address, Buffer& buffer) {
        return self.read(address, buffer.data(), buffer.size() * sizeof(buffer[0]));
    }

    template<typename R, typename Address, typename Self>
    std::optional<R> read(this Self&& self, Address address) {
        R result {};
        if (self.read(address, &result, sizeof(result))) {
            return result;
        }
        return std::nullopt;
    }

    template<typename Self>
    std::optional<std::wstring> read(this Self&& self, UNICODE_STRING unicode_string) {
        std::wstring module_name;
        module_name.resize(unicode_string.Length / sizeof(wchar_t));
        if (self.read(unicode_string.Buffer, module_name)) {
            return module_name;
        }

        return std::nullopt;
    }

    template<typename R, typename Address, typename Self>
    std::optional<R> resolve_address(this Self&& self, Address address, size_t instruction_size) {
        uintptr_t addr = (uintptr_t)address;
        std::optional<int> b = self.read<int>(addr + instruction_size - 4);
        if (!b) {
            return std::nullopt;
        }
        return (R)(addr + *b + instruction_size);
    }

    template<
        typename R,
        typename Address,
        typename Container = std::initializer_list<size_t>,
        typename Self>
    std::optional<R> read_ptr(this Self&& self, Address address, const Container& offsets) {
        std::optional<uintptr_t> addr = (uintptr_t)address;
        for (auto i = offsets.begin(); i < offsets.end() - 1; ++i) {
            addr = self.read<uintptr_t>(*addr + *i);
            if (!addr) {
                return std::nullopt;
            }
        }
        return self.read<R>(*addr + *(offsets.end() - 1));
    }

    template<typename Address, typename Buffer, typename Self>
    bool write(this Self&& self, Address address, Buffer buffer, size_t size)
        requires traits::Writeable<Self>
    {
        return self.WriteProcessMemory(
            reinterpret_cast<LPVOID>((uintptr_t)address),
            reinterpret_cast<LPCVOID>(buffer),
            size,
            nullptr
        );
    }

    template<typename Buffer, typename Address, typename Self>
    bool write(this Self&& self, Address address, const Buffer& buffer) {
        if constexpr (traits::ContainerLike<Buffer>) {
            return self.write(address, buffer.data(), buffer.size() * sizeof(buffer[0]));
        }
        return self.write(address, &buffer, sizeof(buffer));
    }

    template<typename R, typename Self>
    std::optional<Block<Self, R>> alloc(
        this Self&& self,
        size_t size,
        DWORD type = MEM_COMMIT | MEM_RESERVE,
        DWORD protect = PAGE_EXECUTE_READWRITE
    ) {
        R r = reinterpret_cast<R>(self.VirtualAllocEx(nullptr, size, type, protect));
        if (r) {
            return Block<Self, R> {self, r, size};
        }
        return std::nullopt;
    }

    template<typename Address, typename Self>
    bool free(this Self&& self, Address address) {
        return self.VirtualFreeEx(reinterpret_cast<LPVOID>(address), 0, MEM_RELEASE);
    }

    template<typename Self>
    std::optional<PEB> peb(this Self&& self) {
        PROCESS_BASIC_INFORMATION pbi {};
        if (!NT_SUCCESS(self.NtQueryInformationProcess(
                PROCESSINFOCLASS::ProcessBasicInformation,
                &pbi,
                sizeof(pbi),
                nullptr
            ))) {
            return std::nullopt;
        }

        return self.read<PEB>(pbi.PebBaseAddress);
    }

    template<typename Self>
    void
    enumerate_modules(this Self&& self, std::function<bool(const LDR_DATA_TABLE_ENTRY&)> callback) {
        std::optional<PEB> peb_opt = self.peb();
        if (!peb_opt) {
            return;
        }

        std::optional<PEB_LDR_DATA> ldr = self.read<PEB_LDR_DATA>(peb_opt->Ldr);
        if (!ldr) {
            return;
        }

        LIST_ENTRY* tail = reinterpret_cast<LIST_ENTRY*>(
            reinterpret_cast<uintptr_t>(peb_opt->Ldr)
            + offsetof(PEB_LDR_DATA, InLoadOrderModuleList)
        );

        std::optional entry =
            LDR_DATA_TABLE_ENTRY {.InLoadOrderLinks = {.Flink = ldr->InLoadOrderModuleList.Flink}};

        do {
            entry = self.read<LDR_DATA_TABLE_ENTRY>(entry->InLoadOrderLinks.Flink);
            if (!entry) {
                break;
            }

            if (callback(*entry)) {
                break;
            }
        } while (entry->InLoadOrderLinks.Flink != tail);
    }

    template<typename R, typename Self>
    std::optional<R> main_module(this Self&& self) {
        std::optional<R> result;
        self.enumerate_modules([&](const LDR_DATA_TABLE_ENTRY& entry) {
            result = reinterpret_cast<R>(entry.DllBase);
            return true;
        });
        return result;
    }

    template<typename R, typename Self>
    std::optional<R> get_module_handle(this Self&& self, std::wstring_view name) {
        auto lower_name = name | std::views::transform(tolower);

        std::optional<R> result;
        self.enumerate_modules([&](const LDR_DATA_TABLE_ENTRY& entry) {
            std::optional<std::wstring> module_name = self.read(entry.BaseDllName);
            if (module_name
                && std::ranges::equal(*module_name | std::views::transform(tolower), lower_name)) {
                result = reinterpret_cast<R>(entry.DllBase);
                return true;
            }
            return false;
        });
        return result;
    }

    template<typename StartAddress, typename Parameter, typename Self>
    Thread<HandleGuard>
    create_thread(this Self&& self, StartAddress start_address, Parameter parameter) {
        return HandleGuard {self.CreateRemoteThread(
            nullptr,
            0,
            reinterpret_cast<LPTHREAD_START_ROUTINE>(start_address),
            reinterpret_cast<LPVOID>(parameter),
            0,
            nullptr
        )};
    }

    template<typename StartAddress, typename FakeAddress, typename Parameter, typename Self>
    Thread<HandleGuard> create_fake_thread(
        this Self&& self,
        StartAddress start_address,
        FakeAddress fake_address,
        Parameter parameter
    ) {
        Thread thread = HandleGuard {self.CreateRemoteThread(
            nullptr,
            0,
            reinterpret_cast<LPTHREAD_START_ROUTINE>(fake_address),
            reinterpret_cast<LPVOID>(parameter),
            CREATE_SUSPENDED,
            nullptr
        )};
        if (thread.handle) {
            CONTEXT ctx {.ContextFlags = CONTEXT_INTEGER};
            thread.get_context(&ctx);
#if _WIN64
            ctx.Rcx = start_address;
#else
            ctx.Eax = start_address;
#endif
            thread.set_context(&ctx);
            thread.resume();
        }
        return thread;
    }
};

} // namespace cppsdk::memory
