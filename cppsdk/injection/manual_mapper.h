#pragma once

#include <Windows.h>

#include <span>

#include <lazy_importer.hpp>

#include <cppsdk/handle_guard.h>
#include <cppsdk/memory/block.h>
#include <cppsdk/memory/memory.h>
#include <cppsdk/portable_executable.h>

namespace cppsdk::injection {
namespace mmap {
    struct MapCtx {
        uintptr_t base;
        bool seh;

        decltype(&LoadLibraryA) _LoadLibraryA = LI_FN(LoadLibraryA).get();
        decltype(&GetProcAddress) _GetProcAddress = LI_FN(GetProcAddress).get();
        decltype(&RtlAddFunctionTable) _RtlAddFunctionTable = LI_FN(RtlAddFunctionTable).get();
    };

    static void __stdcall shellcode(MapCtx* ctx) {
        PIMAGE_DOS_HEADER dos_header = reinterpret_cast<PIMAGE_DOS_HEADER>(ctx->base);
        PIMAGE_NT_HEADERS nt_headers =
            reinterpret_cast<PIMAGE_NT_HEADERS>(ctx->base + dos_header->e_lfanew);

        uintptr_t delta = ctx->base - nt_headers->OptionalHeader.ImageBase;

        PIMAGE_BASE_RELOCATION base_relocation = reinterpret_cast<PIMAGE_BASE_RELOCATION>(
            ctx->base
            + nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC]
                  .VirtualAddress
        );
        for (; base_relocation->VirtualAddress;
             base_relocation = reinterpret_cast<PIMAGE_BASE_RELOCATION>(
                 reinterpret_cast<uintptr_t>(base_relocation) + base_relocation->SizeOfBlock
             )) {
            uint16_t* type_offset = reinterpret_cast<uint16_t*>(base_relocation + 1);
            uint16_t* type_offset_end = reinterpret_cast<uint16_t*>(
                reinterpret_cast<uintptr_t>(base_relocation) + base_relocation->SizeOfBlock
            );

            for (; type_offset < type_offset_end; ++type_offset) {
                if (*type_offset) {
                    uintptr_t* offset = reinterpret_cast<uintptr_t*>(
                        ctx->base + base_relocation->VirtualAddress + (*type_offset & 0xFFF)
                    );
                    *offset += delta;
                }
            }
        }

        PIMAGE_IMPORT_DESCRIPTOR import_descriptor = reinterpret_cast<PIMAGE_IMPORT_DESCRIPTOR>(
            ctx->base
            + nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress
        );
        for (; import_descriptor->Characteristics; ++import_descriptor) {
            PIMAGE_THUNK_DATA original_first_thunk = reinterpret_cast<PIMAGE_THUNK_DATA>(
                ctx->base + import_descriptor->OriginalFirstThunk
            );
            PIMAGE_THUNK_DATA first_thunk =
                reinterpret_cast<PIMAGE_THUNK_DATA>(ctx->base + import_descriptor->FirstThunk);
            HMODULE dll =
                ctx->_LoadLibraryA(reinterpret_cast<LPCSTR>(ctx->base + import_descriptor->Name));
            if (dll) {
                for (; original_first_thunk->u1.AddressOfData;
                     ++original_first_thunk, ++first_thunk) {
                    if (IMAGE_SNAP_BY_ORDINAL(original_first_thunk->u1.Ordinal)) {
                        FARPROC function = ctx->_GetProcAddress(
                            dll,
                            reinterpret_cast<const char*>(
                                IMAGE_ORDINAL(original_first_thunk->u1.Ordinal)
                            )
                        );
                        first_thunk->u1.Function =
                            reinterpret_cast<decltype(IMAGE_THUNK_DATA::u1.Function)>(function);
                    } else {
                        PIMAGE_IMPORT_BY_NAME import_by_name =
                            reinterpret_cast<PIMAGE_IMPORT_BY_NAME>(
                                ctx->base + original_first_thunk->u1.AddressOfData
                            );
                        FARPROC function = ctx->_GetProcAddress(
                            dll,
                            reinterpret_cast<const char*>(import_by_name->Name)
                        );
                        first_thunk->u1.Function =
                            reinterpret_cast<decltype(IMAGE_THUNK_DATA::u1.Function)>(function);
                    }
                }
            }
        }

        PIMAGE_TLS_DIRECTORY tls_directory = reinterpret_cast<PIMAGE_TLS_DIRECTORY>(
            ctx->base
            + nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_TLS].VirtualAddress
        );
        if (tls_directory) {
            PIMAGE_TLS_CALLBACK* callback =
                reinterpret_cast<PIMAGE_TLS_CALLBACK*>(tls_directory->AddressOfCallBacks);
            for (; callback && *callback; ++callback) {
                (*callback)(reinterpret_cast<PVOID>(ctx->base), DLL_PROCESS_ATTACH, nullptr);
            }
        }

        if (ctx->seh) {
            PIMAGE_DATA_DIRECTORY data_directory =
                &nt_headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
            if (data_directory->Size) {
                ctx->_RtlAddFunctionTable(
                    reinterpret_cast<PRUNTIME_FUNCTION>(ctx->base + data_directory->VirtualAddress),
                    data_directory->Size / sizeof(RUNTIME_FUNCTION),
                    ctx->base
                );
            }
        }

        if (nt_headers->OptionalHeader.AddressOfEntryPoint) {
            auto dllmain = reinterpret_cast<BOOL(__stdcall*)(HINSTANCE, DWORD, LPVOID)>(
                ctx->base + nt_headers->OptionalHeader.AddressOfEntryPoint
            );
            dllmain(reinterpret_cast<HINSTANCE>(ctx->base), DLL_PROCESS_ATTACH, nullptr);
        }
    }

    static HMODULE __stdcall shellcode_next(MapCtx* ctx) {
        return ctx->_LoadLibraryA(nullptr);
    }
} // namespace mmap

template<typename Memory>
struct ManualMapper {
    Memory memory;

    ManualMapper(Memory memory) : memory {std::move(memory)} {}

    bool inject(std::span<byte> buffer, bool seh = false) {
        size_t code_size = reinterpret_cast<size_t>(mmap::shellcode_next)
            - reinterpret_cast<size_t>(mmap::shellcode);

        PortableExecutable pe = buffer;
        if (!pe.valid()) {
            return false;
        }
        PIMAGE_OPTIONAL_HEADER optional_header = pe.optional_header();

        DWORD size_of_image = optional_header->SizeOfImage;
        DWORD size_of_headers = optional_header->SizeOfHeaders;

        auto remote_image = memory.alloc<uintptr_t>(size_of_image);
        if (!remote_image) {
            return false;
        }

        mmap::MapCtx ctx {};
        ctx.base = remote_image->ptr;
        ctx.seh = seh;

        if (!memory.write(ctx.base, buffer.data(), size_of_headers)) {
            return false;
        }

        for (auto section : pe.sections()) {
            if (!memory.write(
                    ctx.base + section->VirtualAddress,
                    buffer.data() + section->PointerToRawData,
                    section->SizeOfRawData
                )) {
                return false;
            }
        }

        auto remote_code_alloc = memory.alloc<uintptr_t>(code_size + sizeof(ctx));
        if (!remote_code_alloc) {
            return false;
        }

        uintptr_t remote_code = remote_code_alloc->ptr;
        if (!memory.write(remote_code, mmap::shellcode, code_size)) {
            return false;
        }
        if (!memory.write(remote_code + code_size, ctx)) {
            return false;
        }

        memory.create_fake_thread(remote_code, WaitForMultipleObjects, remote_code + code_size)
            .wait();
        //memory.create_thread(remote_code, remote_code + code_size).wait();

        remote_image->release();
        return true;
    }
};
} // namespace cppsdk::injection
