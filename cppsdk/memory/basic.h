#pragma once

#include <Windows.h>

#include <lazy_importer.hpp>

#include <phnt.h>

namespace cppsdk::memory {
struct Basic {
    template<typename Self>
    LPVOID VirtualAllocEx(
        this Self&& self,
        LPVOID lpAddress,
        size_t dwSize,
        DWORD flAllocationType,
        DWORD flProtect
    ) {
        using VirtualAllocEx = decltype(&::VirtualAllocEx);
        return LI_FN_DEF(VirtualAllocEx)
            .cached()(self.handle, lpAddress, dwSize, flAllocationType, flProtect);
    }

    template<typename Self>
    BOOL VirtualFreeEx(this Self&& self, LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType) {
        using VirtualFreeEx = decltype(&::VirtualFreeEx);
        return LI_FN_DEF(VirtualFreeEx)(self.handle, lpAddress, dwSize, dwFreeType);
    }

    template<typename Self>
    NTSTATUS NtQueryInformationProcess(
        this Self&& self,
        PROCESSINFOCLASS ProcessInformationClass,
        PVOID ProcessInformation,
        ULONG ProcessInformationLength,
        PULONG ReturnLength
    ) {
        using NtQueryInformationProcess = decltype(&::NtQueryInformationProcess);
        return LI_FN_DEF(NtQueryInformationProcess)
            .nt_cached()(
                self.handle,
                ProcessInformationClass,
                ProcessInformation,
                ProcessInformationLength,
                ReturnLength
            );
    }

    template<typename Self>
    HANDLE CreateRemoteThread(
        this Self&& self,
        LPSECURITY_ATTRIBUTES lpThreadAttributes,
        SIZE_T dwStackSize,
        LPTHREAD_START_ROUTINE lpStartAddress,
        LPVOID lpParameter,
        DWORD dwCreationFlags,
        LPDWORD lpThreadId
    ) {
        using CreateRemoteThread = decltype(&::CreateRemoteThread);
        return LI_FN_DEF(CreateRemoteThread)
            .cached()(
                self.handle,
                lpThreadAttributes,
                dwStackSize,
                lpStartAddress,
                lpParameter,
                dwCreationFlags,
                lpThreadId
            );
    }
};
} // namespace cppsdk::memory
