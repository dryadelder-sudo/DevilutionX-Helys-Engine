#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace devilution::first_person {
// Generic sampler policy adapted from Kayo-b/DevilutionX1p, Source/fp/
// fp_dungeon.hpp (CleanBayer) and fp_dungeon.cpp (PrepareSampler), SUL 1.0.
// Helys packs square mip levels in an indexed, vertically stacked atlas.
constexpr int KayoMipBase = 256, KayoMipHeight = 508, KayoMipMax = 6;
constexpr uint32_t KayoFilteredFlag = 32768U;
constexpr std::array<std::array<uint8_t,4>,4> KayoBayer {{{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}}};
inline int KayoMipLevel(double footprint)
{
    if (!(footprint >= 1.5)) return 0;
    if (!std::isfinite(footprint) || footprint >= 48.) return KayoMipMax;
    return std::min(int(std::log2(footprint / 1.5)) + 1, KayoMipMax);
}
inline int KayoMipOffset(int level) { return 2*KayoMipBase - (2*KayoMipBase >> level); }
inline uint8_t SampleKayoMip(const uint8_t* pixels,double u,double v,double footprint,int x,int y)
{
    const int level=KayoMipLevel(footprint), size=KayoMipBase>>level;
    double tu=u*size,tv=v*size;
    if(footprint<1.) {
        tu+=(KayoBayer[(y+1)&3][(x+2)&3]+.5)/16.-.5;
        tv+=(KayoBayer[(y+3)&3][(x+1)&3]+.5)/16.-.5;
    }
    const auto texel=[&](double value){return int(std::clamp(std::floor(value),0.,double(size-1)));};
    return pixels[(KayoMipOffset(level)+texel(tv))*KayoMipBase+texel(tu)];
}
} // namespace devilution::first_person
