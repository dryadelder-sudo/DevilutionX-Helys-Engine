#pragma once

#include <cstdint>
#include <array>
#include <algorithm>
#include <cmath>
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
// Original articulated Helys guard gauntlet. Body art is not altered:
// the mechanical sleeve replaces the block presentation as a separate layer.
// Dimensions are actor-local tile units; wrist is the actual field center.
struct HorizonGuardPoint {
    double forward,left,z;
    constexpr HorizonGuardPoint operator+(HorizonGuardPoint b) const {return {forward+b.forward,left+b.left,z+b.z};}
    constexpr HorizonGuardPoint operator-(HorizonGuardPoint b) const {return {forward-b.forward,left-b.left,z-b.z};}
    constexpr HorizonGuardPoint operator*(double n) const {return {forward*n,left*n,z*n};}
};
constexpr double HorizonGuardPhase(double pose) {
    return double(HorizonPoseFrame(pose))/(HorizonPoseCount-1);
}
struct HorizonGuardJoints {HorizonGuardPoint shoulder,elbow,wrist;double radius;};
inline HorizonGuardJoints HorizonGuardRig(double pose,double bodyHeight,double fieldHeight)
{
    pose=HorizonGuardPhase(pose);
    bodyHeight=std::clamp(bodyHeight,.75,3.);
    const auto anchor=HorizonAttach(pose);
    const double r=std::clamp(bodyHeight*.065,.055,.14);
    return {{-.035,.22,bodyHeight*.72},
        {-.10+.26*pose,.34-.13*pose,bodyHeight*(.54+.10*pose)},
        {anchor.forward,anchor.left,anchor.elevation+fieldHeight*.5},r};
}
struct HorizonGuardFace {std::array<HorizonGuardPoint,3> points;unsigned material;};
// Native global palette ramps (gray, blue, gold); no source art needed.
constexpr uint8_t HorizonGuardColor(unsigned face,bool gold) {
    return face==4?(gold?194:178):face==0?252:face==1?248:face==2?244:241;
}
inline HorizonGuardPoint HorizonGuardCross(HorizonGuardPoint a,HorizonGuardPoint b) {
    return {a.left*b.z-a.z*b.left,a.z*b.forward-a.forward*b.z,a.forward*b.left-a.left*b.forward};
}
inline HorizonGuardPoint HorizonGuardUnit(HorizonGuardPoint a) {
    const double n=std::sqrt(a.forward*a.forward+a.left*a.left+a.z*a.z);
    return n>1e-8?a*(1./n):HorizonGuardPoint{1,0,0};
}
// Six-sided alloy segments, knuckle and emitter cuff. Explicit caps and
// alternating facets create an original readable mechanical silhouette.
template<class Submit>
inline void EmitHorizonGuard(const HorizonGuardJoints& rig,Submit&& submit)
{
    const auto segment=[&](HorizonGuardPoint a,HorizonGuardPoint b,double ra,double rb,unsigned accent) {
        const auto axis=HorizonGuardUnit(b-a);
        const auto u=HorizonGuardUnit(HorizonGuardCross(axis,std::abs(axis.z)<.9?HorizonGuardPoint{0,0,1}:HorizonGuardPoint{0,1,0}));
        const auto v=HorizonGuardCross(axis,u);
        std::array<HorizonGuardPoint,6> from{},to{};
        for(unsigned i=0;i<6;++i) {
            const double angle=double(i)*3.14159265358979323846/3.;
            const auto normal=u*std::cos(angle)+v*std::sin(angle);
            from[i]=a+normal*ra;to[i]=b+normal*rb;
        }
        for(unsigned i=0;i<6;++i) {
            const auto n=(i+1)%6;const unsigned m=accent?accent:1+i%3;
            submit(HorizonGuardFace{{from[i],to[i],to[n]},m});
            submit(HorizonGuardFace{{from[i],to[n],from[n]},m});
            submit(HorizonGuardFace{{a,from[n],from[i]},0});
            submit(HorizonGuardFace{{b,to[i],to[n]},0});
        }
    };
    const auto upper=rig.elbow-rig.shoulder;
    const auto lower=rig.wrist-rig.elbow;
    segment(rig.shoulder,rig.elbow,rig.radius*1.2,rig.radius*.88,0);
    segment(rig.elbow-upper*.10,rig.elbow+lower*.12,rig.radius,rig.radius,2);
    segment(rig.elbow,rig.wrist,rig.radius*.92,rig.radius*.67,0);
    segment(rig.wrist-lower*.20,rig.wrist+lower*.04,rig.radius*1.08,rig.radius*.96,4);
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
