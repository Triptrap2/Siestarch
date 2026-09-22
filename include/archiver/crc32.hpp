#pragma once
#include <cstddef>
#include <cstdint>

namespace siesta
{
    std::uint32_t crc32(const std::uint8_t *data, std::size_t size, std::uint32_t state = 0xFFFFFFFFu);
}
