#include "two_fronts/equip_policy.hpp"
#include <array>
#include <cassert>
using namespace devilution::two_fronts;
constexpr EquipItem N(EquipKind k) { return { k, EquipRarity::Ordinary }; }
constexpr EquipItem G(EquipKind k) { return { k, EquipRarity::Godlike }; }
int main()
{
    using C=EquipClass; using K=EquipKind; using P=PairPolicy;
    constexpr std::array classes{C::Warrior,C::Rogue,C::Sorcerer,C::Barbarian,C::Monk,C::Bard,C::Marine};
    constexpr std::array kinds{K::Pistol,K::Sniper,K::Gatling,K::Horizon};
    constexpr bool allowed[7][4]={{1,0,0,1},{0,1,0,0},{0,0,1,0},{1,0,1,0},{0,1,1,0},{1,1,0,0},{1,1,1,1}};
    for(unsigned c=0;c<classes.size();++c) for(unsigned k=0;k<kinds.size();++k) {
        for(auto rarity:{EquipRarity::Ordinary,EquipRarity::Enchanted,EquipRarity::Tamed})
            assert(HelysClassAllows(classes[c],{kinds[k],rarity})==allowed[c][k]);
        assert(HelysClassAllows(classes[c],G(kinds[k])));
        assert(HelysClassAllows(classes[c],N(K::NativeShield)));
    }
    for(auto cls:classes) for(auto a:{K::Pistol,K::Sniper,K::Gatling}) for(auto b:{K::Pistol,K::Sniper,K::Gatling}) {
        assert(HelysPairPolicy(cls,G(a),G(b))==P::HelysOverride);
        assert(HelysPairPolicy(cls,G(a),N(b))==P::Reject);
        assert(HelysPairPolicy(cls,N(a),G(b))==P::Reject);
        assert(HelysPairPolicy(cls,N(a),N(b))==P::Reject);
        assert(HelysAllowsSniperZoom(G(a),G(b))==(a==K::Sniper&&b==K::Sniper));
    }
    static_assert(HelysPairPolicy(C::Rogue,G(K::Pistol),G(K::Horizon))==P::HelysOverride);
    static_assert(HelysPairPolicy(C::Rogue,G(K::Horizon),G(K::Sniper))==P::HelysOverride);
    static_assert(HelysPairPolicy(C::Rogue,G(K::Sniper),N(K::Horizon))==P::Reject);
    static_assert(HelysPairPolicy(C::Warrior,G(K::Sniper),N(K::Horizon))==P::HelysOverride);
    static_assert(HelysPairPolicy(C::Rogue,N(K::Sniper),G(K::Horizon))==P::HelysOverride);
    static_assert(HelysPairPolicy(C::Marine,N(K::Gatling),N(K::Horizon),199,200)==P::Reject);
    static_assert(HelysPairPolicy(C::Marine,N(K::Horizon),N(K::Gatling),200,200)==P::HelysOverride);
    static_assert(HelysPairPolicy(C::Marine,N(K::Sniper),N(K::NativeShield),200,199)==P::Reject);
    static_assert(HelysPairPolicy(C::Warrior,N(K::Pistol),N(K::Horizon))==P::NativeRules);
    static_assert(HelysAllowsSniperZoom(G(K::Sniper),N(K::Empty)));
    static_assert(!HelysAllowsSniperZoom(G(K::Sniper),G(K::Gatling)));
    static_assert(!HelysAllowsSniperZoom(G(K::Pistol),G(K::Sniper)));
    static_assert(BarbarianVitalityBonus(true,false,false,true));
    static_assert(!BarbarianVitalityBonus(true,false,false,false));
    static_assert(BarbarianVitalityBonus(false,false,false,false));
    static_assert(!BarbarianVitalityBonus(true,true,false,true));
    static_assert(!BarbarianVitalityBonus(true,false,true,true));
    static_assert(HorizonTierCount==3);
}
