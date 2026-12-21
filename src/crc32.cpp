#include "archiver/crc32.hpp"
#include <array>
namespace siesta
{
    std::uint32_t crc32(const std::uint8_t *data, std::size_t size, std::uint32_t state)
    {
        static const auto table = []
        {
            std::uint32_t t[256]{};
            for (std::uint32_t i = 0; i < 256; ++i)
            {
                auto c = i;
                for (int j = 0; j < 8; ++j)
                    c = (c >> 1) ^ ((c & 1) ? 0xEDB88320u : 0);
                t[i] = c;
            }
            std::array<std::uint32_t, 256> a{};
            for (int i = 0; i < 256; ++i)
                a[i] = t[i];
            return a;
        }();

        for (std::size_t i = 0; i < size; ++i)
            state = table[(state ^ data[i]) & 0xFFu] ^ (state >> 8);

        return state;
    }
}
