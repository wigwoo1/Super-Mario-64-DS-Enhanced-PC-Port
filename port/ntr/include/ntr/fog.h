#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ntr {
// Evaluate the DS fog density table in 15-bit depth units. The caller supplies
// the depth stored by the rasterizer, in the selected Z or W buffer units.
inline float fog_density(float depth, uint16_t offset, unsigned shift,
                         const uint8_t table[32]) {
    const auto density = [&](unsigned i) -> float {
        const unsigned v = table[i] & 127u;
        return static_cast<float>(v == 127 ? 128 : v);
    };
    const unsigned step = 0x400u >> std::min(shift, 15u);
    const float relative = depth - float(offset & 0x7fffu);
    if (!step) return relative <= 0 ? density(0) : density(31);
    const float position = relative / float(step) - 1.0f;
    if (position <= 0) return density(0);
    if (position >= 31) return density(31);
    const unsigned index = static_cast<unsigned>(position);
    const float fraction = position - float(index);
    return density(index) + fraction * (density(index + 1) - density(index));
}

// Blend an opaque ARGB color with the DS fog color using the 0..128 density.
inline uint32_t fog_rgb(uint32_t color, uint32_t target, float density) {
    uint32_t result=color & 0xff000000u;
    for(unsigned shift=0;shift<=16;shift+=8) {
        const float channel=(((target>>shift)&255u)*density+
            ((color>>shift)&255u)*(128.0f-density))/128.0f;
        result|=static_cast<uint32_t>(channel+0.5f)<<shift;
    }
    return result;
}
}
