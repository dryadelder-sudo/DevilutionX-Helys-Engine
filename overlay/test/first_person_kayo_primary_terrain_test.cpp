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
    auto count=q.size();
    assert(!BuildHelysTerrainGeometry(2,2,grid,2,false,door,false,q));
    assert(q.size()==count); // failed generation must not publish
}
