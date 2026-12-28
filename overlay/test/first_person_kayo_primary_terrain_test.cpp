// Standalone host contract; invented semantic grid, no game asset data.
#include <cassert>
#include "fp/fp_dungeon.hpp"

using namespace devilution::fp;
int main()
{
    std::vector<HelysTerrainCell> grid(6);
    for(auto& c:grid)c.present=true;
    grid[0].kind=CleanKind::Wall;grid[0].height=1;
    grid[1].kind=CleanKind::Wall;grid[1].height=2;
    grid[2].floorHole=true;grid[2].transition=true;
    grid[4].kind=CleanKind::Doorway;grid[4].height=2;grid[4].doorAxis=0;
    std::vector<CleanQuad> q;
    const CleanOpening door{.35f,1.f,false};
    assert(BuildHelysTerrainGeometry(3,2,grid,2,true,door,false,q));
    bool lowCap=false, exposedStep=false,doorReveal=false;
    for(const auto& v:q) {
        if(v.surface==CleanSurface::Stone&&v.p[0][2]==1)lowCap=true;
        if(v.surface==CleanSurface::Wall&&v.normal[0]==-1&&v.p[0][0]==1
            &&v.p[0][2]==1)exposedStep=true;
        if(v.surface==CleanSurface::Arch)doorReveal=true;
        if(v.surface==CleanSurface::Floor)
            assert(!(v.p[0][0]==2&&v.p[0][1]==0)); // transition hole
    }
    assert(lowCap&&exposedStep&&doorReveal);
    assert(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q));
    for(const auto& v:q)assert(v.surface!=CleanSurface::Ceiling&&v.surface!=CleanSurface::Arch);
    grid[0].cutX=-1;grid[0].cutY=-1;
    assert(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q,.2f,.15f));
    bool diagonal=false,cornerFloor=false,base=false,trim=false;
    for(const auto& v:q) {
        if(v.normal[0]<-.5f&&v.normal[1]<-.5f)diagonal=true;
        if(v.surface==CleanSurface::Floor&&v.triangle)cornerFloor=true;
        if(v.surface==CleanSurface::Base)base=true;
        if(v.surface==CleanSurface::Top)trim=true;
    }
    assert(diagonal&&cornerFloor&&base&&trim);
    grid[3].kind=CleanKind::Flat;grid[3].runtimeFloorMaterial=17;
    assert(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q));
    bool runtime=false;
    for(const auto& v:q)if(v.runtimeMaterial==17) {
        runtime=true;assert(v.surface==CleanSurface::Floor);
    }
    assert(runtime);
    std::vector<HelysGroundCell> ground{{true,0.f},{true,-.3f},{true,0.f},{false,0.f}};
    std::vector<HelysGroundQuad> groundQuads;
    assert(BuildHelysGroundGeometry(2,2,ground,groundQuads));
    unsigned floors=0,banks=0;
    for(const auto& v:groundQuads) {
        if(v.quad.normal[2]==1)++floors;
        else {++banks;assert(v.owner.x==0&&v.owner.y==0);}
    }
    assert(floors==3&&banks==1);
    auto count=q.size();
    assert(!BuildHelysTerrainGeometry(2,2,grid,2,false,door,false,q));
    assert(q.size()==count); // failed generation must not publish
}
