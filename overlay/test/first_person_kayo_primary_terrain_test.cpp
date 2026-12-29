// Standalone host contract; invented semantic grid, no game asset data.
#include <cstdio>
#include <cstdlib>
#include "fp/fp_helys_bridge.hpp"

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
    // Two neighbouring liquid cells share one recessed surface; only the
    // exposed dry shoreline has a bank, and a transition has no liquid hole.
    std::vector<HelysTerrainCell> pool(4);
    for(auto& c:pool)c.present=true;
    for(int i:{1,2}) {
        pool[i].kind=CleanKind::Flat;pool[i].runtimeFloorMaterial=17;
        pool[i].liquidDepth=.125f;pool[i].liquidGlow=3;
    }
    pool[3].transition=true;pool[3].floorHole=true;
    CHECK(BuildHelysTerrainGeometry(4,1,pool,2,false,door,false,q));
    unsigned liquidFaces=0,shoreFaces=0,crustFaces=0;
    bool inset=false,warped=false;
    std::array<std::array<float,2>,2> firstUV{},secondUV{};
    std::array<bool,2> firstSeen{},secondSeen{};
    for(const auto& v:q) {
        if(v.runtimeMaterial==17){
            ++liquidFaces;CHECK(v.sourceLiquid&&v.darkness==-3);
            for(unsigned i=0;i<(v.triangle?3:4);++i) {
                const auto& p=v.p[i];
                CHECK(p[2]==-.125f&&p[0]>=1&&p[0]<=3);
                warped|=v.uv[i][0]!=p[0]||v.uv[i][1]!=p[1];
                if(p[0]==2&&(p[1]==0||p[1]==1)){
                    const auto y=unsigned(p[1]);
                    if(v.triangle){firstUV[y]=v.uv[i];firstSeen[y]=true;}
                    else {secondUV[y]=v.uv[i];secondSeen[y]=true;}
                }
            }
        }
        if(v.surface==CleanSurface::Stone){
            if(v.sourceShore) {
                ++shoreFaces;CHECK(!v.triangle);
                for(const auto& p:v.p){
                    CHECK(p[0]>=1&&p[0]<=1.15f&&p[1]>=0&&p[1]<=1);
                    CHECK(p[2]==0||p[2]==-.125f);inset|=p[0]>1;
                }
            } else {++crustFaces;CHECK(v.triangle&&v.normal[2]==1&&v.p[0][2]==0);}
        }
    }
    CHECK(liquidFaces==8&&shoreFaces==4&&crustFaces==6&&inset&&warped);
    CHECK(firstSeen[0]&&firstSeen[1]&&secondSeen[0]&&secondSeen[1]&&firstUV==secondUV);
    pool[1].liquidGlow=9;
    const auto oldPool=q.size();
    CHECK(!BuildHelysTerrainGeometry(4,1,pool,2,false,door,false,q)&&q.size()==oldPool);

    // Check theme-independent stairs: both axes/directions, descending and
    // ascending flights, plus a spiral, each bounded by the live rectangle.
    for(bool up:{false,true})for(bool y:{false,true})for(bool reverse:{false,true}) {
        HelysFlight f{2,3,4,6,up,y,reverse,false,true};
        CHECK(BuildHelysTransitionFlight(f,q));
        unsigned treads=0;float low=100,high=-100;
        for(const auto& v:q) {
            if(v.normal[2]>.99f){++treads;CHECK(v.surface==CleanSurface::Wood);}
            for(const auto& p:v.p){
                CHECK(p[0]>=2&&p[0]<=4&&p[1]>=3&&p[1]<=6);
                low=std::min(low,p[2]);high=std::max(high,p[2]);
            }
        }
        CHECK(treads==12&&std::abs(low-(up?0.f:-1.8f))<.001f&&std::abs(high-(up?2.4f:0.f))<.001f);
    }
    HelysFlight spiral{2,3,3,4,true,false,false,true,false};
    for(bool up:{false,true})for(bool y:{false,true})for(bool reverse:{false,true}) {
        spiral.up=up;spiral.alongY=y;spiral.reverse=reverse;
        CHECK(BuildHelysTransitionFlight(spiral,q));
        unsigned treads=0;
        std::array<unsigned,12> heights{};
        for(const auto& v:q) {
            if(v.normal[2]>.99f){
                ++treads;
                const auto index=int(std::lround(v.p[0][2]/(up?2.4f:-1.8f)*12))-1;
                CHECK(index>=0&&index<12);++heights[index];
                // At each tread endpoint the central column shares the
                // exact same XY vertex, including the ring closure.
                for(const auto& p:v.p)if(std::hypot(p[0]-2.5f,p[1]-3.5f)<.12f){
                    bool shared=false;
                    for(const auto& wall:q)if(wall.normal[2]==0)
                        for(const auto& w:wall.p)shared|=(p[0]==w[0]&&p[1]==w[1]);
                    CHECK(shared);
                }
            }
            for(const auto& p:v.p)CHECK(p[0]>=2&&p[0]<=3&&p[1]>=3&&p[1]<=4);
        }
        CHECK(treads==24);
        for(auto n:heights)CHECK(n==2);
    }
    // Admission into the same renderer-neutral direct scene, including the
    // complete per-face source mip/light-row contract.
    using namespace devilution;
    using namespace devilution::first_person;
    std::array<std::vector<uint8_t>,NumLightingLevels> light;
    for(size_t i=0;i<light.size();++i)light[i].assign(16,uint8_t(i+1));
    auto prepare=[&](CleanSampler& s,CleanSurface,float){s.lit=&light;s.maskU=3;s.maskV=3;s.shift=2;s.scaleU=4;s.scaleV=4;};
    KayoDirectScene scene;
    CHECK(AdaptKayoArchitecture(q,q.size(),1,1,prepare,scene));
    std::vector<KayoWorldInstance> batches;
    CHECK(BuildKayoDirectScene(scene,batches));
    unsigned faces=0;
    for(const auto& batch:batches)for(const auto& f:batch.mesh.faces) {
        ++faces;CHECK(f.kayoFiltered&&f.bakedLightRows==NumLightingLevels);
        const auto level=KayoFaceLight(f,NumLightingLevels,[](double x,double y){return x+y;});
        CHECK(batch.mesh.MaterialForFace(f,level).light==0);
    }
    CHECK(faces==q.size()*2);
    spiral.x1=spiral.x0;
    const auto flightCount=q.size();
    CHECK(!BuildHelysTransitionFlight(spiral,q)&&q.size()==flightCount);
    auto count=q.size();
    CHECK(!BuildHelysTerrainGeometry(2,2,grid,2,false,door,false,q));
    CHECK(q.size()==count); // failed generation must not publish
}
