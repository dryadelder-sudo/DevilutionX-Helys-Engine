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
    const auto classify=[](int x,int y){
        if(x==4&&y==0)return ImpactKind::Wall;
        if(x==2&&y==0)return ImpactKind::Object;
        if(x==3&&y==0)return ImpactKind::Monster;
        return ImpactKind::None;
    };
    assert(TraceTileImpact(0,0,5,0,classify).kind==ImpactKind::Object);
    assert(TraceRayImpact(ray,classify).kind==ImpactKind::Object);
    const auto behind=[](int x,int y){
        if(x==2&&y==0)return ImpactKind::Wall;
        if(x==3&&y==0)return ImpactKind::Object;
        return ImpactKind::None;
    };
    assert(TraceRayImpact(ray,behind).kind==ImpactKind::Wall);
    assert(TraceTileImpact(0,0,5,0,behind).x==2);
    assert(AudioTier(StarterItem::Pistol)==1&&AudioTier(StarterItem::ConventionalGatling)==0&&AudioTier(StarterItem::GravitySniper)==4);
    AimRay shortRay=ray;shortRay.maxDepth=1;
    assert(TraceRayImpact(shortRay,classify).kind==ImpactKind::None);
    const AimRay offsetRay{0.25,0.9,1,0,1.0,0,true};
    assert(TraceRayImpact(offsetRay,classify).kind==ImpactKind::Object);
    const AimRay diagonal{.5,.5,.707106781,.707106781,1,0,true};
    assert(TraceRayImpact(diagonal,[&](int x,int y){return corner(x,y)?ImpactKind::Wall:ImpactKind::None;}).kind==ImpactKind::Wall);
    unsigned tiles=0,center=0;VisitGravityFootprint(4,5,[&](int x,int y){assert(std::abs(x-4)<=1&&std::abs(y-5)<=1);++tiles;if(x==4&&y==5)++center;});
    assert(tiles==9&&center==1);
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
