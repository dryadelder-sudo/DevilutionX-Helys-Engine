#pragma once
#include "first_person_math.hpp"
#include <vector>
namespace devilution::first_person {
constexpr double PlayerRadius = 0.22;
// Circle against blocked unit squares, including diagonal corners.
template<class Solid>
bool FreeCircleFits(Vec2 p, Solid solid)
{
    for (int x = Tile(p.x - PlayerRadius); x <= Tile(p.x + PlayerRadius); ++x)
        for (int y = Tile(p.y - PlayerRadius); y <= Tile(p.y + PlayerRadius); ++y) {
            if (!solid(x, y)) continue;
            const double dx = p.x - std::clamp(p.x, double(x), double(x + 1));
            const double dy = p.y - std::clamp(p.y, double(y), double(y + 1));
            if (dx * dx + dy * dy < PlayerRadius * PlayerRadius) return false;
        }
    return true;
}
// Shared swept actor clearance for an ISO tile edge or a continuous segment.
// Check the start as well: reversing a blocked edge must not create a route.
template<class Solid, class MeshFits>
bool SceneSweepFits(Vec2 a, Vec2 b, Solid solid, MeshFits meshFits)
{
    const Vec2 delta=b-a;
    const int steps=std::max(1,int(std::ceil(std::hypot(delta.x,delta.y)/0.04)));
    for(int i=0;i<=steps;++i) {
        const Vec2 p=a+delta*(double(i)/steps);
        if(!FreeCircleFits(p,solid)||!meshFits(p))return false;
    }
    return true;
}
template<class Solid>
Vec2 FreeSlide(Vec2 p, Vec2 delta, Solid solid)
{
    // Bounded substeps prevent tunnelling; full-vector move first, then slide.
    const int steps = std::max(1, int(std::ceil(std::hypot(delta.x, delta.y) / 0.04)));
    delta = delta * (1.0 / steps);
    for (int i = 0; i < steps; ++i) {
        if (FreeCircleFits(p + delta, solid)) { p = p + delta; continue; }
        const Vec2 x {delta.x, 0}, y {0, delta.y};
        const Vec2 first = std::abs(delta.x) >= std::abs(delta.y) ? x : y;
        const Vec2 second = std::abs(delta.x) >= std::abs(delta.y) ? y : x;
        if (FreeCircleFits(p + first, solid)) p = p + first;
        if (FreeCircleFits(p + second, solid)) p = p + second;
    }
    return p;
}
constexpr double EnemyRadius = 0.30;
inline bool ActorFits(Vec2 p, const std::vector<Vec2> &actors)
{
    for (Vec2 actor : actors) {
        const Vec2 d = p - actor;
        if (d.x*d.x + d.y*d.y < (PlayerRadius+EnemyRadius)*(PlayerRadius+EnemyRadius)) return false;
    }
    return true;
}
template<class Fits>
Vec2 SlideActors(Vec2 p, Vec2 delta, const std::vector<Vec2> &actors, Fits fits)
{
    const int steps = std::max(1, int(std::ceil(std::hypot(delta.x, delta.y)/0.04)));
    delta = delta * (1.0/steps);
    for (int i=0; i<steps; ++i) {
        if (fits(p+delta)) { p=p+delta; continue; }
        Vec2 slide = delta;
        for (Vec2 actor : actors) {
            Vec2 normal = p-actor;
            const double n = std::hypot(normal.x,normal.y);
            if (n < 1e-8 || n > PlayerRadius+EnemyRadius+0.08) continue;
            normal=normal*(1.0/n);
            const double inward=slide.x*normal.x+slide.y*normal.y;
            if (inward<0) slide=slide-normal*inward;
        }
        if (std::hypot(slide.x-delta.x,slide.y-delta.y)>1e-8 && fits(p+slide)) {p=p+slide; continue;}
        const Vec2 x{delta.x,0}, y{0,delta.y};
        const Vec2 first=std::abs(delta.x)>=std::abs(delta.y)?x:y;
        const Vec2 second=std::abs(delta.x)>=std::abs(delta.y)?y:x;
        if(fits(p+first)) p=p+first;
        if(fits(p+second)) p=p+second;
    }
    return p;
}
} // namespace devilution::first_person
