#include "two_fronts/sono_laser.hpp"
#include <cassert>
using namespace devilution::two_fronts;
int main() {
    FirearmClock sniper, gatling;
    int mana=10000*ManaUnit;
    unsigned s=0,g=0;
    auto fireSniper=[&](){return sniper.Tick(0,false,true,StarterItem::Sniper,4,true,mana,[&](auto &){++s;return true;},0,true);};
    auto fireGatling=[&](){if(!gatling.SpunUp(StarterItem::Gatling))return false;return gatling.Tick(0,false,true,StarterItem::Gatling,4,true,mana,[&](auto &){++g;return true;},0,true);};
    assert(fireSniper() && !fireGatling());
    for (unsigned t=50;t<=1000;t+=50) {
        sniper.Advance(50);gatling.Advance(50);
        if(sniper.Ready())fireSniper();
        for(int i=0;i<4&&gatling.Ready();++i) if(!fireGatling())break;
    }
    assert(s==4 && g>10);
    assert(mana==(10000-int(s)*10-int(g))*ManaUnit);
    FirearmClock left,right;int mp=100*ManaUnit;
    assert(left.Tick(0,false,true,StarterItem::Pistol,1,true,mp,[](auto &){return true;},0,true));
    assert(!left.Ready()&&right.Ready());
    assert(right.Tick(0,false,true,StarterItem::Pistol,1,true,mp,[](auto &){return true;},0,true));
    assert(mp==96*ManaUnit);
}
