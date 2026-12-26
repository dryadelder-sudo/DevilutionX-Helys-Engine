#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

enum class StarterItem : uint8_t {
	Pistol,
	Sniper,
	Gatling,
	WarriorBuckler,
};

// All four are intended for the inventory grid, not auto-equipped.
// The concrete native IDs are provided by native_items.hpp.
inline constexpr std::array<StarterItem, 4> MarineStartingInventory {
	StarterItem::Pistol, StarterItem::Sniper, StarterItem::Gatling, StarterItem::WarriorBuckler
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

inline constexpr std::array<FirearmDefinition, 3> SonoLaserWeapons { {
	{ StarterItem::Pistol, "SonoLaser Pistol", 500, 2, 1, 4, 12, false },
	{ StarterItem::Sniper, "SonoLaser Sniper Rifle", 1500, 10, SniperDamage(4), SniperDamage(4), 0, true },
	{ StarterItem::Gatling, "SonoLaser Gatling", 100, 1, 1, 4, 12, true },
} };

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

// The native engine represents one mana in 64 fixed-point units.
inline constexpr int ManaUnit = 64;

// Authoritative cadence contract. Native Player advances once per simulation tick.
// The native caller must provide gameplay elapsed time (not render time),
// an actual inventory weapon, native grid distance and projectile LOS.
class FirearmClock {
public:
	bool Ready() const { return remainingMs_ <= 0; }
	// Native callers may advance time once independently of attack requests.
	// Keep sub-tick carry only on the tick a cooldown expires.
	void Advance(uint32_t elapsedMs)
	{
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
	    unsigned distanceTiles, bool lineOfSight, int &mana64, Emit emit)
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
		const int64_t carry = continuous_ && item == previousItem_
		    ? std::max<int64_t>(remainingMs_, 1 - weapon->shotIntervalMs)
		    : 0;
		remainingMs_ = carry + weapon->shotIntervalMs;
		previousItem_ = item;
		continuous_ = true;
		return true;
	}

private:
	int64_t remainingMs_ = 0;
	StarterItem previousItem_ = StarterItem::WarriorBuckler;
	bool continuous_ = false;
};

class PsionicRegeneration {
public:
	void Tick(uint32_t elapsedMs, bool paused, uint16_t magic, int maxMana64, int &mana64)
	{
		if (paused)
			return;
		if (mana64 >= maxMana64) {
			remainder_ = 0;
			return;
		}
		// Magic / 25 mana per second, converted to fixed-point units.
		const uint64_t numerator = remainder_ + static_cast<uint64_t>(elapsedMs) * magic * ManaUnit;
		const uint64_t gain = numerator / 25000;
		remainder_ = numerator % 25000;
		const uint64_t room = static_cast<uint64_t>(static_cast<int64_t>(maxMana64) - mana64);
		mana64 = static_cast<int>(static_cast<int64_t>(mana64) + std::min(gain, room));
		if (mana64 == maxMana64)
			remainder_ = 0;
	}

private:
	uint64_t remainder_ = 0;
};

} // namespace devilution::two_fronts
