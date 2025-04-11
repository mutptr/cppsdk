#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace cppsdk {
struct BinaryFile {
    std::vector<byte> buffer;

    BinaryFile(const std::filesystem::path& filename) {
        std::ifstream file {filename, std::ios::binary};

        if (file.is_open()) {
            size_t size = std::filesystem::file_size(filename);
            buffer.resize(size);
            
            file.read(reinterpret_cast<char*>(buffer.data()), size);
        }
    }
};
} // namespace cppsdk
