#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace devilution::fp {
// The render-only pool rim is inset into its own tile. All endpoints stay
// exactly on the native cell corners so neighbouring cells weld without
// sharing mutable state or changing any collision/trigger ownership.
struct HelysShorePoint { float along,inset; };
inline std::array<HelysShorePoint,5> HelysShoreProfile(int x,int y,unsigned edge)
{
    uint32_t seed=uint32_t(x)*73856093U ^ uint32_t(y)*19349663U ^ edge*83492791U;
    std::array<HelysShorePoint,5> points{{{0,0},{.25f,0},{.5f,0},{.75f,0},{1,0}}};
    for(std::size_t i=1;i<4;++i) {
        seed^=seed>>16;seed*=0x7feb352dU;seed^=seed>>15;seed*=0x846ca68bU;seed^=seed>>16;
        points[i].inset=.045f+float(seed&255U)*(.105f/255.f);
    }
    return points;
}
} // namespace devilution::fp
