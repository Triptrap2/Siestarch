#include "archiver/archive.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
int main()
{
    auto root = std::filesystem::temp_directory_path() / "siesta_archive_smoke";
    std::filesystem::create_directories(root);
    auto input = root / "input.bin", archive = root / "data.sarc", restored = root / "restored.bin";
    {
        std::ofstream out(input, std::ios::binary);
        for (int i = 0; i < 50000; ++i)
            out.put(static_cast<char>((i * i + i / 9) % 251));
    }
    siesta::compress_file(input, archive, 4);
    siesta::verify_archive(archive);
    siesta::extract_file(archive, restored);
    {
        std::ifstream a(input, std::ios::binary), b(restored, std::ios::binary);
        std::vector<char> x((std::istreambuf_iterator<char>(a)), {}), y((std::istreambuf_iterator<char>(b)), {});
        if (x != y)
        {
            std::cerr << "round-trip mismatch\n";
            return 1;
        }
    }
    auto damaged = root / "bad.sarc";
    std::filesystem::copy_file(archive, damaged, std::filesystem::copy_options::overwrite_existing);
    {
        std::fstream f(damaged, std::ios::binary | std::ios::in | std::ios::out);
        f.seekg(2074);
        char c;
        f.get(c);
        f.seekp(2074);
        f.put(static_cast<char>(c ^ 1));
    }
    try
    {
        siesta::verify_archive(damaged);
        std::cerr << "corruption was accepted\n";
        return 1;
    }
    catch (...)
    {
    }
    std::filesystem::remove_all(root);
    return 0;
}
