#include "two_fronts/firearm_trace.hpp"
#include "two_fronts/sono_laser.hpp"
#include <cassert>
#include <sstream>
using namespace devilution::two_fronts;
int main()
{
    const AimRay ray{0.5,0.5,1.0,0.0,1.15,0.0,true};
    assert(ray.Allows(5.5,0.5));
    assert(!ray.Allows(5.5,1.5));
    assert(!ray.Allows(-0.5,0.5));
    const AimRay high{0.5,0.5,1.0,0.0,1.15,0.5,true};
    assert(!high.Allows(5.5,0.5));

    auto never=[](int,int){return false;};
    auto wall=[](int x,int y){return x==3 && y==0;};
    auto enemy=[](int x,int y){return x==2 && y==0;};
    assert(TraceShot(0,0,5,0,wall,never)==TraceResult::Blocked);
    assert(TraceShot(0,0,5,0,wall,enemy)==TraceResult::Hit);
    assert(TraceShot(5,0,0,0,wall,enemy)==TraceResult::Blocked);
    assert(TraceShot(0,0,5,0,never,never)==TraceResult::Clear);
    auto corner=[](int x,int y){return (x==1&&y==0)||(x==0&&y==1);};
    assert(TraceShot(0,0,4,4,corner,never)==TraceResult::Blocked);
    FirearmClock clock;
    int mana=100*ManaUnit, shots=0;
    for (int t=0;t<1000;t+=50) {
        clock.Advance(50);
        if (clock.Ready())
            clock.Tick(0,false,true,StarterItem::Gatling,12,true,mana,[&](auto &){++shots;return true;});
    }
    assert(shots==10 && mana==90*ManaUnit);
    assert(!clock.Ready());
    clock.Advance(100);
    assert(clock.Ready());
    assert(!clock.Tick(0,false,true,StarterItem::Pistol,13,true,mana,[](auto &){return true;}));
    std::ostringstream report; WriteSonoShots(report);
    assert(report.str().find("SONO weapon=2")!=std::string::npos);
}
