#pragma once
#include "two_fronts/resonance.hpp"
namespace devilution::two_fronts {
enum class DefenseKind:int { None=-1, Ion, Gravity, Eternal, Guardian, Absolute };
struct DefenseProfile {
    int acPercent,flatAc,attributes,resists,absorb,maxPoolBonus,regenBonus,reduction,ignore,reflect,adaptiveStep,adaptiveCap,emergencyRestore,cooldownMs;
    bool armor,absolute;
};
constexpr DefenseProfile DefenseStats(DefenseKind kind) {
    switch(kind) {
    case DefenseKind::Ion: case DefenseKind::Gravity: return {100,30,100,50,0,25,25,0,0,0,5,100,50,60000,true,false};
    case DefenseKind::Eternal: return {500,200,100,100,0,500,500,0,0,0,10,500,100,0,true,true};
    case DefenseKind::Guardian: return {100,0,100,50,30,0,25,30,15,50,0,0,0,0,false,false};
    case DefenseKind::Absolute: return {500,0,100,100,200,0,500,95,95,500,0,0,0,0,false,true};
    default:return {};
    }
}
constexpr bool IsGodlikeDefense(DefenseKind kind) { return kind==DefenseKind::Eternal||kind==DefenseKind::Absolute; }
constexpr int DamageAfterAegis(int damage,DefenseKind kind,unsigned rings) {
    const auto p=DefenseStats(kind);
    return static_cast<int>(int64_t(std::max(0,damage)) * (100-std::clamp(ResonanceScale(p.reduction,rings),0,100))/100);
}
constexpr int AdaptiveAfterHit(int current,DefenseKind kind,unsigned rings) {
    auto p=DefenseStats(kind);
    return std::min(ResonanceScale(p.adaptiveCap,rings),current+ResonanceScale(p.adaptiveStep,rings));
}
}
