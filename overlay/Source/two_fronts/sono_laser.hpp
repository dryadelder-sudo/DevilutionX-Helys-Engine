#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

enum class StarterItem : uint8_t {
    Pistol, Sniper, Gatling, ConventionalPistol, ConventionalSniper, ConventionalGatling, PlasmaPistol, PlasmaSniper, PlasmaGatling, ResonancePistol, ResonanceSniper, ResonanceGatling, GravityPistol, GravitySniper, GravityGatling, WarriorBuckler
};
inline constexpr unsigned WeaponCount = 15;
constexpr unsigned Family(StarterItem item) { return static_cast<unsigned>(item) % 3; }
constexpr bool IsGatling(StarterItem item) { return static_cast<unsigned>(item) < WeaponCount && Family(item) == 2; }
constexpr bool IsSniper(StarterItem item) { return static_cast<unsigned>(item) < WeaponCount && Family(item) == 1; }
constexpr int ProjectileTier(StarterItem item) {
    const unsigned i = static_cast<unsigned>(item);
    return i < 3 ? 0 : i < 6 ? -1 : int(i / 3) - 1;
}
// Stable item IDs use Laser first; audio assets use conventional first.
constexpr unsigned AudioTier(StarterItem item) {
    const unsigned i=static_cast<unsigned>(item)/3;
    return i==0?1:i==1?0:i;
}
inline constexpr std::array<StarterItem, 16> MarineStartingInventory {
    StarterItem::WarriorBuckler, StarterItem::Pistol, StarterItem::Sniper, StarterItem::Gatling, StarterItem::ConventionalPistol, StarterItem::ConventionalSniper, StarterItem::ConventionalGatling, StarterItem::PlasmaPistol, StarterItem::PlasmaSniper, StarterItem::PlasmaGatling, StarterItem::ResonancePistol, StarterItem::ResonanceSniper, StarterItem::ResonanceGatling, StarterItem::GravityPistol, StarterItem::GravitySniper, StarterItem::GravityGatling
};

struct FirearmDefinition {
	StarterItem item;
	std::string_view name;
	uint16_t shotIntervalMs;
	uint8_t manaCost;
	uint16_t minDamage;
	uint16_t maxDamage;
	uint8_t maxRangeTiles; // 0 = no weapon-imposed range limit
	bool twoHanded;
};

constexpr int SniperDamage(uint16_t pistolMax)
{
	return pistolMax > 1 ? 4 * (pistolMax - 1) : 0;
}

inline constexpr std::array<FirearmDefinition, WeaponCount> SonoLaserWeapons {{
    { StarterItem::Pistol, "Sono-Laser Pistol", 500, 2, 3, 7, 12, false },
    { StarterItem::Sniper, "Sono-Laser Sniper Rifle", 1500, 10, 24, 24, 0, true },
    { StarterItem::Gatling, "Sono-Laser Gatling", 100, 1, 3, 7, 12, true },
    { StarterItem::ConventionalPistol, "Conventional Pistol", 500, 2, 1, 4, 12, false },
    { StarterItem::ConventionalSniper, "Conventional Sniper Rifle", 1500, 10, 12, 12, 0, true },
    { StarterItem::ConventionalGatling, "Conventional Gatling", 100, 1, 1, 4, 12, true },
    { StarterItem::PlasmaPistol, "Sono-Plasma Pistol", 500, 2, 5, 9, 12, false },
    { StarterItem::PlasmaSniper, "Sono-Plasma Sniper Rifle", 1500, 10, 32, 32, 0, true },
    { StarterItem::PlasmaGatling, "Sono-Plasma Gatling", 100, 1, 5, 9, 12, true },
    { StarterItem::ResonancePistol, "Sono-Resonance Pistol", 500, 2, 10, 15, 12, false },
    { StarterItem::ResonanceSniper, "Sono-Resonance Sniper Rifle", 1500, 10, 56, 56, 0, true },
    { StarterItem::ResonanceGatling, "Sono-Resonance Gatling", 100, 1, 10, 15, 12, true },
    { StarterItem::GravityPistol, "Gravity Pistol", 500, 2, 15, 20, 12, false },
    { StarterItem::GravitySniper, "Gravity Sniper Rifle", 1500, 10, 76, 76, 0, true },
    { StarterItem::GravityGatling, "Gravity Gatling", 100, 1, 15, 20, 12, true },
}};

constexpr const FirearmDefinition *FindFirearm(StarterItem item)
{
	for (const auto &weapon : SonoLaserWeapons)
		if (weapon.item == item)
			return &weapon;
	return nullptr;
}

constexpr bool InRange(const FirearmDefinition &weapon, unsigned distanceTiles, bool lineOfSight)
{
	return lineOfSight && (weapon.maxRangeTiles == 0 || distanceTiles <= weapon.maxRangeTiles);
}

// Finite and repairable new firearms. 255 is the native indestructible
// sentinel and remains valid for legacy or explicitly indestructible items.
inline constexpr unsigned FirearmBaseDurability=84;
inline constexpr int FirearmMaxRepairableDurability=250;
// Preserve native percentage affixes, reserving 255 for indestructible.
constexpr int FirearmDurabilityBonus(int currentMax, int percent)
{
    return std::max(0, std::min(percent * currentMax / 100, FirearmMaxRepairableDurability - currentMax));
}
// One expected durability point per ~20 seconds of sustained fire across
// families, not per animation, hit victim, or Gravity splash cell.
constexpr unsigned FirearmWearFrequency(StarterItem item)
{
    const auto *weapon=FindFirearm(item);
    return weapon ? (20000u+weapon->shotIntervalMs-1)/weapon->shotIntervalMs : 0;
}

// The native engine represents one mana in 64 fixed-point units.
inline constexpr int ManaUnit = 64;
inline constexpr unsigned HelysUniqueCooldownPercent=80;

// Authoritative cadence contract. Native Player advances once per simulation tick.
// The native caller must provide gameplay elapsed time (not render time),
// an actual inventory weapon, native grid distance and projectile LOS.
class FirearmClock {
public:
	bool Ready() const { return remainingMs_ <= 0; }
    bool SpunUp(StarterItem item) {
        if (!IsGatling(item)) return true;
        if (spinItem_ != item) { spinMs_ = 0; spinItem_ = item; }
        spinRequestMs_ = 150;
        return spinMs_ >= 500;
    }
    unsigned SpinMs() const { return spinMs_; }
    unsigned SpinFor(StarterItem item) const { return item==spinItem_ ? spinMs_ : 0; }
	// Native callers may advance time once independently of attack requests.
	// Keep sub-tick carry only on the tick a cooldown expires.
	void Advance(uint32_t elapsedMs)
	{
		if (spinRequestMs_ > 0) {
            spinMs_ = std::min(500U, spinMs_ + elapsedMs);
            spinRequestMs_ = elapsedMs >= spinRequestMs_ ? 0 : spinRequestMs_ - elapsedMs;
        } else {
            const unsigned decay = elapsedMs / 2;
            spinMs_ = decay >= spinMs_ ? 0 : spinMs_ - decay;
        }
        if (remainingMs_ <= 0) {
			remainingMs_ = 0;
			continuous_ = false;
		} else {
			remainingMs_ -= std::min<int64_t>(elapsedMs, 60000);
		}
	}

	// Returns true only for an emitted shot. The callback must return false
	// if the projectile cannot be created; rejected shots cost no mana.
	template <typename Emit>
	bool Tick(uint32_t elapsedMs, bool paused, bool trigger, StarterItem item,
	    unsigned distanceTiles, bool lineOfSight, int &mana64, Emit emit, unsigned attackSpeedTier = 0, bool helysUnique = false, unsigned uniqueCooldown = HelysUniqueCooldownPercent)
	{
		if (paused)
			return false;
		remainingMs_ -= std::min<int64_t>(elapsedMs, 60000);
		const auto *weapon = FindFirearm(item);
		// Never accumulate a backlog while idle, obstructed, or out of mana.
		if (!trigger || weapon == nullptr || !InRange(*weapon, distanceTiles, lineOfSight)
		    || mana64 < weapon->manaCost * ManaUnit) {
			remainingMs_ = std::max<int64_t>(0, remainingMs_);
			continuous_ = false;
			return false;
		}
		if (remainingMs_ > 0) {
			if (item != previousItem_)
				continuous_ = false;
			return false;
		}
		if (!emit(*weapon)) {
			remainingMs_ = 0;
			continuous_ = false;
			return false;
		}
		mana64 -= weapon->manaCost * ManaUnit;
		// Carry sub-tick timing error for uninterrupted fire. No catch-up
		// volley or cooldown reset on weapon swaps, pauses, or release.
		const int64_t interval = std::max<int64_t>(1, weapon->shotIntervalMs * (helysUnique ? 100 - std::min(uniqueCooldown,80U) : 100 - 10 * std::min(attackSpeedTier, 4U)) / 100);
		const int64_t carry = continuous_ && item == previousItem_ && helysUnique==previousUnique_ && uniqueCooldown==previousUniqueCooldown_
		    ? std::max<int64_t>(remainingMs_, helysUnique ? 1 - 4*interval : 1 - interval)
		    : 0;
		remainingMs_ = carry + interval;
		previousItem_ = item;
		previousUnique_=helysUnique;
        previousUniqueCooldown_=uniqueCooldown;
		continuous_ = true;
		return true;
	}

private:
	unsigned spinMs_ = 0, spinRequestMs_ = 0;
    StarterItem spinItem_ = StarterItem::WarriorBuckler;
    int64_t remainingMs_ = 0;
	StarterItem previousItem_ = StarterItem::WarriorBuckler;
	bool continuous_ = false;
    bool previousUnique_=false;
    unsigned previousUniqueCooldown_=HelysUniqueCooldownPercent;
};

class PsionicRegeneration {
public:
	void Tick(uint32_t elapsedMs, bool paused, uint16_t magic, int maxMana64, int &mana64, uint16_t vitality = 0, unsigned bonusMultiplier = 1, unsigned bonusPercent = 0)
	{
		if (paused)
			return;
		if (mana64 >= maxMana64) {
			remainder_ = 0;
			return;
		}
		// Magic / 25 mana per second, doubled per 50 base vitality (max x32).
		const unsigned multiplier = 1U << std::min<unsigned>(vitality / 50, 5);
		const uint64_t numerator = remainder_ + static_cast<uint64_t>(elapsedMs) * magic * ManaUnit * multiplier * (bonusPercent?std::min(bonusPercent,600U):100*std::min(bonusMultiplier,6U));
		const uint64_t gain = numerator / 2500000;
		remainder_ = numerator % 2500000;
		const uint64_t room = static_cast<uint64_t>(static_cast<int64_t>(maxMana64) - mana64);
		mana64 = static_cast<int>(static_cast<int64_t>(mana64) + std::min(gain, room));
		if (mana64 == maxMana64)
			remainder_ = 0;
	}

private:
	uint64_t remainder_ = 0;
};

} // namespace devilution::two_fronts
