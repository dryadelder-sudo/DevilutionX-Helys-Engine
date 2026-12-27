#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <ostream>
#include <array>
#include <cmath>
#include <limits>
namespace devilution::two_fronts {
struct AimRay {
    double x=0, y=0, dx=0, dy=0, eye=0, slope=0;
    bool enabled=false;
    double maxDepth=64;
    bool Allows(double tileX, double tileY) const {
        if (!enabled) return true;
        const double rx=tileX-x, ry=tileY-y;
        const double depth=rx*dx+ry*dy;
        const double height=eye+slope*depth;
        return depth>0 && std::abs(rx*dy-ry*dx)<=0.45 && height>=0 && height<=1.55;
    }
};
enum class TraceResult { Clear, Blocked, Hit };
template<class Blocked, class Hit>
TraceResult TraceShot(int x, int y, int endX, int endY, Blocked blocked, Hit hit)
{
    const int dx = std::abs(endX - x), dy = std::abs(endY - y);
    const int sx = x < endX ? 1 : -1, sy = y < endY ? 1 : -1;
    int err = dx - dy;
    while (x != endX || y != endY) {
        const int e2 = 2 * err;
        const int oldX = x, oldY = y;
        if (e2 > -dy) { err -= dy; x += sx; }
        if (e2 < dx) { err += dx; y += sy; }
        // Diagonal corner blocking: two orthogonal walls cannot be shot through.
        if (x != oldX && y != oldY && blocked(x, oldY) && blocked(oldX, y))
            return TraceResult::Blocked;
        if (blocked(x, y)) return TraceResult::Blocked;
        if (hit(x, y)) return TraceResult::Hit;
    }
    return TraceResult::Clear;
}
// Hard walls take precedence over occupants. Native callers classify
// intact breakables separately from ordinary solid objects.
enum class ImpactKind { None, Wall, Object, Monster, Range };
// Keep native tile identity authoritative. Ray distances are presentation data
// only; tile traces deliberately leave them invalid.
struct Impact {
    ImpactKind kind=ImpactKind::None;
    int x=0,y=0;
    double entryDepth=-1,exitDepth=-1;
    int normalX=0,normalY=0;
};
struct ImpactPosition {
    double x=0,y=0,z=0;
    bool valid=false;
};
inline ImpactPosition PreciseImpactPosition(const AimRay &ray,const Impact &impact)
{
    if(!ray.enabled||impact.entryDepth<0||!std::isfinite(impact.entryDepth)||
        !std::isfinite(impact.exitDepth)||impact.exitDepth<impact.entryDepth||
        !std::isfinite(ray.eye)||!std::isfinite(ray.slope)||
        !std::isfinite(ray.x)||!std::isfinite(ray.y)||!std::isfinite(ray.dx)||!std::isfinite(ray.dy))
        return {};
    // The DDA hits a wall's near face. Actors are flat native sprites;
    // place impact just in front of their approximate center-plane on the ray,
    // constrained to the selected cell. Bias in depth, not screen coordinates.
    double depth=impact.entryDepth;
    if(impact.kind==ImpactKind::Object||impact.kind==ImpactKind::Monster) {
        const double center=(impact.x+.5-ray.x)*ray.dx+(impact.y+.5-ray.y)*ray.dy;
        depth=std::clamp(center,impact.entryDepth,impact.exitDepth);
    } else if(impact.kind!=ImpactKind::Wall) return {};
    depth=std::max(0.0,depth-.035);
    return {ray.x+ray.dx*depth,ray.y+ray.dy*depth,ray.eye+ray.slope*depth,true};
}
// Cosmetic native missile scratch variables: fixed-point world coordinates.
// Shared scale/marker avoid interpreting historical projectiles as new anchors.
inline constexpr int ImpactAnchorMarker=0x48594C53;
inline constexpr double ImpactAnchorScale=10000.;
inline int EncodeImpactCoordinate(double v) { return int(std::lround(v*ImpactAnchorScale)); }
inline double DecodeImpactCoordinate(int v) { return v/ImpactAnchorScale; }
inline double ImpactSpriteBase(double z,double spriteHeight,double worldScale)
{
    return z-spriteHeight*worldScale*.5;
}
template<class Classify,class Visit>
Impact TraceTileImpacts(int x,int y,int endX,int endY,Classify classify,Visit visit)
{
    Impact result,blocked;
    const auto trace=TraceShot(x,y,endX,endY,
        [&](int tx,int ty){if(classify(tx,ty)==ImpactKind::Wall){blocked={ImpactKind::Wall,tx,ty};return true;}return false;},
        [&](int tx,int ty){const auto k=classify(tx,ty);if(k==ImpactKind::Monster&&visit(Impact{k,tx,ty}))return false;if(k==ImpactKind::Object||k==ImpactKind::Monster){result={k,tx,ty};return true;}return false;});
    if(trace==TraceResult::Blocked)result=blocked;
    return result;
}
template<class Classify>
Impact TraceTileImpact(int x,int y,int endX,int endY,Classify classify)
{
    return TraceTileImpacts(x,y,endX,endY,classify,[](const Impact&){return false;});
}
template<class Classify,class Visit>
Impact TraceRayImpacts(const AimRay &ray,Classify classify,Visit visit)
{
    if(!ray.enabled||!std::isfinite(ray.x)||!std::isfinite(ray.y)||!std::isfinite(ray.dx)||!std::isfinite(ray.dy)||
       !std::isfinite(ray.maxDepth)||ray.maxDepth<=0||std::abs(ray.x)>10000||std::abs(ray.y)>10000)
        return {};
    int x=int(std::floor(ray.x)),y=int(std::floor(ray.y));
    const int sx=ray.dx<0?-1:1,sy=ray.dy<0?-1:1;
    const double inf=std::numeric_limits<double>::infinity();
    const double stepX=std::abs(ray.dx)<1e-10?inf:1/std::abs(ray.dx);
    const double stepY=std::abs(ray.dy)<1e-10?inf:1/std::abs(ray.dy);
    double tx=std::isinf(stepX)?inf:(sx>0?x+1-ray.x:ray.x-x)*stepX;
    double ty=std::isinf(stepY)?inf:(sy>0?y+1-ray.y:ray.y-y)*stepY;
    for(unsigned n=0;n<512;++n){
        const double t=std::min(tx,ty);
        if(t>ray.maxDepth||!std::isfinite(t))break;
        int nx=0,ny=0;
        if(std::abs(tx-ty)<1e-8){
            if(classify(x+sx,y)==ImpactKind::Wall&&classify(x,y+sy)==ImpactKind::Wall)
                return {ImpactKind::Wall,x,y,t,t,-sx,-sy};
            x+=sx;y+=sy;tx+=stepX;ty+=stepY;nx=-sx;ny=-sy;
        }else if(tx<ty){x+=sx;tx+=stepX;nx=-sx;}else{y+=sy;ty+=stepY;ny=-sy;}
        const auto kind=classify(x,y);
        if(kind!=ImpactKind::None){
            const Impact impact{kind,x,y,t,std::min({tx,ty,ray.maxDepth}),nx,ny};
            if(kind==ImpactKind::Monster&&visit(impact))continue;
            return impact;
        }
    }
    return {};
}
template<class Classify>
Impact TraceRayImpact(const AimRay &ray,Classify classify)
{
    return TraceRayImpacts(ray,classify,[](const Impact&){return false;});
}
template<class Visit>
void VisitGravityFootprint(int x,int y,Visit visit)
{
    visit(x,y);
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
        if(dx||dy)visit(x+dx,y+dy);
}
// Choose a reachable near-side cell for a solid wall impact; a diagonal
// corner hit may already report the last open cell. Never detonate behind it.
template<class Passable>
bool GravityWallCenter(const Impact &impact,int fromX,int fromY,Passable passable,int &x,int &y)
{
    const int dx=(fromX>impact.x)-(fromX<impact.x),dy=(fromY>impact.y)-(fromY<impact.y);
    const std::array<std::array<int,2>,7> offsets{{{{0,0}},{{impact.normalX,impact.normalY}},
        {{dx,dy}},{{dx,0}},{{0,dy}},{{impact.normalX,0}},{{0,impact.normalY}}}};
    for(const auto &v:offsets){
        const int tx=impact.x+v[0],ty=impact.y+v[1];
        if(!passable(tx,ty))continue;
        const bool knownRaySide=impact.entryDepth>=0&&
            ((v[0]==0&&v[1]==0)||(v[0]==impact.normalX&&v[1]==impact.normalY));
        if(!knownRaySide&&TraceShot(fromX,fromY,tx,ty,[&](int a,int b){return !passable(a,b);},
            [](int,int){return false;})==TraceResult::Blocked)continue;
        x=tx;y=ty;return true;
    }
    return false;
}
// Use identical footprint/occlusion for damage and its cosmetic tile effects.
// A breakable is a valid destination but may still block rays to other cells.
template<class Destination,class Blocked,class Visit>
void VisitGravityReachableFootprint(int x,int y,Destination destination,Blocked blocked,Visit visit)
{
    VisitGravityFootprint(x,y,[&](int tx,int ty){
        if(!destination(tx,ty))return;
        if(TraceShot(x,y,tx,ty,[&](int a,int b){
            return (a!=tx||b!=ty)&&blocked(a,b);
        },[](int,int){return false;})==TraceResult::Blocked)return;
        visit(tx,ty);
    });
}
struct SonoShotTotals {
    uint64_t attempts=0, fired=0, range=0, blocked=0, mana=0, cooldown=0, invalid=0,
        hits=0, misses=0, damage=0, manaSpent=0, spinup=0, projectiles=0, objects=0, splashVictims=0, impacts=0, gravityBursts=0, gravityCells=0, gravityVisuals=0, gravityVisualDrops=0, wear=0, broken=0;
};
inline std::array<SonoShotTotals, 15> SonoShots{};
inline std::array<uint64_t, 6> MarineVisualChanges{};
inline std::array<uint64_t, 3> MarineArmorChanges{};
inline uint64_t MarineStarterInventories = 0;
inline uint64_t HelysUniqueDropRolls=0,HelysUniqueDrops=0,HelysUniqueShots=0,HelysUniquePierceTargets=0,
    HelysUniqueHpRegenerated=0,HelysUniqueManaRegenerated=0;
inline std::array<uint64_t,2> HelysHandShots{};
inline uint64_t HelysHorizonBlocks=0,HelysHorizonMana64=0;
inline std::array<uint64_t,3> WeaponModelFrames{};
inline uint64_t WeaponModelFallbacks=0;
inline uint32_t LastPistolShotTick=0;
inline bool HasPistolShot=false;
inline std::array<uint32_t,2> LastPistolHandShotTick{};
inline std::array<bool,2> HasPistolHandShot{};
struct LeechTotals { uint64_t resolved=0,loss=0,peril=0,perilHpPaid=0,perilManaPaid=0,hpRequested=0,mpRequested=0,hpAwarded=0,mpAwarded=0; };
inline std::array<LeechTotals,2> HelysLeech{};
inline std::array<uint64_t,3> AudioEvents{};
inline uint64_t AudioLoadFailures=0,MotorStarts=0,MotorStops=0;
inline uint64_t PreciseImpactSpawns=0,PreciseImpactWallSpawns=0,PreciseImpactCollections=0,TileImpactSpawns=0,ImpactAnchorFallbacks=0;
inline void WriteSonoShots(std::ostream &o)
{
    o << "MARINE_SCALE source=32x40 rendered=64x80 nearest=2 starter_inventories=" << MarineStarterInventories << '\n';
    for (size_t i=0;i<MarineVisualChanges.size();++i)
        o << "MARINE_VISUAL id=" << i << " changes=" << MarineVisualChanges[i] << '\n';
    for(size_t i=0;i<MarineArmorChanges.size();++i)
        o<<"MARINE_ARMOR tier="<<(i+1)<<" changes="<<MarineArmorChanges[i]<<'\n';
    o<<"WEAPON_MODELS pistol="<<WeaponModelFrames[0]<<" sniper="<<WeaponModelFrames[1]<<" gatling="<<WeaponModelFrames[2]<<" fallback="<<WeaponModelFallbacks<<'\n';
    o<<"WEAPON_AUDIO fire="<<AudioEvents[0]<<" enemy="<<AudioEvents[1]<<" wall="<<AudioEvents[2]<<" load_fail="<<AudioLoadFailures<<" motor_voice_starts="<<MotorStarts<<" motor_stops="<<MotorStops<<'\n';
    o<<"WEAPON_IMPACT_ANCHORS precise="<<PreciseImpactSpawns<<" wall="<<PreciseImpactWallSpawns
     <<" collected="<<PreciseImpactCollections<<" tile="<<TileImpactSpawns<<" fallback="<<ImpactAnchorFallbacks<<'\n';
    o<<"HELYS_UNIQUES rolls="<<HelysUniqueDropRolls<<" drops="<<HelysUniqueDrops<<" shots="<<HelysUniqueShots
     <<" pierce_targets="<<HelysUniquePierceTargets<<" hp_regen64="<<HelysUniqueHpRegenerated
     <<" mana_regen64="<<HelysUniqueManaRegenerated<<'\n';
    o<<"HELYS_EQUIP left_shots="<<HelysHandShots[0]<<" right_shots="<<HelysHandShots[1]<<" horizon_blocks="<<HelysHorizonBlocks<<" horizon_mana64="<<HelysHorizonMana64<<'\n';
    for (size_t i=0;i<HelysLeech.size();++i) {
        const auto &l=HelysLeech[i];
        o<<"HELYS_LEECH hand="<<i<<" resolved64="<<l.resolved<<" loss64="<<l.loss<<" peril64="<<l.peril
         <<" peril_hp_paid64="<<l.perilHpPaid<<" peril_mp_paid64="<<l.perilManaPaid
         <<" hp_requested64="<<l.hpRequested<<" mp_requested64="<<l.mpRequested
         <<" hp_awarded64="<<l.hpAwarded<<" mp_awarded64="<<l.mpAwarded<<'\n';
    }
    for (size_t i=0;i<SonoShots.size();++i) {
        const auto &s=SonoShots[i];
        o<<"SONO weapon="<<i<<" attempts="<<s.attempts<<" fired="<<s.fired
         <<" range="<<s.range<<" blocked="<<s.blocked<<" mana="<<s.mana
         <<" cooldown="<<s.cooldown<<" invalid="<<s.invalid<<" hits="<<s.hits
         <<" misses="<<s.misses<<" damage="<<s.damage<<" mana_spent="<<s.manaSpent<<" spinup="<<s.spinup<<" projectiles="<<s.projectiles<<" objects="<<s.objects<<" splash_victims="<<s.splashVictims<<" impacts="<<s.impacts<<" gravity_bursts="<<s.gravityBursts<<" gravity_cells="<<s.gravityCells<<" gravity_visuals="<<s.gravityVisuals<<" gravity_visual_drops="<<s.gravityVisualDrops<<" wear="<<s.wear<<" broken="<<s.broken<<'\n';
    }
}
}
