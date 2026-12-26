#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace devilution::two_fronts {

// Native class ID 6; existing class IDs 0–5 stay unchanged. The Marine is
// a single-player class; multiplayer retains the original six classes.
enum class ClassId : uint8_t {
	PsionicMarine = 6,
};

enum class InnateSkill : uint8_t {
	Repair,
	Healing,
	ManaShield,
	Teleport,
	Telekinesis,
	TownPortal,
	TrapDisarm,
	StaffRecharge,
};

struct InnateDefinition {
	InnateSkill skill;
	uint8_t effectiveSpellLevel; // zero denotes a non-leveled utility skill
};

struct ClassDefinition {
	ClassId id;
	std::string_view name;
	std::array<InnateDefinition, 8> innates;
};

// Base attributes are uniform; use the native 5 points per level to stay
// within the existing uint8_t packed-save field (245 points at level 50).
inline constexpr uint8_t MarineStartAttribute = 30;
inline constexpr uint8_t MarineMaxAttribute = 250;
inline constexpr uint8_t MarinePointsPerLevel = 5;
inline constexpr uint8_t MarineMaxLevel = 50;
inline constexpr uint8_t MarineMaxUnspent = 255;
inline constexpr uint8_t MarineBlockBonus = 30; // native Warrior block bonus
inline constexpr bool MarineInnateFastRecovery = false;

inline constexpr std::array<ClassDefinition, 1> Classes { {
	{ ClassId::PsionicMarine, "Psionic Marine", { {
		{ InnateSkill::Repair, 0 },
		{ InnateSkill::Healing, 15 },
		{ InnateSkill::ManaShield, 15 },
		{ InnateSkill::Teleport, 15 },
		{ InnateSkill::Telekinesis, 15 },
		{ InnateSkill::TownPortal, 15 },
		{ InnateSkill::TrapDisarm, 0 },
		{ InnateSkill::StaffRecharge, 0 },
	} } },
} };

constexpr const ClassDefinition *FindClass(uint8_t serializedId)
{
	for (const auto &definition : Classes) {
		if (static_cast<uint8_t>(definition.id) == serializedId)
			return &definition;
	}
	return nullptr;
}

constexpr const InnateDefinition *FindInnate(uint8_t serializedId, InnateSkill skill)
{
	const auto *definition = FindClass(serializedId);
	if (definition == nullptr)
		return nullptr;
	for (const auto &innate : definition->innates) {
		if (innate.skill == skill)
			return &innate;
	}
	return nullptr;
}

template <typename SpellId>
constexpr SpellId NativeSpell(InnateSkill skill)
{
	switch (skill) {
	case InnateSkill::Repair:
		return SpellId::ItemRepair;
	case InnateSkill::Healing:
		return SpellId::Healing;
	case InnateSkill::ManaShield:
		return SpellId::ManaShield;
	case InnateSkill::Teleport:
		return SpellId::Teleport;
	case InnateSkill::Telekinesis:
		return SpellId::Telekinesis;
	case InnateSkill::TownPortal:
		return SpellId::TownPortal;
	case InnateSkill::TrapDisarm:
		return SpellId::TrapDisarm;
	case InnateSkill::StaffRecharge:
		return SpellId::StaffRecharge;
	}
	return SpellId::Null;
}

} // namespace devilution::two_fronts
