#pragma once
#include <algorithm>
#include <cstdint>
#include <limits>
namespace devilution::two_fronts {
constexpr int ResonanceFactor(unsigned count) { return 100+50*std::min(count,2u); }
constexpr int ResonanceScale(int value,unsigned count) {
    return static_cast<int>(std::clamp<int64_t>(int64_t(value)*ResonanceFactor(count)/100,std::numeric_limits<int>::min(),std::numeric_limits<int>::max()));
}
constexpr int ResonanceChance(int percent,unsigned count) {
    return static_cast<int>(std::clamp<int64_t>(int64_t(percent)*ResonanceFactor(count),0,10000));
}
constexpr int ResonanceCooldown(int reduction,unsigned count) { return std::clamp(ResonanceScale(reduction,count),0,95); }
constexpr int ResonanceMultiplier(int multiplier,unsigned count) { return 1+ResonanceScale(multiplier-1,count); }
constexpr int64_t ResonanceCredit(int64_t damage,int percent,unsigned count) {
    damage=std::max<int64_t>(0,damage);
    const int chance=ResonanceChance(percent,count);
    return damage/10000*chance+(damage%10000)*chance/10000;
}
}
