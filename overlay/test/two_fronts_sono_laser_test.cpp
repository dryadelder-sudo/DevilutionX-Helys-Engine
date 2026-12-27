#include "two_fronts/sono_laser.hpp"

#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <vector>

using namespace devilution::two_fronts;

#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition "\n"; std::exit(1); } } while (false)

static_assert(MarineStartingInventory.size() == 16);
static_assert(MarineStartingInventory[0] == StarterItem::WarriorBuckler);
static_assert(MarineStartingInventory[1] == StarterItem::Pistol);
static_assert(MarineStartingInventory[2] == StarterItem::Sniper);
static_assert(MarineStartingInventory[3] == StarterItem::Gatling);
static_assert(ProjectileTier(StarterItem::ConventionalPistol) == -1);
static_assert(ProjectileTier(StarterItem::GravityGatling) == 3);
static_assert(FindFirearm(StarterItem::WarriorBuckler) == nullptr);
static_assert(FindFirearm(StarterItem::Pistol)->shotIntervalMs == 500);
static_assert(FindFirearm(StarterItem::Sniper)->shotIntervalMs == 1500);
static_assert(FindFirearm(StarterItem::Gatling)->shotIntervalMs == 100);
static_assert(SniperDamage(7) == 24 && SniperDamage(20) == 76);
static_assert(FirearmBaseDurability==84 && FirearmMaxRepairableDurability==250);
static_assert(FirearmDurabilityBonus(84,26)==21 && FirearmDurabilityBonus(84,75)==63);
static_assert(FirearmDurabilityBonus(84,51)==42 && FirearmDurabilityBonus(84,100)==84);
static_assert(FirearmDurabilityBonus(84,101)==84 && FirearmDurabilityBonus(84,200)==166);
static_assert(FirearmDurabilityBonus(250,200)==0 && FirearmDurabilityBonus(255,200)==0);
static_assert(FirearmWearFrequency(StarterItem::WarriorBuckler)==0);
static_assert(!FindFirearm(StarterItem::Pistol)->twoHanded);
static_assert(FindFirearm(StarterItem::Sniper)->twoHanded && FindFirearm(StarterItem::Gatling)->twoHanded);

void CheckCadence(StarterItem item, uint32_t stepMs, unsigned expected, int expectedCost)
{
	FirearmClock clock;
	int mana = 1000 * ManaUnit;
	unsigned shots = 0;
	auto emit = [&](const FirearmDefinition &definition) {
		CHECK(definition.item == item);
		++shots;
		return true;
	};
	for (uint32_t t = 0; t < 15000; t += stepMs)
		clock.Tick(t == 0 ? 0 : stepMs, false, true, item, 12, true, mana, emit);
	CHECK(shots == expected);
	CHECK(mana == (1000 - expectedCost) * ManaUnit);
}

// Registry order is a stable save/mapping ID contract (Laser precedes Conventional).
void CheckDamageAndItemTable()
{
    constexpr std::array<int,5> mins {3,1,5,10,15};
    constexpr std::array<int,5> maxs {7,4,9,15,20};
    constexpr std::array<std::string_view,5> tiers {"Sono-Laser","Conventional","Sono-Plasma","Sono-Resonance","Gravity"};
    constexpr std::array<std::string_view,3> families {"Pistol","Sniper Rifle","Gatling"};
    std::ifstream table("assets/txtdata/items/two_fronts_sono.tsv");
    CHECK(table.good());
    std::string line;
    CHECK(bool(std::getline(table,line)));
    for(unsigned i=0;i<WeaponCount;++i) {
        const auto *weapon=FindFirearm(static_cast<StarterItem>(i));
        CHECK(weapon!=nullptr);
        const auto tier=i/3, family=i%3;
        const int lo=family==1?SniperDamage(maxs[tier]):mins[tier];
        const int hi=family==1?SniperDamage(maxs[tier]):maxs[tier];
        const std::string name=std::string(tiers[tier])+" "+std::string(families[family]);
        CHECK(weapon->minDamage==lo && weapon->maxDamage==hi && weapon->name==name);
        CHECK(bool(std::getline(table,line)));
        std::istringstream input(line);
        std::vector<std::string> cells;
        std::string cell;
        while(std::getline(input,cell,'\t'))cells.push_back(cell);
        CHECK(cells.size()==23);
        CHECK(cells[5]=="Firearm");
        CHECK(cells[7]==name && cells[11]==std::to_string(lo) && cells[12]==std::to_string(hi));
        CHECK(cells[10]==std::to_string(FirearmBaseDurability));
        const auto wear=FirearmWearFrequency(static_cast<StarterItem>(i));
        CHECK(wear==(family==0?40:family==1?14:200));
        CHECK(wear*weapon->shotIntervalMs>=20000 && wear*weapon->shotIntervalMs<21500);

    }
    CHECK(!std::getline(table,line));
}

int main()
{
    CheckDamageAndItemTable();
    FirearmClock enchanted;
    int enchantedMana=1000*ManaUnit;
    auto emitEnchanted=[](const auto &){return true;};
    CHECK(enchanted.Tick(0,false,true,StarterItem::Sniper,12,true,enchantedMana,emitEnchanted,2));
    enchanted.Advance(1199);
    CHECK(!enchanted.Ready());
    enchanted.Advance(1);
    CHECK(enchanted.Ready());
    FirearmClock spin;
    CHECK(!spin.SpunUp(StarterItem::Gatling));
    for(unsigned t=0;t<10;++t){spin.Advance(50);spin.SpunUp(StarterItem::Gatling);}
    CHECK(spin.SpunUp(StarterItem::Gatling));
    for(unsigned t=0;t<24;++t)spin.Advance(50);
    CHECK(!spin.SpunUp(StarterItem::Gatling));
    CHECK(!spin.SpunUp(StarterItem::GravityGatling));
    for (unsigned i=0;i<WeaponCount;++i) {
        const auto item=static_cast<StarterItem>(i);
        CHECK(FindFirearm(item)!=nullptr);
        CHECK(FindFirearm(item)->shotIntervalMs == (Family(item)==0?500:Family(item)==1?1500:100));
    }
	for (uint32_t step : { 50U, 33U, 25U }) {
		CheckCadence(StarterItem::Pistol, step, 30, 60);
		CheckCadence(StarterItem::Sniper, step, 10, 100);
		CheckCadence(StarterItem::Gatling, step, 150, 150);
	}

	const auto &pistol = *FindFirearm(StarterItem::Pistol);
	const auto &sniper = *FindFirearm(StarterItem::Sniper);
	const auto &gatling = *FindFirearm(StarterItem::Gatling);
	CHECK(InRange(pistol, 12, true) && !InRange(pistol, 13, true));
	CHECK(InRange(gatling, 12, true) && !InRange(gatling, 13, true));
	CHECK(InRange(sniper, 100, true));
	for (const auto &weapon : SonoLaserWeapons)
		CHECK(!InRange(weapon, 1, false));

	FirearmClock clock;
	int mana = 2 * ManaUnit;
	unsigned shots = 0;
	auto emit = [&](const FirearmDefinition &) { ++shots; return true; };
	CHECK(!clock.Tick(0, false, true, StarterItem::Pistol, 13, true, mana, emit));
	CHECK(!clock.Tick(0, false, true, StarterItem::Pistol, 12, false, mana, emit));
	CHECK(!clock.Tick(0, false, true, StarterItem::Pistol, 12, true, mana, [](const auto &) { return false; }));
	CHECK(mana == 2 * ManaUnit && shots == 0);
	CHECK(clock.Tick(0, false, true, StarterItem::Pistol, 12, true, mana, emit));
	CHECK(mana == 0 && shots == 1);
	CHECK(!clock.Tick(500, false, true, StarterItem::Pistol, 12, true, mana, emit));
	CHECK(mana == 0 && shots == 1);

	FirearmClock swaps;
	mana = 30 * ManaUnit;
	CHECK(swaps.Tick(0, false, true, StarterItem::Sniper, 40, true, mana, emit));
	CHECK(!swaps.Tick(100, false, true, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(!swaps.Tick(10000, true, true, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(!swaps.Tick(1399, false, false, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(swaps.Tick(1, false, true, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(!swaps.Tick(0, false, true, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(mana == 19 * ManaUnit);
	// A rejected projectile or idle gap cannot create a catch-up volley.
	CHECK(!swaps.Tick(10000, false, false, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(swaps.Tick(0, false, true, StarterItem::Gatling, 12, true, mana, emit));
	CHECK(!swaps.Tick(0, false, true, StarterItem::Gatling, 12, true, mana, emit));

	for (uint16_t magic : { 30, 100, 150, 250 }) {
		PsionicRegeneration regen;
		int current = 0;
		for (int i = 0; i < 200; ++i)
			regen.Tick(50, false, magic, 1000 * ManaUnit, current);
		CHECK(current == magic * 10 * ManaUnit / 25);
		regen.Tick(10000, true, magic, 1000 * ManaUnit, current);
		CHECK(current == magic * 10 * ManaUnit / 25);
	}
	for (uint16_t vit : { 0, 49, 50, 99, 100, 150, 200, 250, 255 }) {
		PsionicRegeneration scaled;
		int current = 0;
		scaled.Tick(1000, false, 200, 1000 * ManaUnit, current, vit);
		CHECK(current == 8 * ManaUnit * (1 << std::min<int>(vit / 50, 5)));
	}
	PsionicRegeneration regen;
	mana = 99 * ManaUnit;
	regen.Tick(1000, false, 250, 100 * ManaUnit, mana);
	CHECK(mana == 100 * ManaUnit);
	regen.Tick(100000, false, 250, 100 * ManaUnit, mana);
	CHECK(mana == 100 * ManaUnit);
	mana -= ManaUnit;
	regen.Tick(10, false, 250, 100 * ManaUnit, mana);
	CHECK(mana < 100 * ManaUnit); // no banked regeneration

	// Steady Gatling fire exactly paid by Magic 250 regen, after initial shot.
	FirearmClock sustained;
	PsionicRegeneration sustainedRegen;
	int pool = 100 * ManaUnit;
	for (unsigned t = 0; t < 10000; t += 50) {
		const auto elapsed = t == 0 ? 0 : 50;
		sustainedRegen.Tick(elapsed, false, 250, 100 * ManaUnit, pool);
		sustained.Tick(elapsed, false, true, StarterItem::Gatling, 12, true, pool, emit);
	}
	CHECK(pool == 100 * ManaUnit - ManaUnit / 2);
	std::cout << "SonoLaser registry, inventory contract, cadence, range, mana, pause and regen: PASS\n";
}
