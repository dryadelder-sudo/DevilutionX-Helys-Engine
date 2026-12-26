#include "two_fronts/class_registry.hpp"

using namespace devilution::two_fronts;

enum class TestSpell {
	Null = 0, ItemRepair = 27, Healing = 2, ManaShield = 12,
	Teleport = 24, Telekinesis = 34, TownPortal = 7, TrapDisarm = 29, StaffRecharge = 28,
};

constexpr bool ValidateRegistry()
{
	for (unsigned id = 0; id <= 255; ++id) {
		const auto *definition = FindClass(static_cast<uint8_t>(id));
		if ((definition != nullptr) != (id == 6))
			return false;
	}
	const auto *definition = FindClass(6);
	if (definition->name != "Psionic Marine" || definition->innates.size() != 8)
		return false;
	for (unsigned i = 0; i < definition->innates.size(); ++i) {
		const auto &innate = definition->innates[i];
		if (FindInnate(6, innate.skill) != &innate)
			return false;
		const bool leveled = innate.skill == InnateSkill::Healing || innate.skill == InnateSkill::ManaShield
		    || innate.skill == InnateSkill::Teleport || innate.skill == InnateSkill::Telekinesis
		    || innate.skill == InnateSkill::TownPortal;
		if (innate.effectiveSpellLevel != (leveled ? 15 : 0))
			return false;
		for (unsigned j = i + 1; j < definition->innates.size(); ++j)
			if (innate.skill == definition->innates[j].skill)
				return false;
	}
	return true;
}

static_assert(ValidateRegistry());
static_assert(MarineStartAttribute == 30 && MarineMaxAttribute == 250);
constexpr bool ValidateProgression()
{
    int base = MarineStartAttribute;
    for (int level = 2; level <= MarineMaxLevel; ++level) {
        const int gain = MarineAttributeGain(level, base);
        if (gain != 3 && gain != 4) return false;
        base += gain;
    }
    return base == 200;
}
static_assert(ValidateProgression());
static_assert(MarineAttributeGain(50, 30) == 170);
static_assert(MarineAttributeGain(50, 230) == 4);
static_assert(!MarineHeavyShieldTalent(199, 200));
static_assert(!MarineHeavyShieldTalent(200, 199));
static_assert(MarineHeavyShieldTalent(200, 200));
static_assert(MarineMaxUnspent == 255);
static_assert(MarineBlockBonus == 30 && !MarineInnateFastRecovery);
static_assert(FindInnate(0, InnateSkill::Repair) == nullptr);
static_assert(FindInnate(6, static_cast<InnateSkill>(255)) == nullptr);
static_assert(NativeSpell<TestSpell>(InnateSkill::Repair) == TestSpell::ItemRepair);
static_assert(NativeSpell<TestSpell>(InnateSkill::Healing) == TestSpell::Healing);
static_assert(NativeSpell<TestSpell>(InnateSkill::ManaShield) == TestSpell::ManaShield);
static_assert(NativeSpell<TestSpell>(InnateSkill::Teleport) == TestSpell::Teleport);
static_assert(NativeSpell<TestSpell>(InnateSkill::Telekinesis) == TestSpell::Telekinesis);
static_assert(NativeSpell<TestSpell>(InnateSkill::TownPortal) == TestSpell::TownPortal);
static_assert(NativeSpell<TestSpell>(InnateSkill::TrapDisarm) == TestSpell::TrapDisarm);
static_assert(NativeSpell<TestSpell>(InnateSkill::StaffRecharge) == TestSpell::StaffRecharge);
static_assert(NativeSpell<TestSpell>(static_cast<InnateSkill>(255)) == TestSpell::Null);

int main()
{
	return ValidateRegistry() ? 0 : 1;
}
