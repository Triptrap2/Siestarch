#include "archiver/archive.hpp"
#include "archiver/crc32.hpp"
#include "archiver/huffman.hpp"
#include <algorithm>
#include <array>
#include <fstream>
#include <future>
#include <limits>
#include <stdexcept>

namespace siesta
{
    namespace
    {
        constexpr std::uint64_t kMaxBytes = 16ull * 1024 * 1024 * 1024;
        constexpr std::array<char, 4> kMagic{'S', 'A', 'R', 'C'};

        struct Analysis
        {
            Frequencies frequencies{};
            std::uint32_t crc{};
        };

        void require(bool value, const char *message)
        {
            if (!value)
                throw std::runtime_error(message);
        }

        template <class T>
        void put(std::ostream &os, T v)
        {
            for (std::size_t i = 0; i < sizeof(T); ++i)
                os.put(static_cast<char>((v >> (i * 8)) & 0xff));
        }
        template <class T>
        T get(std::istream &is)
        {
            T v{};
            for (std::size_t i = 0; i < sizeof(T); ++i)
            {
                auto c = is.get();
                if (c == EOF)
                    throw std::runtime_error("Truncated archive header");
                v |= static_cast<T>(static_cast<std::uint64_t>(static_cast<unsigned char>(c)) << (i * 8));
            }
            return v;
        }
        std::vector<std::uint8_t> read_file(const std::filesystem::path &p)
        {
            auto n = std::filesystem::file_size(p);
            require(n <= kMaxBytes, "Input exceeds 16 GiB limit");
            std::ifstream in(p, std::ios::binary);
            require(!!in, "Cannot open input file");
            std::vector<std::uint8_t> d(static_cast<std::size_t>(n));
            if (n)
                in.read(reinterpret_cast<char *>(d.data()), static_cast<std::streamsize>(n));
            require(!!in || n == 0, "Could not read input file");
            return d;
        }
        Analysis analyze_parallel(const std::vector<std::uint8_t> &d, std::size_t threads)
        {
            threads = std::clamp<std::size_t>(threads ? threads : 1, 1, 32);
            threads = std::min<std::size_t>(threads, std::max<std::size_t>(1, (d.size() + 1024 * 1024 - 1) / (1024 * 1024)));
            std::vector<std::future<Analysis>> jobs;
            std::size_t chunk = (d.size() + threads - 1) / threads;
            for (std::size_t i = 0; i < threads; ++i)
            {
                auto begin = i * chunk, end = std::min(d.size(), begin + chunk);
                if (begin >= end)
                    break;
                jobs.push_back(std::async(std::launch::async, [&d, begin, end]
                                          { Analysis a; for(std::size_t j=begin;j<end;++j) ++a.frequencies[d[j]]; a.crc=crc32(d.data()+begin,end-begin); return a; }));
            }
            Analysis total;
            std::uint32_t state = 0xFFFFFFFFu;
            for (std::size_t i = 0; i < jobs.size(); ++i)
            {
                auto a = jobs[i].get();
                for (int j = 0; j < 256; ++j)
                    total.frequencies[j] += a.frequencies[j];
                auto begin = i * chunk, end = std::min(d.size(), begin + chunk);
                state = crc32(d.data() + begin, end - begin, state);
            }
            total.crc = state ^ 0xFFFFFFFFu;
            return total;
        }
        struct Parsed
        {
            Frequencies f{};
            std::uint64_t original{};
            std::uint32_t crc{};
            std::uint64_t bits{};
            std::vector<std::uint8_t> payload;
        };
        Parsed read_archive(const std::filesystem::path &path)
        {
            std::ifstream in(path, std::ios::binary);
            require(!!in, "Cannot open archive");
            for (char x : kMagic)
                require(in.get() == x, "Not a Siesta archive");
            require(get<std::uint16_t>(in) == 1, "Unsupported archive version");
            auto p = Parsed{};
            p.original = get<std::uint64_t>(in);
            p.crc = get<std::uint32_t>(in);
            for (auto &x : p.f)
                x = get<std::uint64_t>(in);
            p.bits = get<std::uint64_t>(in);
            require(p.original <= kMaxBytes, "Declared size exceeds safety limit");
            std::uint64_t sum = 0;
            for (auto x : p.f)
            {
                require(x <= p.original, "Invalid frequency table");
                require(sum <= p.original - x, "Frequency table overflows declared size");
                sum += x;
            }
            require(sum == p.original, "Frequency table does not match declared size");
            auto bytes = (p.bits + 7) / 8;
            require(bytes <= kMaxBytes, "Payload exceeds safety limit");
            p.payload.resize(static_cast<std::size_t>(bytes));
            if (bytes)
                in.read(reinterpret_cast<char *>(p.payload.data()), static_cast<std::streamsize>(bytes));
            require(!!in || bytes == 0, "Truncated archive payload");
            if (bytes && p.bits % 8)
            {
                const auto unused = static_cast<unsigned>(8 - (p.bits % 8));
                require((p.payload.back() & ((1u << unused) - 1u)) == 0, "Archive has non-zero padding bits");
            }
            require(in.peek() == EOF, "Archive has unexpected trailing data");
            return p;
        }
        std::vector<std::uint8_t> unpack_checked(const std::filesystem::path &a)
        {
            auto p = read_archive(a);
            auto out = decode(p.payload, p.bits, p.f, p.original);
            require((crc32(out.data(), out.size()) ^ 0xFFFFFFFFu) == p.crc, "CRC-32 mismatch: archive is corrupted");
            return out;
        }
    }
    void compress_file(const std::filesystem::path &input, const std::filesystem::path &archive, std::size_t threads)
    {
        require(std::filesystem::is_regular_file(input), "Input must be a regular file");
        auto d = read_file(input);
        auto analysis = analyze_parallel(d, threads);
        auto codes = make_codes(analysis.frequencies);
        std::uint64_t bits{};
        auto packed = encode(d, codes, bits);
        std::ofstream out(archive, std::ios::binary | std::ios::trunc);
        require(!!out, "Cannot create archive");
        for (char x : kMagic)
            out.put(x);
        put<std::uint16_t>(out, 1);
        put(out, static_cast<std::uint64_t>(d.size()));
        put(out, analysis.crc);
        for (auto x : analysis.frequencies)
            put(out, x);
        put(out, bits);
        if (!packed.empty())
            out.write(reinterpret_cast<const char *>(packed.data()), packed.size());
        require(!!out, "Could not write archive");
    }
    void extract_file(const std::filesystem::path &archive, const std::filesystem::path &output)
    {
        auto d = unpack_checked(archive);
        auto temp = output;
        temp += ".partial";
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        require(!!out, "Cannot create output file");
        if (!d.empty())
            out.write(reinterpret_cast<const char *>(d.data()), d.size());
        out.close();
        require(!!out, "Could not write output file");
        std::error_code ec;
        std::filesystem::rename(temp, output, ec);
        if (ec)
        {
            std::filesystem::remove(output, ec);
            ec.clear();
            std::filesystem::rename(temp, output, ec);
        }
        if (ec)
        {
            std::filesystem::remove(temp);
            throw std::runtime_error("Could not finalize output file");
        }
    }
    void verify_archive(const std::filesystem::path &archive) { static_cast<void>(unpack_checked(archive)); }
}
