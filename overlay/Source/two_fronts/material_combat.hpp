#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
namespace devilution::two_fronts {
using RgbaPixel=std::array<uint8_t,4>;
constexpr RgbaPixel EnergyMaterial(RgbaPixel p,bool gold)
{
    if(!p[3])return {};
    const int high=std::max(p[1],p[2]);
    const bool energy=high-int(p[0])>=22&&std::min(p[1],p[2])>=30;
    if(!energy)return p;
    if(gold) {
        p[0]=uint8_t(high);
        p[1]=uint8_t((high*78+50)/100);
        p[2]=uint8_t((high*22+50)/100);
    }
    return p;
}
constexpr int64_t ActualHitLoss(int64_t before,int64_t after)
{
    return std::max<int64_t>(0,std::max<int64_t>(0,before)-std::max<int64_t>(0,after));
}
constexpr int LeechCredit(int64_t loss,int percent,int current,int maximum)
{
    const int64_t missing=std::max<int64_t>(0,int64_t(maximum)-current);
    return int(std::min(missing,std::max<int64_t>(0,loss)*std::clamp(percent,0,100)/100));
}
}
