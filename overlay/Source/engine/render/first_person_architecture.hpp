#pragma once
#include "first_person_math.hpp"
#include <array>
#include <cstdint>
namespace devilution::first_person {
struct PanelInterval { double nearDepth = 0.04, farDepth = FarPlane; };
inline bool ClipPanelAxis(double origin, double direction, double lo, double hi, PanelInterval &span)
{
    if (std::abs(direction) < 1e-10) return origin >= lo && origin <= hi;
    double a = (lo-origin)/direction, b = (hi-origin)/direction;
    if (a > b) std::swap(a,b);
    span.nearDepth = std::max(span.nearDepth,a);
    span.farDepth = std::min(span.farDepth,b);
    return span.farDepth >= span.nearDepth;
}
inline bool IntersectPanel(Vec2 origin, Vec2 ray, int x, int y, int face, double thickness, PanelInterval &span)
{
    return ClipPanelAxis(origin.x,ray.x,x,x+(face==0?thickness:1.0),span)
        && ClipPanelAxis(origin.y,ray.y,y,y+(face==0?1.0:thickness),span);
}
using PanelPixels = std::array<uint8_t,64*128>;
inline double PanelThickness(const PanelPixels &art)
{
    int supported = 0;
    for (int u=0;u<64;++u) {
        int count=0;
        for (int v=0;v<128;++v) count += art[v*64+u]!=0;
        supported += count>=24;
    }
    // Narrow upright art receives a deeper profile; ordinary screens are thin.
    return supported>0 && supported<=24 ? 0.24 : 0.12;
}
struct PanelBounds { int x0=64, x1=0, y0=128, y1=0; };
inline PanelBounds FindPanelBounds(const PanelPixels &art)
{
    PanelBounds b;
    for(int y=0;y<128;++y) for(int x=0;x<64;++x) if(art[y*64+x]) {
        b.x0=std::min(b.x0,x); b.x1=std::max(b.x1,x+1);
        b.y0=std::min(b.y0,y); b.y1=std::max(b.y1,y+1);
    }
    return b;
}
struct PanelSample { double depth; uint8_t color; };
inline PanelSample TracePanel(const PanelPixels &art, const PanelBounds &b, PanelInterval span,
    double along, double alongRay, bool reverse, double eye, double slope, double roomHeight)
{
    if(b.x0>=b.x1 || b.y0>=b.y1 || roomHeight<=0) return {0,0};
    const double u=(reverse?1-along:along)*64, du=(reverse?-alongRay:alongRay)*64;
    const double v=(1-eye/roomHeight)*128, dv=-slope*128/roomHeight;
    if(!ClipPanelAxis(u,du,b.x0,b.x1,span) || !ClipPanelAxis(v,dv,b.y0,b.y1,span)) return {0,0};
    // Visit every crossed texel, not a capped set of equally spaced samples.
    const auto cell=[](double t,double d,int limit) {
        return std::clamp(int(std::floor(t+(d<0?-1e-9:1e-9))),0,limit-1);
    };
    int x=cell(u+du*span.nearDepth,du,64), y=cell(v+dv*span.nearDepth,dv,128);
    const int sx=(du>0)-(du<0), sy=(dv>0)-(dv<0);
    const double inf=std::numeric_limits<double>::infinity();
    double depth=span.nearDepth;
    for(int n=0;n<194 && x>=b.x0 && x<b.x1 && y>=b.y0 && y<b.y1;++n) {
        const uint8_t color=art[y*64+x];
        if(color) return {depth,color};
        const double tx=sx?(x+(sx>0?1:0)-u)/du:inf;
        const double ty=sy?(y+(sy>0?1:0)-v)/dv:inf;
        const double next=std::min(tx,ty);
        if(!std::isfinite(next) || next>span.farDepth) break;
        if(tx<=ty) x+=sx;
        if(ty<=tx) y+=sy;
        depth=std::max(depth,next);
    }
    return {0,0};
}
} // namespace devilution::first_person
