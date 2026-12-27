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
    // Precision tests: different positions within the same tile, pitch
    // and eye height, unbiased cell identity and wall/corner face metadata.
    AimRay pitched{.25,.9,1,0,1.1,.12,true};
    const auto wallImpact=TraceRayImpact(pitched,behind);
    assert(wallImpact.kind==ImpactKind::Wall&&wallImpact.x==2&&wallImpact.normalX==-1&&wallImpact.normalY==0);
    const auto wallAnchor=PreciseImpactPosition(pitched,wallImpact);
    assert(wallAnchor.valid&&std::abs(wallAnchor.x-1.965)<1e-8&&std::abs(wallAnchor.y-.9)<1e-8);
    assert(std::abs(wallAnchor.z-(pitched.eye+pitched.slope*(wallAnchor.x-pitched.x)))<1e-8);
    pitched.eye=1.6;pitched.slope=-.2;
    const auto lowered=PreciseImpactPosition(pitched,TraceRayImpact(pitched,behind));
    assert(std::abs(lowered.z-(1.6-.2*1.715))<1e-8);
    auto objectImpact=TraceRayImpact(offsetRay,classify);
    const auto objectAnchor=PreciseImpactPosition(offsetRay,objectImpact);
    assert(objectImpact.x==2&&objectAnchor.valid&&std::abs(objectAnchor.x-2.465)<1e-8);
    assert(std::abs(objectAnchor.y-.9)<1e-8);
    assert(!PreciseImpactPosition(ray,TraceTileImpact(0,0,5,0,classify)).valid);
    assert(!PreciseImpactPosition(shortRay,TraceRayImpact(shortRay,classify)).valid);
    const auto cornerImpact=TraceRayImpact(diagonal,[&](int x,int y){return corner(x,y)?ImpactKind::Wall:ImpactKind::None;});
    const auto cornerAnchor=PreciseImpactPosition(diagonal,cornerImpact);
    assert(cornerAnchor.valid&&cornerAnchor.x<1&&cornerAnchor.y<1);
    assert(std::abs(DecodeImpactCoordinate(EncodeImpactCoordinate(wallAnchor.z))-wallAnchor.z)<.000051);
    assert(std::abs(ImpactSpriteBase(1.3,48,.8/96.)+.2-1.3)<1e-8);
    unsigned tiles=0,center=0;VisitGravityFootprint(4,5,[&](int x,int y){assert(std::abs(x-4)<=1&&std::abs(y-5)<=1);++tiles;if(x==4&&y==5)++center;});
    assert(tiles==9&&center==1);
    // An open detonation covers all nine cells. A wall detonation originates
    // on the incoming side and cannot select a cell across the wall.
    const Impact wallHit{ImpactKind::Wall,3,2,2,3,-1,0};
    auto solid=[](int x,int){return x==3;};
    auto passable=[&](int x,int y){return !solid(x,y);};
    int cx=-1,cy=-1;
    assert(GravityWallCenter(wallHit,0,2,passable,cx,cy)&&cx==2&&cy==2);
    unsigned reachable=0;
    VisitGravityReachableFootprint(cx,cy,passable,solid,[&](int x,int y){
        assert(x<3&&std::abs(y-2)<=1);++reachable;
    });
    assert(reachable==6);
    reachable=0;
    VisitGravityReachableFootprint(4,5,[](int,int){return true;},never,[&](int,int){++reachable;});
    assert(reachable==9);
    auto blockedCorner=[](int x,int y){return (x==1&&y==0)||(x==0&&y==1);};
    bool diagonalReached=false,centerReached=false;
    VisitGravityReachableFootprint(0,0,[&](int x,int y){return !blockedCorner(x,y);},blockedCorner,[&](int x,int y){
        if(x==1&&y==1)diagonalReached=true;
        if(x==0&&y==0)centerReached=true;
    });
    assert(centerReached&&!diagonalReached);
    // A diagonal ray that hits two orthogonal walls already reports the
    // last open tile. In a fully blocked location no explosion origin exists.
    assert(GravityWallCenter(cornerImpact,0,0,[&](int x,int y){return !blockedCorner(x,y);},cx,cy)&&cx==0&&cy==0);
    assert(!GravityWallCenter(wallHit,0,2,[](int,int){return false;},cx,cy));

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
