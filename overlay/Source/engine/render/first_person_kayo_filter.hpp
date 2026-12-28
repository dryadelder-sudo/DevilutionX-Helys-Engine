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
inline bool IsKayoMipAtlas(int base,int height)
{
    return base>=4&&base<=KayoMipBase&&(base&(base-1))==0&&height==2*base-4;
}
inline int KayoMipLevel(double footprint,int base=KayoMipBase)
{
    int maxLevel=0;for(int n=base;n>4;n>>=1)++maxLevel;
    if (!(footprint >= 1.5)) return 0;
    if (!std::isfinite(footprint) || footprint >= .75*(1<<maxLevel)) return maxLevel;
    return std::min(int(std::log2(footprint / 1.5)) + 1,maxLevel);
}
inline int KayoMipOffset(int level,int base=KayoMipBase) { return 2*base - (2*base >> level); }
inline uint8_t SampleKayoMip(const uint8_t* pixels,double u,double v,double footprint,int x,int y,int base=KayoMipBase,bool repeat=false)
{
    const int level=KayoMipLevel(footprint,base), size=base>>level;
    if(repeat){u-=std::floor(u);v-=std::floor(v);}
    double tu=u*size,tv=v*size;
    if(footprint<1.) {
        tu+=(KayoBayer[(y+1)&3][(x+2)&3]+.5)/16.-.5;
        tv+=(KayoBayer[(y+3)&3][(x+1)&3]+.5)/16.-.5;
    }
    const auto texel=[&](double value){
        if(repeat){const int t=int(std::floor(value));return (t%size+size)%size;}
        return int(std::clamp(std::floor(value),0.,double(size-1)));
    };
    return pixels[(KayoMipOffset(level,base)+texel(tv))*base+texel(tu)];
}
} // namespace devilution::first_person
