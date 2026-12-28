// Standalone host contract; invented semantic grid, no game asset data.
#include <cstdio>
#include <cstdlib>
#include "fp/fp_dungeon.hpp"

// The engine appfat header overrides assert in Release. These regression
// checks must evaluate their expressions in every build configuration.
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"CHECK failed at %s:%d: %s\n",__FILE__,__LINE__,#expr); std::abort(); } } while(false)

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
    CHECK(BuildHelysTerrainGeometry(3,2,grid,2,true,door,false,q));
    bool lowCap=false, exposedStep=false,doorReveal=false;
    for(const auto& v:q) {
        if(v.surface==CleanSurface::Stone&&v.p[0][2]==1)lowCap=true;
        if(v.surface==CleanSurface::Wall&&v.normal[0]==-1&&v.p[0][0]==1
            &&v.p[0][2]==1)exposedStep=true;
        if(v.surface==CleanSurface::Arch)doorReveal=true;
        if(v.surface==CleanSurface::Floor)
            CHECK(!(v.p[0][0]==2&&v.p[0][1]==0)); // transition hole
    }
    CHECK(lowCap&&exposedStep&&doorReveal);
    CHECK(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q));
    for(const auto& v:q)CHECK(v.surface!=CleanSurface::Ceiling&&v.surface!=CleanSurface::Arch);
    grid[0].cutX=-1;grid[0].cutY=-1;
    CHECK(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q,.2f,.15f));
    bool diagonal=false,cornerFloor=false,base=false,trim=false;
    for(const auto& v:q) {
        if(v.normal[0]<-.5f&&v.normal[1]<-.5f)diagonal=true;
        if(v.surface==CleanSurface::Floor&&v.triangle)cornerFloor=true;
        if(v.surface==CleanSurface::Base)base=true;
        if(v.surface==CleanSurface::Top)trim=true;
    }
    CHECK(diagonal&&cornerFloor&&base&&trim);
    grid[3].kind=CleanKind::Flat;grid[3].runtimeFloorMaterial=17;
    CHECK(BuildHelysTerrainGeometry(3,2,grid,2,false,door,true,q));
    bool runtime=false;
    for(const auto& v:q)if(v.runtimeMaterial==17) {
        runtime=true;CHECK(v.surface==CleanSurface::Floor);
    }
    CHECK(runtime);
    std::vector<HelysGroundCell> ground{{true,0.f},{true,-.3f},{true,0.f},{false,0.f}};
    std::vector<HelysGroundQuad> groundQuads;
    CHECK(BuildHelysGroundGeometry(2,2,ground,groundQuads));
    unsigned floors=0,banks=0;
    for(const auto& v:groundQuads) {
        if(v.quad.normal[2]==1)++floors;
        else {++banks;CHECK(v.owner.x==0&&v.owner.y==0);}
    }
    CHECK(floors==3&&banks==1);
    ground[1].floorHole=true; // native transition owns this aperture
    CHECK(BuildHelysGroundGeometry(2,2,ground,groundQuads));
    CHECK(groundQuads.size()==2);
    for(const auto& v:groundQuads)CHECK(v.quad.normal[2]==1&&v.owner.x==0);

    // A neighbouring chamfer does not hide an exposed full-height edge.
    std::vector<HelysTerrainCell> corners(2);
    for(auto& c:corners){c.present=true;c.kind=CleanKind::Wall;c.height=2;}
    corners[1].cutX=-1;corners[1].cutY=-1;
    corners[1].runtimeFloorMaterial=17;corners[1].runtimeTopMaterial=18;
    CHECK(BuildHelysTerrainGeometry(2,1,corners,2,false,door,false,q));
    bool sharedEdge=false,cutFloor=false,cutTop=false;
    for(const auto& v:q) {
        if(v.normal[0]==1&&v.p[0][0]==1&&v.surface==CleanSurface::Wall)sharedEdge=true;
        if(v.triangle&&v.surface==CleanSurface::Floor&&v.runtimeMaterial==17)cutFloor=true;
        if(v.triangle&&v.surface==CleanSurface::Stone&&v.runtimeMaterial==18)cutTop=true;
    }
    CHECK(sharedEdge&&cutFloor&&cutTop);
    corners[1].cutX=0;corners[1].cutY=0;
    CHECK(BuildHelysTerrainGeometry(2,1,corners,2,false,door,false,q));
    for(const auto& v:q)CHECK(!(v.normal[0]==1&&v.p[0][0]==1&&v.surface==CleanSurface::Wall));
    // Whole-map generation may exceed one direct renderer batch.
    std::vector<HelysTerrainCell> large(256*200);
    for(auto& c:large)c.present=true;
    CHECK(BuildHelysTerrainGeometry(256,200,large,2,true,door,false,q));
    CHECK(q.size()==102400);
    large.resize(256*256);
    for(auto& c:large)c.present=true;
    CHECK(!BuildHelysTerrainGeometry(256,256,large,2,true,door,false,q));
    CHECK(q.size()==102400); // over-budget geometry remains atomic
    HelysTerrainCell stair;
    stair.present=true;stair.kind=CleanKind::Stairs;stair.transition=true;
    ApplyHelysStairTerrain(stair,0,true,true);
    CHECK(stair.floorHole&&stair.transition);
    ApplyHelysStairTerrain(stair,0,false,true);
    CHECK(stair.kind==CleanKind::Wall&&!stair.floorHole&&!stair.transition);
    stair.kind=CleanKind::Stairs;stair.transition=true;stair.floorHole=true;
    ApplyHelysStairTerrain(stair,2,false,true);
    CHECK(stair.kind==CleanKind::Stairs&&stair.floorHole&&stair.transition);
    auto count=q.size();
    CHECK(!BuildHelysTerrainGeometry(2,2,grid,2,false,door,false,q));
    CHECK(q.size()==count); // failed generation must not publish
}
