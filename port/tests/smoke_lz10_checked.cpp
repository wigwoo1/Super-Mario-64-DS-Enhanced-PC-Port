#include "../hal/lz10_checked.h"
#include <array>
#include <cstring>

int main()
{
    // Two literals followed by an overlapping six-byte copy at distance two.
    constexpr std::uint8_t stream[] = {0x10, 8, 0, 0, 0x20, 'A', 'B', 0x30, 1};
    std::array<std::uint8_t, 10> output{};
    output.front() = 0x55;
    output.back() = 0xaa;
    if (!pc_fs::decode_lz10(stream, sizeof stream, output.data()+1, 8) ||
        std::memcmp(output.data()+1, "ABABABAB", 8) ||
        output.front() != 0x55 || output.back() != 0xaa) return 1;
    for (std::size_t n = 0; n < sizeof stream; ++n)
        if (pc_fs::decode_lz10(stream, n, output.data()+1, 8)) return 2;
    if (pc_fs::decode_lz10(stream, sizeof stream, output.data()+1, 7)) return 3;
    if (!pc_fs::validate_lz10(stream, sizeof stream, 8)) return 6;
    for (std::size_t n = 0; n < sizeof stream; ++n)
        if (pc_fs::validate_lz10(stream, n, 8)) return 7;
    constexpr std::uint8_t bad_ref[] = {0x10, 3, 0, 0, 0x80, 0, 0};
    if (pc_fs::decode_lz10(bad_ref, sizeof bad_ref, output.data()+1, 3)) return 4;
    if (pc_fs::validate_lz10(bad_ref, sizeof bad_ref, 3)) return 8;
    constexpr std::uint8_t literal[] = {0x10, 1, 0, 0, 0, 'Z', 0, 0};
    if (!pc_fs::decode_lz10(literal, sizeof literal, output.data()+1, 1) ||
        output[1] != 'Z') return 5;
    return 0;
}
