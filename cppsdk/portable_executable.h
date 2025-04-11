#pragma once

#include <Windows.h>

#include <span>

namespace cppsdk {
struct PortableExecutable {
    std::span<byte> buffer;

    PortableExecutable(std::span<byte> buffer) : buffer {buffer} {}

    bool valid() const {
        PIMAGE_DOS_HEADER dos_header = reinterpret_cast<PIMAGE_DOS_HEADER>(buffer.data());
        if (dos_header->e_magic != IMAGE_DOS_SIGNATURE) {
            return false;
        }

        PIMAGE_NT_HEADERS nt_headers =
            reinterpret_cast<PIMAGE_NT_HEADERS>(buffer.data() + dos_header->e_lfanew);
        return nt_headers->Signature == IMAGE_NT_SIGNATURE;
    }

    PIMAGE_NT_HEADERS nt_headers() const {
        PIMAGE_DOS_HEADER dos_header = reinterpret_cast<PIMAGE_DOS_HEADER>(buffer.data());
        return reinterpret_cast<PIMAGE_NT_HEADERS>(buffer.data() + dos_header->e_lfanew);
    }

    PIMAGE_OPTIONAL_HEADER optional_header() const {
        return &nt_headers()->OptionalHeader;
    }

    std::vector<PIMAGE_SECTION_HEADER> sections() const {
        PIMAGE_NT_HEADERS nt_headers = this->nt_headers();
        PIMAGE_SECTION_HEADER section_header =
            reinterpret_cast<PIMAGE_SECTION_HEADER>(nt_headers + 1);

        WORD number_of_sections = nt_headers->FileHeader.NumberOfSections;

        std::vector<PIMAGE_SECTION_HEADER> sections;
        sections.reserve(number_of_sections);

        for (WORD i = 0; i < number_of_sections; ++i) {
            sections.emplace_back(&section_header[i]);
        }
        return sections;
    }
};
} // namespace cppsdk
