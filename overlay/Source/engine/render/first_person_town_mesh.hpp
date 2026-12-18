#pragma once
#include "first_person_math.hpp"
#include <array>
#include <vector>
namespace devilution::first_person {
enum class TownRoof { Gable, Hip, Lean };
enum class TownOpeningKind { Door, Window, ChurchWindow, Passage };
struct TownOpening { int face; double center, width, bottom, top; TownOpeningKind kind; };
struct TownProfile {
    TownRoof roof;
    double overhang;
    std::vector<TownOpening> openings;
};
inline const std::array<TownProfile,11> TownProfiles {{
    {TownRoof::Gable,.24,{{2,.70,.90,0,1.95,TownOpeningKind::Door},{1,.50,.70,.8,1.65,TownOpeningKind::Window}}},
    {TownRoof::Lean,.20,{}},
    {TownRoof::Gable,.28,{{1,.84,1.10,0,2.1,TownOpeningKind::Door},{1,.35,.85,.85,1.85,TownOpeningKind::Window},{2,.25,.85,.85,1.85,TownOpeningKind::Window},{2,.62,.85,.85,1.85,TownOpeningKind::Window}}},
    {TownRoof::Hip,.22,{{1,.83,.88,0,1.95,TownOpeningKind::Door},{1,.33,.72,.8,1.6,TownOpeningKind::Window}}},
    {TownRoof::Hip,.28,{{1,.67,.85,0,1.85,TownOpeningKind::Door},{2,.55,.66,.85,1.55,TownOpeningKind::Window}}},
    {TownRoof::Gable,.19,{{2,.65,.88,0,1.85,TownOpeningKind::Door},{1,.50,.70,.8,1.6,TownOpeningKind::Window}}},
    {TownRoof::Gable,.23,{{1,.52,.85,0,1.85,TownOpeningKind::Door},{2,.38,.72,.8,1.6,TownOpeningKind::Window}}},
    {TownRoof::Hip,.20,{{2,.70,.90,0,1.95,TownOpeningKind::Door},{2,.28,.75,.9,1.7,TownOpeningKind::Window}}},
    {TownRoof::Lean,.19,{{2,.36,.83,0,1.8,TownOpeningKind::Door}}},
    {TownRoof::Gable,.10,{{3,.125,1.70,0,2.50,TownOpeningKind::Passage},{1,.23,.70,1.55,3.35,TownOpeningKind::ChurchWindow},{1,.50,.70,1.55,3.35,TownOpeningKind::ChurchWindow},{1,.77,.70,1.55,3.35,TownOpeningKind::ChurchWindow},{2,.20,.70,1.55,3.35,TownOpeningKind::ChurchWindow},{2,.50,.70,1.55,3.35,TownOpeningKind::ChurchWindow},{2,.80,.70,1.55,3.35,TownOpeningKind::ChurchWindow}}},
    {TownRoof::Gable,.10,{{2,.50,.74,1.40,2.95,TownOpeningKind::ChurchWindow},{3,.55,.74,1.40,2.95,TownOpeningKind::ChurchWindow}}}
}};
struct TownRect { double lo,hi,bottom,top; };
inline bool ContainsTownRect(const TownRect &r,double x,double z) {
    return x>r.lo && x<r.hi && z>r.bottom && z<r.top;
}
// Disjoint wall rectangles, cut around real recessed facade panels.
inline std::vector<TownRect> TownWallCells(double length,double height,const std::vector<TownRect>& holes) {
    std::vector<double> xs{0,length},zs{0,height};
    for(auto h:holes) {
        xs.push_back(std::clamp(h.lo,0.0,length)); xs.push_back(std::clamp(h.hi,0.0,length));
        zs.push_back(std::clamp(h.bottom,0.0,height)); zs.push_back(std::clamp(h.top,0.0,height));
    }
    const auto normalize=[](auto &v){std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());};
    normalize(xs);normalize(zs);
    std::vector<TownRect> result;
    for(size_t i=1;i<xs.size();++i) for(size_t j=1;j<zs.size();++j) {
        const double x=(xs[i-1]+xs[i])*.5,z=(zs[j-1]+zs[j])*.5;
        if(std::any_of(holes.begin(),holes.end(),[&](const auto &h){return ContainsTownRect(h,x,z);}))continue;
        result.push_back({xs[i-1],xs[i],zs[j-1],zs[j]});
    }
    return result;
}

enum class TownReliefKind { Base, Eave, Corner, Window };
struct TownRelief { TownRect rect; double depth; TownReliefKind kind; };
inline std::vector<TownRelief> TownLegacyReliefs(const std::vector<TownRect>& solid,
    const std::vector<TownRect>& windows,double length,double height) {
    std::vector<TownRelief> result;
    const auto emit=[&](TownRect shape,double depth,TownReliefKind kind) {
        for(const auto &cell:solid) {
            const TownRect r{std::max(cell.lo,shape.lo),std::min(cell.hi,shape.hi),
                std::max(cell.bottom,shape.bottom),std::min(cell.top,shape.top)};
            if(r.hi-r.lo>1e-6&&r.top-r.bottom>1e-6)result.push_back({r,depth,kind});
        }
    };
    emit({0,length,0,.17},.06,TownReliefKind::Base);
    emit({0,length,height-.13,height},.06,TownReliefKind::Eave);
    emit({0,.15,0,height},.075,TownReliefKind::Corner);
    emit({length-.15,length,0,height},.075,TownReliefKind::Corner);
    for(const auto &w:windows) {
        constexpr double t=.07, depth=.09;
        emit({w.lo-t,w.lo,w.bottom,w.top},depth,TownReliefKind::Window);
        emit({w.hi,w.hi+t,w.bottom,w.top},depth,TownReliefKind::Window);
        emit({w.lo-t,w.hi+t,w.bottom-t,w.bottom},depth,TownReliefKind::Window);
        emit({w.lo-t,w.hi+t,w.top,w.top+t},depth,TownReliefKind::Window);
    }
    return result;
}
inline std::array<Vec2,2> TownExtendedRidge(Vec2 first,Vec2 last,TownRoof roof,double overhang) {
    const Vec2 span=last-first;
    const double n=std::hypot(span.x,span.y);
    if(roof!=TownRoof::Gable||n<1e-6||overhang<=0)return {first,last};
    const Vec2 end=span*(overhang/n);
    return {first-end,last+end};
}
} // namespace devilution::first_person
