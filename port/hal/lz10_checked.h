#pragma once

#include <cstddef>
#include <cstdint>

namespace pc_fs {
// Decode a type-0x10 stream into an already allocated buffer. Reject truncated
// input and references before the start of the output. Padding is permitted.
inline bool walk_lz10(const std::uint8_t *src, std::size_t src_size,
                      std::uint8_t *dst, std::size_t dst_size)
{
    if (!src || src_size < 4 || src[0] != 0x10) return false;
    const std::size_t size = std::size_t(src[1]) |
        (std::size_t(src[2]) << 8) | (std::size_t(src[3]) << 16);
    if (!size || size != dst_size) return false;
    std::size_t in = 4, out = 0;
    while (out < size) {
        if (in == src_size) return false;
        const unsigned flags = src[in++];
        for (unsigned mask = 0x80; mask && out < size; mask >>= 1) {
            if (flags & mask) {
                if (src_size - in < 2) return false;
                const unsigned length = (src[in] >> 4) + 3;
                const unsigned distance = ((src[in] & 15) << 8 | src[in + 1]) + 1;
                in += 2;
                if (distance > out) return false;
                const std::size_t count = length < size - out ? length : size - out;
                if (dst) {
                    for (std::size_t i = 0; i < count; ++i, ++out)
                        dst[out] = dst[out - distance];
                } else out += count;
            } else {
                if (in == src_size) return false;
                if (dst) dst[out] = src[in];
                ++out;
                ++in;
            }
        }
    }
    return true;
}

inline bool validate_lz10(const std::uint8_t *src, std::size_t src_size,
                          std::size_t decoded_size)
{
    return walk_lz10(src, src_size, nullptr, decoded_size);
}

inline bool decode_lz10(const std::uint8_t *src, std::size_t src_size,
                        std::uint8_t *dst, std::size_t dst_size)
{
    return dst && walk_lz10(src, src_size, dst, dst_size);
}
}
