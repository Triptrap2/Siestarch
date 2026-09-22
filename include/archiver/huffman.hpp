#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace siesta
{
    using Frequencies = std::array<std::uint64_t, 256>;
    struct Code
    {
        std::uint64_t bits{};
        std::uint8_t length{};
    };
    std::array<Code, 256> make_codes(const Frequencies &frequencies);
    std::vector<std::uint8_t> encode(const std::vector<std::uint8_t> &input, const std::array<Code, 256> &codes, std::uint64_t &bit_count);
    std::vector<std::uint8_t> decode(const std::vector<std::uint8_t> &packed, std::uint64_t bit_count, const Frequencies &frequencies, std::uint64_t expected_size);
}
