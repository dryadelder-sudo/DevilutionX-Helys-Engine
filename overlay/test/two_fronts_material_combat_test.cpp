#include "two_fronts/material_combat.hpp"
#include "engine/render/first_person_direct_contract.hpp"
#include <cassert>
using namespace devilution::two_fronts;
using namespace devilution::first_person;
int main() {
    constexpr RgbaPixel cyan{0,180,220,80},metal{180,181,183,255};
    assert(EnergyMaterial(cyan,false)==cyan);
    constexpr auto gold=EnergyMaterial(cyan,true);
    static_assert(gold[0]==220&&gold[1]==172&&gold[2]==48&&gold[3]==80);
    assert(EnergyMaterial(metal,true)==metal);
    static_assert(ActualHitLoss(400,100)==300);
    static_assert(ActualHitLoss(50,-100)==50);
    static_assert(ActualHitLoss(100,120)==0);
    static_assert(LeechCredit(1000,50,960,1000)==40);
    static_assert(LeechCredit(1000,5,0,1000)==50);
    assert(DirectPremultiply(gold[0],gold[1],gold[2],gold[3])==DirectRgba(69,54,15,80));
}
