#pragma once
#include <algorithm>
#include <array>
#include <string_view>
#include "two_fronts/sono_laser.hpp"
namespace devilution::two_fronts {
inline constexpr int HelysUniqueMappingBase=21000;
enum class UniqueSeries : uint8_t { None, SuperRare, Standard };
struct UniqueStats { int damage, flat, hit, steal, regenPercent, element, cooldown; };
constexpr UniqueStats UniqueProfile(UniqueSeries series) {
    return series==UniqueSeries::SuperRare?UniqueStats{500,200,200,50,600,100,80}:
        series==UniqueSeries::Standard?UniqueStats{100,30,50,5,125,10,30}:UniqueStats{0,0,0,0,100,0,0};
}
constexpr UniqueSeries UniqueDropSeries(unsigned roll) {
    return roll==0?UniqueSeries::SuperRare:roll<=500?UniqueSeries::Standard:UniqueSeries::None;
}
constexpr unsigned UniqueDamageMultiplier(bool devastation) { return devastation?6:2; }
inline constexpr std::array<std::string_view,WeaponCount> HelysStandardNames{
    "Prism Edge","Daybreak","Radiant Storm","Iron Oath","Long Watch","Steel Tempest",
    "Ember Core","Nova Lance","Furnace","Pulse Fang","Harmonic Lance","Thunder Coil",
    "Graviton","Deep Horizon","Mass Driver"};
inline constexpr unsigned HelysUniqueDropDenominator=10000;
inline constexpr int HelysUniqueDamagePercent=500,HelysUniqueFlatDamage=200,HelysUniqueToHit=200;
inline constexpr unsigned HelysUniqueStealPercent=50,HelysUniqueRegenMultiplier=6;
inline constexpr int HelysUniqueAllStats=100,HelysUniqueElementDamage=100;
inline constexpr std::array<std::string_view,WeaponCount> HelysUniqueNames{
    "Photon Fang","Lightbreaker","Solar Fury","Blood Debt","Final Verdict","Iron Reaper",
    "Coreburn","Starpiercer","Meltdown","Echo Fang","Silence","Cataclysm","Event Horizon","Nullpoint","Singularity"};
constexpr int HelysUniqueMapping(StarterItem id, UniqueSeries series=UniqueSeries::SuperRare)
{
    return static_cast<unsigned>(id)<WeaponCount?HelysUniqueMappingBase+static_cast<int>(id)+(series==UniqueSeries::Standard?WeaponCount:0):-1;
}
constexpr bool IsHelysUniqueMapping(int id)
{
    return id>=HelysUniqueMappingBase&&id<HelysUniqueMappingBase+2*int(WeaponCount);
}
// Full 32-bit RNG with rejection sampling avoids native high-15-bit modulo bias.
template<class Next> unsigned HelysUniqueRandomBelow(unsigned bound,Next next)
{
    if(bound==0)return 0;
    const uint32_t threshold=(uint32_t(0)-bound)%bound;
    uint32_t value;
    do {value=next();} while(value<threshold);
    return value%bound;
}
constexpr bool HelysUniqueDropRoll(unsigned roll) { return roll==0; }
constexpr int HelysUniqueHitChance(int toHit) { return std::clamp(toHit,5,95); }
} // namespace devilution::two_fronts
