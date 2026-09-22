#pragma once
#include <cstddef>
#include <filesystem>

namespace siesta
{
    void compress_file(const std::filesystem::path &input, const std::filesystem::path &archive, std::size_t threads);
    void extract_file(const std::filesystem::path &archive, const std::filesystem::path &output);
    void verify_archive(const std::filesystem::path &archive);
}
