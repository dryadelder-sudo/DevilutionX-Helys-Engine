#include "two_fronts/resonance.hpp"
#include "two_fronts/defense.hpp"
#include <cassert>
using namespace devilution::two_fronts;
int main() {
    static_assert(ResonanceFactor(0)==100 && ResonanceFactor(1)==150 && ResonanceFactor(2)==200 && ResonanceFactor(3)==200);
    static_assert(ResonanceCredit(1000,5,0)==50 && ResonanceCredit(1000,5,1)==75 && ResonanceCredit(1000,5,2)==100);
    static_assert(ResonanceCredit(1000,80,2)==1000);
    static_assert(ResonanceCredit(INT64_MAX,100,2)==INT64_MAX);
    static_assert(ResonanceScale(-20,2)==-40 && ResonanceChance(15,1)==2250);
    static_assert(ResonanceCooldown(70,2)==95);
    static_assert(DamageAfterAegis(1000,DefenseKind::Guardian,0)==700);
    static_assert(DamageAfterAegis(1000,DefenseKind::Guardian,2)==400);
    static_assert(AdaptiveAfterHit(195,DefenseKind::Ion,2)==200);
    assert(DefenseStats(DefenseKind::Eternal).cooldownMs==0);
}
