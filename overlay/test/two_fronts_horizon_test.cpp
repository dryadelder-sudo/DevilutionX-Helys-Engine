#include "two_fronts/horizon.hpp"
#include <cassert>
#include <climits>
using namespace devilution::two_fronts;
static_assert(HorizonBlockPose(false,0.5)==0.0);
static_assert(HorizonBlockPose(true,0.0)==0.0);
static_assert(HorizonBlockPose(true,0.5)==1.0);
static_assert(HorizonBlockPose(true,1.0)==0.0);
static_assert(HorizonPoseFrame(0.5)==4);
int main()
{
    static_assert(HorizonAttach(1).forward>HorizonAttach(0).forward);
    static_assert(HorizonAttach(1).left<HorizonAttach(0).left);
    static_assert(HorizonGuardFrame(9,1)==8&&HorizonGuardFrame(9,0)==0);
    static_assert(HorizonFrameWidth(0)==28&&HorizonFrameHeight(0)==42);
    static_assert(HorizonFrameWidth(8)==96&&HorizonFrameHeight(8)==144);
    static_assert(HorizonViewScale(192,288)==2);
    for(unsigned i=1;i<HorizonPoseCount;++i) {
        assert(HorizonFrameWidth(i)>HorizonFrameWidth(i-1));
        assert(HorizonFrameHeight(i)>HorizonFrameHeight(i-1));
    }
    constexpr auto ordinary = HorizonProfile(HorizonVariant::Ordinary);
    constexpr auto guardian = HorizonProfile(HorizonVariant::Guardian);
    constexpr auto event = HorizonProfile(HorizonVariant::Event);
    static_assert(ordinary.name == "Horizon" && !ordinary.indestructible && ordinary.energyConversionPercent == 0);
    static_assert(guardian.name == "Helys Guardian Horizon" && guardian.armorPercent == 100 && guardian.flatArmor == 30 && guardian.blockBonusPercent == 25 && guardian.allAttributes == 100 && guardian.allResistPercent == 50 && guardian.flatAbsorption == 30);
    static_assert(guardian.indestructible && guardian.fastestHitRecovery && guardian.fastestBlock && guardian.omnidirectionalBlock && !guardian.absoluteBlock);
    static_assert(event.name == "Helys Event Horizon" && event.armorPercent == 500 && event.flatArmor == 200 && event.blockBonusPercent == 100 && event.allAttributes == 100 && event.allResistPercent == 100 && event.flatAbsorption == 200 && event.absoluteBlock);
    static_assert(HorizonFieldFrame(HorizonVisualState::Standby) == 0 && HorizonFieldFrame(HorizonVisualState::Block) == 1);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 100, 100) == 25);
    static_assert(HorizonManaCredit(HorizonVariant::Event, 100, 100) == 100);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, INT_MAX, 5) == 5);
    static_assert(HorizonManaCredit(HorizonVariant::Event, INT_MAX, INT_MAX) == INT_MAX);
    static_assert(HorizonManaCredit(HorizonVariant::Ordinary, 100, 100) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 0, 100) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, 100, 0) == 0);
    static_assert(HorizonManaCredit(HorizonVariant::Guardian, -1, 100) == 0);
    assert(HorizonInventoryArt == "two_fronts/event_horizon/inventory.clx");
}
