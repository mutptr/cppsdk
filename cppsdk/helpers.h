#pragma once

#include <Windows.h>

#include <TlHelp32.h>

#include <memory>
#include <vector>

#include <phnt.h>
#include <lazy_importer.hpp>

#pragma comment(lib, "ntdll.lib")
#include "handle_guard.h"

namespace cppsdk {
inline std::vector<DWORD> find_process_by_name(std::wstring_view name) {
    std::vector<DWORD> result;
    HandleGuard handle = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (!handle) {
        return result;
    }

    PROCESSENTRY32W entry {.dwSize = sizeof(entry)};

    if (Process32FirstW(handle, &entry)) {
        do {
            if (_wcsicmp(entry.szExeFile, name.data()) == 0) {
                result.emplace_back(entry.th32ProcessID);
            }
        } while (Process32NextW(handle, &entry));
    }

    return result;
}

inline NTSTATUS enumerate_handles(std::function<bool(const SYSTEM_HANDLE_TABLE_ENTRY_INFO&)> callback) {
    std::vector<byte> buffer(1);
    ULONG buffer_size = 0;

    NTSTATUS status = STATUS_INFO_LENGTH_MISMATCH;
    while (status == STATUS_INFO_LENGTH_MISMATCH) {
        status = NtQuerySystemInformation(
                         SYSTEM_INFORMATION_CLASS::SystemHandleInformation,
                         buffer.data(),
                         static_cast<ULONG>(buffer.size()),
                         &buffer_size
                     );
        if (!NT_SUCCESS(status)) {
            if (status == STATUS_INFO_LENGTH_MISMATCH) {
                buffer.resize(buffer_size);
                continue;
            }
            return status;
        }
    }

    PSYSTEM_HANDLE_INFORMATION handle_info =
        reinterpret_cast<PSYSTEM_HANDLE_INFORMATION>(buffer.data());

    ULONG handle_count = handle_info->NumberOfHandles;
    LOGD("handle_count: {}, {:#x}", handle_count, buffer_size);
    for (size_t i = 0; i < handle_count; ++i) {
        auto& handle = handle_info->Handles[i];
        if (callback(handle)) {
            //break;
        }
    }
    return STATUS_SUCCESS;
}
} // namespace cppsdk
