#include "archiver/archive.hpp"
#include <charconv>
#include <iostream>
#include <stdexcept>

namespace
{
    void usage() { std::cout << "Siesta Archive (SARC)\nAuthor: Siesta\n\nUsage:\n  siestarch compress <input-file> <archive.sarc> [--threads N]\n  siestarch extract  <archive.sarc> <output-file>\n  siestarch verify   <archive.sarc>\n"; }
}
int main(int argc, char **argv)
{
    try
    {
        if (argc < 2 || std::string_view(argv[1]) == "help" || std::string_view(argv[1]) == "--help")
        {
            usage();
            return argc < 2 ? 1 : 0;
        }
        std::string_view cmd = argv[1];
        if (cmd == "compress")
        {
            if (argc != 4 && argc != 6)
                throw std::runtime_error("compress requires input and archive; optional --threads N");
            std::size_t t = 1;
            if (argc == 6)
            {
                if (std::string_view(argv[4]) != "--threads")
                    throw std::runtime_error("Expected --threads N");
                auto [p, e] = std::from_chars(argv[5], argv[5] + std::char_traits<char>::length(argv[5]), t);
                if (e != std::errc{} || *p != '\0' || t == 0)
                    throw std::runtime_error("Thread count must be a positive integer");
            }
            siesta::compress_file(argv[2], argv[3], t);
            std::cout << "Compressed successfully.\n";
            return 0;
        }
        if (cmd == "extract")
        {
            if (argc != 4)
                throw std::runtime_error("extract requires archive and output");
            siesta::extract_file(argv[2], argv[3]);
            std::cout << "Extracted and CRC-32 verified.\n";
            return 0;
        }
        if (cmd == "verify")
        {
            if (argc != 3)
                throw std::runtime_error("verify requires archive");
            siesta::verify_archive(argv[2]);
            std::cout << "Archive is valid; CRC-32 verified.\n";
            return 0;
        }
        throw std::runtime_error("Unknown command");
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: " << e.what() << "\n";
        return 2;
    }
}
