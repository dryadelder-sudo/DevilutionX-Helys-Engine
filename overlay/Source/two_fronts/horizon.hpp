#pragma once

#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

// Design staging: no native item IDs, drop roll, or combat hooks are assigned here.
enum class HorizonVariant : uint8_t { Ordinary, Guardian, Event };
enum class HorizonVisualState : uint8_t { Standby, Block };

inline constexpr std::string_view HorizonBaseName = "Horizon";
inline constexpr std::string_view HorizonInventoryArt = "two_fronts/event_horizon/inventory.clx";
inline constexpr std::string_view HorizonFieldArt = "two_fronts/event_horizon/field.clx";
inline constexpr std::string_view HorizonRgbaFieldArt = "two_fronts/event_horizon/field.png";
inline constexpr std::string_view HorizonPalette = "two_fronts/event_horizon/palette.rgb";

struct HorizonUniqueProfile {
    std::string_view name;
    int armorPercent, flatArmor, blockBonusPercent, allAttributes, allResistPercent, flatAbsorption;
    int energyConversionPercent;
    bool indestructible, fastestHitRecovery, fastestBlock, omnidirectionalBlock, absoluteBlock;
};

constexpr HorizonUniqueProfile HorizonProfile(HorizonVariant variant)
{
    switch (variant) {
    case HorizonVariant::Guardian:
        return { "Helys Guardian Horizon", 100, 30, 25, 100, 50, 30, 25, true, true, true, true, false };
    case HorizonVariant::Event:
        return { "Helys Event Horizon", 500, 200, 100, 100, 100, 200, 100, true, true, true, true, true };
    default:
        return { HorizonBaseName, 0, 0, 0, 0, 0, 0, 0, false, false, false, false, false };
    }
}

// One asset identity regardless of tier, affix, rarity or camera. Rendering
// selects the field frame from the authoritative native block animation.
constexpr unsigned HorizonFieldFrame(HorizonVisualState state)
{
    return state == HorizonVisualState::Block ? 1U : 0U;
}

// A compact field extends with the native block animation, holds briefly,
// then retracts. No physics or combat timing is changed.
inline constexpr unsigned HorizonPoseCount = 9;
constexpr double HorizonBlockPose(bool blocking, double progress)
{
    if (!blocking || !(progress >= 0.0 && progress <= 1.0)) return 0.0;
    const double t = progress < 0.30 ? progress / 0.30 : progress > 0.65 ? (1.0 - progress) / 0.35 : 1.0;
    return t * t * (3.0 - 2.0 * t);
}
constexpr unsigned HorizonPoseFrame(double pose)
{
    return !(pose > 0.0) ? 0U : pose >= 1.0 ? HorizonPoseCount - 1 : unsigned(pose * (HorizonPoseCount - 1) + 0.5);
}

// Shared equipment attachment coordinates in actor-local tile units.
// Left is always the actor's left, independent of camera direction or tier.
struct HorizonAttachment { double forward,left,elevation; };
constexpr HorizonAttachment HorizonAttach(double pose)
{
    if(!(pose>0.))pose=0.;
    if(pose>1.)pose=1.;
    return {.08+.30*pose,.26-.16*pose,.55*(1.-pose)};
}
inline constexpr unsigned HorizonFullWidth=96,HorizonFullHeight=144;
constexpr unsigned HorizonFrameWidth(unsigned frame) {return 28+(HorizonFullWidth-28)*(frame>=HorizonPoseCount?HorizonPoseCount-1:frame)/(HorizonPoseCount-1);}
constexpr unsigned HorizonFrameHeight(unsigned frame) {return 42+(HorizonFullHeight-42)*(frame>=HorizonPoseCount?HorizonPoseCount-1:frame)/(HorizonPoseCount-1);}
constexpr double HorizonViewScale(double width,double height) {
    return width/HorizonFullWidth<height/HorizonFullHeight?width/HorizonFullWidth:height/HorizonFullHeight;
}
constexpr unsigned HorizonGuardFrame(unsigned count,double pose)
{
    return count<2?0:unsigned(HorizonPoseFrame(pose)*(count-1)/(HorizonPoseCount-1));
}

// Pure conversion arithmetic only. Caller must supply actual eligible blocked
// damage once per accepted hit, all quantities in the same fixed-point units.
// This function does not decide eligibility, damage ordering or hit acceptance.
constexpr int HorizonManaCredit(HorizonVariant variant, int blockedDamage, int missingMana)
{
    if (blockedDamage <= 0 || missingMana <= 0)
        return 0;
    const auto credit = static_cast<int64_t>(blockedDamage) * HorizonProfile(variant).energyConversionPercent / 100;
    return credit < missingMana ? static_cast<int>(credit) : missingMana;
}

} // namespace devilution::two_fronts
