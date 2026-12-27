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
    static_assert(HorizonGuardPhase(0)==0&&HorizonGuardPhase(1)==1);
    // All nine phases are original articulated geometry. Test generic body
    // sizes (including all tier/class proportions) and all world directions.
    for(double body:{.8,1.3,1.7,2.1,2.8,3.3})for(unsigned i=0;i<HorizonPoseCount;++i) {
        const double phase=double(i)/8;
        const double fieldHeight=HorizonFrameHeight(i)*1.18/96.;
        const auto joints=HorizonGuardRig(phase,body,fieldHeight);
        const auto screen=HorizonAttach(phase);
        assert(std::abs(joints.wrist.forward-screen.forward)<1e-10);
        assert(std::abs(joints.wrist.left-screen.left)<1e-10);
        assert(std::abs(joints.wrist.z-screen.elevation-fieldHeight*.5)<1e-10);
        unsigned faces=0;
        EmitHorizonGuard(joints,[&](const HorizonGuardFace& face){
            ++faces;
            assert(face.material<=4);
            for(const auto& p:face.points)for(unsigned d=0;d<8;++d) {
                const double a=d*3.14159265358979323846/4;
                const double x=std::cos(a)*p.forward+std::sin(a)*p.left;
                const double y=std::sin(a)*p.forward-std::cos(a)*p.left;
                assert(std::isfinite(x)&&std::isfinite(y)&&std::isfinite(p.z));
            }
        });
        assert(faces==96);
    }
    assert(HorizonGuardRig(1,1.7,1.77).wrist.forward>HorizonGuardRig(0,1.7,.52).wrist.forward);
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
