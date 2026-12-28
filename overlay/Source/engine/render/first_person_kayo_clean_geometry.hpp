#pragma once

// Generic geometric parts of Kayo-b/DevilutionX1p, Source/fp/fp_dungeon.cpp,
// BuildCleanGeometry, revision d626d1563d1d8b2e28f81511e1b701db52bab89b.
// Sustainable Use License 1.0; retain upstream notices.
// The wall, flat, box, flared block and curved arch equations are adapted to
// Helys' direct quad stream. Floor/wall coverage is a Helys grid integration.
// No native tile IDs, stock maps, original isometric art or placements.
#include "first_person_kayo_direct.hpp"

namespace devilution::first_person {

enum class KayoCleanCell : uint8_t { Empty, Open, Wall, Pillar, ArchX, ArchY };
struct KayoCleanGrid {
    int width=0, height=0;
    float ceiling=3;
    bool roof=true;
    std::vector<KayoCleanCell> cells; // row-major, author-provided semantic grid
    std::vector<KayoDirectMaterial> materials; // 0 floor, 1 wall, 2 ceiling, 3 stone, 4 arch
};
using KayoCleanGridProvider=bool (*)(int,int,uint64_t,const TownVolumePalette&,KayoCleanGrid&);

class KayoCleanGeometry {
    using P3=std::array<float,3>;
    KayoDirectScene& out_;
public:
    explicit KayoCleanGeometry(KayoDirectScene& out):out_(out){}
    void Wall(P3 a,P3 b,float z0,float z1,uint16_t material,int axis,float start=0)
    {
        const P3 p0{a[0],a[1],z0},p1{b[0],b[1],z0},p2{b[0],b[1],z1},p3{a[0],a[1],z1};
        const float ua=axis>=0?a[axis]:start;
        const float ub=axis>=0?b[axis]:start+std::hypot(b[0]-a[0],b[1]-a[1]);
        out_.quads.push_back({{p0,p1,p2,p3},{{{ua,-z0},{ub,-z0},{ub,-z1},{ua,-z1}}},material});
    }
    void Flat(float x0,float y0,float x1,float y1,float z,bool up,uint16_t material)
    {
        if(up)out_.quads.push_back({{{{x0,y0,z},{x1,y0,z},{x1,y1,z},{x0,y1,z}}},{{{x0,y0},{x1,y0},{x1,y1},{x0,y1}}},material});
        else out_.quads.push_back({{{{x0,y0,z},{x0,y1,z},{x1,y1,z},{x1,y0,z}}},{{{x0,y0},{x0,y1},{x1,y1},{x1,y0}}},material});
    }
    void Box(float cx,float cy,float half,float z0,float z1,uint16_t material,bool top,bool under)
    {
        const float x0=cx-half,x1=cx+half,y0=cy-half,y1=cy+half;
        Wall({x0,y1,0},{x1,y1,0},z0,z1,material,0);
        Wall({x1,y0,0},{x0,y0,0},z0,z1,material,0);
        Wall({x1,y1,0},{x1,y0,0},z0,z1,material,1);
        Wall({x0,y0,0},{x0,y1,0},z0,z1,material,1);
        if(top)Flat(x0,y0,x1,y1,z1,true,material);
        if(under)Flat(x0,y0,x1,y1,z0,false,material);
    }
    void Flare(float cx,float cy,float h0,float h1,float z0,float z1,uint16_t material,bool top)
    {
        for(const auto& [dx,dy]:{std::pair{0.f,1.f},std::pair{0.f,-1.f},std::pair{1.f,0.f},std::pair{-1.f,0.f}}) {
            const int axis=dx==0?0:1;
            const auto corner=[&](float h,float along,float z){return P3{cx+dx*h-dy*along*h,cy+dy*h+dx*along*h,z};};
            const P3 p0=corner(h0,-1,z0),p1=corner(h0,1,z0),p2=corner(h1,1,z1),p3=corner(h1,-1,z1);
            out_.quads.push_back({{p0,p1,p2,p3},{{{p0[axis],-z0},{p1[axis],-z0},{p2[axis],-z1},{p3[axis],-z1}}},material});
        }
        if(top)Flat(cx-h1,cy-h1,cx+h1,cy+h1,z1,true,material);
        Flat(cx-h0,cy-h0,cx+h0,cy+h0,z0,false,material);
    }
    // Kayo's segmented curved arch underside and face strips; inputs are
    // author-declared span and support thickness, not a game tile classifier.
    void Arch(float a,float b,float c0,float c1,float ceiling,bool alongX)
    {
        const float radius=(b-a)/2,middle=(a+b)/2;
        const float rise=std::min(radius,ceiling*.35f),spring=ceiling*.9f-rise;
        const auto top=[&](float s){const float q=std::clamp((s-middle)/radius,-1.f,1.f);return spring+rise*std::sqrt(1-q*q);};
        const auto point=[&](float s,float c,float z){return alongX?P3{s,c,z}:P3{c,s,z};};
        constexpr int Segments=12;
        for(int i=0;i<Segments;++i) {
            const float s0=a+(b-a)*float(i)/Segments,s1=a+(b-a)*float(i+1)/Segments;
            const float z0=top(s0),z1=top(s1);
            for(float c:{c0,c1})
                out_.quads.push_back({{point(s0,c,z0),point(s1,c,z1),point(s1,c,ceiling),point(s0,c,ceiling)},
                    {{{s0,-z0},{s1,-z1},{s1,-ceiling},{s0,-ceiling}}},1});
            out_.quads.push_back({{point(s0,c0,z0),point(s0,c1,z0),point(s1,c1,z1),point(s1,c0,z1)},
                {{{s0,c0},{s0,c1},{s1,c1},{s1,c0}}},4});
        }
    }
};

inline bool BuildKayoCleanGrid(const KayoCleanGrid& grid,KayoDirectScene& output)
{
    if(grid.width<=0||grid.height<=0||grid.width>128||grid.height>128
        ||grid.cells.size()!=size_t(grid.width)*grid.height||grid.materials.size()!=5
        ||!std::isfinite(grid.ceiling)||grid.ceiling<1||grid.ceiling>12)return false;
    for(const auto& c:grid.cells)if(unsigned(c)>unsigned(KayoCleanCell::ArchY))return false;
    KayoDirectScene staged;staged.materials=grid.materials;
    KayoCleanGeometry mesh(staged);
    const auto at=[&](int x,int y){return x<0||y<0||x>=grid.width||y>=grid.height?KayoCleanCell::Empty:grid.cells[size_t(y)*grid.width+x];};
    const auto walk=[](KayoCleanCell c){return c==KayoCleanCell::Open||c==KayoCleanCell::Pillar||c==KayoCleanCell::ArchX||c==KayoCleanCell::ArchY;};
    const auto support=[](KayoCleanCell c){return c==KayoCleanCell::Wall||c==KayoCleanCell::Pillar;};
    for(int y=0;y<grid.height;++y)for(int x=0;x<grid.width;++x) {
        const float a=float(x),b=float(y),h=grid.ceiling;
        const auto c=at(x,y);
        if(walk(c)) {
            mesh.Flat(a,b,a+1,b+1,0,true,0);
            if(grid.roof)mesh.Flat(a,b,a+1,b+1,h,false,2);
            if(c==KayoCleanCell::Pillar) {
                mesh.Box(a+.5f,b+.5f,.30f,0,h*.10f,3,true,false);
                mesh.Box(a+.5f,b+.5f,.20f,h*.10f,h*.80f,3,false,false);
                mesh.Flare(a+.5f,b+.5f,.20f,.30f,h*.80f,h*.90f,3,false);
                mesh.Box(a+.5f,b+.5f,.30f,h*.90f,h,3,false,false);
            }
            if(c==KayoCleanCell::ArchX||c==KayoCleanCell::ArchY) {
                const bool along=c==KayoCleanCell::ArchX;
                const int dx=along?1:0,dy=along?0:1;
                if(at(x-dx,y-dy)!=c) {
                    int n=1;while(at(x+dx*n,y+dy*n)==c)++n;
                    if(!support(at(x-dx,y-dy))||!support(at(x+dx*n,y+dy*n)))return false;
                    const float start=along?a:b, cross=along?b:a;
                    mesh.Arch(start,start+n,cross+.25f,cross+.75f,h,along);
                }
            }
        } else if(c==KayoCleanCell::Wall) {
            if(walk(at(x,y+1)))mesh.Wall({a,b+1,0},{a+1,b+1,0},0,h,1,0);
            if(walk(at(x,y-1)))mesh.Wall({a+1,b,0},{a,b,0},0,h,1,0);
            if(walk(at(x+1,y)))mesh.Wall({a+1,b+1,0},{a+1,b,0},0,h,1,1);
            if(walk(at(x-1,y)))mesh.Wall({a,b,0},{a,b+1,0},0,h,1,1);
            if(!grid.roof)mesh.Flat(a,b,a+1,b+1,h,true,1);
        }
        if(staged.quads.size()>32500)return false;
    }
    if(staged.quads.empty())return false;
    // The existing converter performs the complete bounded material/mesh
    // validation and atomic world batch publication at the call site.
    output=std::move(staged);return true;
}
} // namespace devilution::first_person
