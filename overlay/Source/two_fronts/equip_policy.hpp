#pragma once

#include <cstdint>
#include "two_fronts/class_registry.hpp"
#include "two_fronts/horizon.hpp"

namespace devilution::two_fronts {

// Design-domain identifiers, not serialized/native HeroClass values.
// Map explicitly at the future native equip integration boundary.
enum class EquipClass : uint8_t { Warrior, Rogue, Sorcerer, Barbarian, Monk, Bard, Marine };
enum class EquipKind : uint8_t { Empty, NativeOther, NativeShield, Horizon, Pistol, Sniper, Gatling };
enum class EquipRarity : uint8_t { Ordinary, Enchanted, Tamed, Godlike };
struct EquipItem {
    EquipKind kind;
    EquipRarity rarity = EquipRarity::Ordinary;
};

constexpr bool IsFirearm(EquipKind kind)
{
    return kind == EquipKind::Pistol || kind == EquipKind::Sniper || kind == EquipKind::Gatling;
}
constexpr bool IsHeavyFirearm(EquipKind kind)
{
    return kind == EquipKind::Sniper || kind == EquipKind::Gatling;
}
constexpr bool IsShield(EquipKind kind)
{
    return kind == EquipKind::Horizon || kind == EquipKind::NativeShield;
}
constexpr bool IsGodlike(EquipItem item)
{
    return item.rarity == EquipRarity::Godlike &&
        (IsFirearm(item.kind) || item.kind == EquipKind::Horizon);
}

// Class allowance only: native validity, attributes, SP-only firearm guard,
// and item identity still belong to the native integration.
constexpr bool HelysClassAllows(EquipClass cls, EquipItem item)
{
    if (!IsFirearm(item.kind) && item.kind != EquipKind::Horizon)
        return true;
    if (IsGodlike(item) || cls == EquipClass::Marine)
        return true;
    switch (cls) {
    case EquipClass::Warrior:
        return item.kind == EquipKind::Pistol || item.kind == EquipKind::Horizon;
    case EquipClass::Rogue:
        return item.kind == EquipKind::Sniper;
    case EquipClass::Sorcerer:
        return item.kind == EquipKind::Gatling;
    case EquipClass::Barbarian:
        return item.kind == EquipKind::Pistol || item.kind == EquipKind::Gatling;
    case EquipClass::Monk:
        return item.kind == EquipKind::Gatling || item.kind == EquipKind::Sniper;
    case EquipClass::Bard:
        return item.kind == EquipKind::Pistol || item.kind == EquipKind::Sniper;
    default:
        return false;
    }
}

enum class PairPolicy : uint8_t { NativeRules, Reject, HelysOverride };

// Pure approved target policy, not a feature enable. Mixed native melee/
// firearm pairs defer to native decisions; no unrelated equipment changes.
constexpr PairPolicy HelysPairPolicy(EquipClass cls, EquipItem left, EquipItem right,
    int dexterity = 0, int vitality = 0)
{
    if (!HelysClassAllows(cls, left) || !HelysClassAllows(cls, right))
        return PairPolicy::Reject;
    if (IsFirearm(left.kind) && IsFirearm(right.kind)) {
        // Both must be Godlike to bypass pair compatibility; ordinary Marine
        // dual-wield talents remain a future, independently gated feature.
        if (IsGodlike(left) && IsGodlike(right))
            return PairPolicy::HelysOverride;
        return PairPolicy::Reject;
    }
    const bool firearmAndShield =
        (IsFirearm(left.kind) && IsShield(right.kind)) ||
        (IsShield(left.kind) && IsFirearm(right.kind));
    if (!firearmAndShield)
        return PairPolicy::NativeRules;
    if (IsGodlike(left) || IsGodlike(right))
        return PairPolicy::HelysOverride;
    const auto firearm = IsFirearm(left.kind) ? left.kind : right.kind;
    if (!IsHeavyFirearm(firearm))
        return PairPolicy::NativeRules;
    return cls == EquipClass::Marine && MarineHeavyShieldTalent(dexterity, vitality)
        ? PairPolicy::HelysOverride : PairPolicy::Reject;
}

constexpr bool HelysMixedGunPair(EquipItem left, EquipItem right)
{
    return IsFirearm(left.kind) && IsFirearm(right.kind) && left.kind != right.kind;
}

// No shared camera zoom in a mixed family dual loadout. Same-family sniper
// zoom is not disabled by this rule.
constexpr bool HelysAllowsSniperZoom(EquipItem left, EquipItem right)
{
    return (left.kind == EquipKind::Sniper || right.kind == EquipKind::Sniper)
        && !HelysMixedGunPair(left, right);
}

// Event Horizon grants only a damage-bonus exception to the native
// Barbarian shield check. Staff/bow exclusions remain; AC penalty is separate.
constexpr bool BarbarianVitalityBonus(bool holdingShield, bool holdingStaff,
    bool holdingBow, bool usableEventHorizon)
{
    return !holdingStaff && !holdingBow && (!holdingShield || usableEventHorizon);
}

inline constexpr unsigned HorizonTierCount = 3;

} // namespace devilution::two_fronts
