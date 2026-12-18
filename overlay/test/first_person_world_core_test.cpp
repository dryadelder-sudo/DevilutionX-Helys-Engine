#include "engine/render/first_person_software_mesh.hpp"
#include "engine/render/first_person_qa_grid.hpp"
#include <cassert>
#include <limits>
using namespace devilution::first_person;
struct PixelPoint {int x,y;};
struct TestSurface {
    mutable std::array<uint8_t,64*64> pixels{};
    int w()const{return 64;}
    uint8_t &operator[](PixelPoint p)const{return pixels.at(p.y*64+p.x);}
};
int main(){
    // Shared device-independent controller input: preserve partial movement,
    // normalize diagonals, reject bad axes and bound resume-time camera jumps.
    const auto half=ControllerMoveAxes(.25,-.5);
    assert(half.x==.25 && half.y==-.5);
    const auto diag=ControllerMoveAxes(1,1);
    assert(std::abs(std::hypot(diag.x,diag.y)-1)<1e-12);
    const auto nan=ControllerMoveAxes(std::numeric_limits<double>::quiet_NaN(),1);
    assert(nan.x==0 && nan.y==0);
    const auto aim=ControllerLookDelta(1,0,5000);
    assert(std::abs(aim.x-.135)<1e-12 && aim.y==0);
    const auto still=ControllerLookDelta(0,0,50);
    assert(still.x==0 && still.y==0);

    // A one-tile corridor and a narrow edge block must not be missed by
    // a coarse grid; spacing one includes every valid tile exactly once.
    const auto valid=[](int x,int y){return x==1 || (x==4 && y==3);};
    const auto coarse=BuildQaGrid(5,4,3,valid);
    assert(coarse.size()==3);
    const auto full=BuildQaGrid(5,4,1,valid);
    assert(full.size()==5);
    for(const auto &p:full) assert(valid(Tile(p.x),Tile(p.y)));
    assert(BuildQaGrid(5,4,3,[](int,int){return false;}).empty());
    const auto all=[](int,int){return true;};
    assert(BuildQaGrid(16,16,8,all).size()==4);
    const std::vector<Vec2> issues{{1.5,1.5},{2.5,1.5},{1.5,1.5}};
    const auto refine=BuildQaRefinement(6,6,issues,2,100,all);
    assert(refine.points.size()==20 && !refine.truncated);
    for(size_t a=0;a<refine.points.size();++a) {
        assert(Tile(refine.points[a].x)>=0 && Tile(refine.points[a].x)<5);
        assert(Tile(refine.points[a].y)>=0 && Tile(refine.points[a].y)<4);
        for(size_t b=0;b<a;++b)
            assert(refine.points[a].x!=refine.points[b].x || refine.points[a].y!=refine.points[b].y);
    }
    const auto bounded=BuildQaRefinement(6,6,issues,2,2,all);
    assert(bounded.points.size()==2 && bounded.truncated);
    assert(bounded.points[0].x==1.5 && bounded.points[1].x==2.5);
    const auto corridor=BuildQaRefinement(5,4,issues,2,100,valid);
    assert(corridor.points.size()==5 && !corridor.truncated);
    for(const auto &p:corridor.points) assert(valid(Tile(p.x),Tile(p.y)));
    assert(BuildQaRefinement(6,6,{},2,10,all).points.empty());
    int choice=-1;
    for(int level=0;level<=16;++level) {
        choice=QaNextLevelChoice(choice,16);
        assert(choice==level);
        assert(QaReachedLastLevel(level,choice,16));
        if(level>0) assert(!QaReachedLastLevel(level-1,choice,16));
    }
    assert(QaNextLevelChoice(choice,16)==-1);
    assert(!QaReachedLastLevel(10,-1,16) && QaReachedLastLevel(16,-1,16));
    for (int headings : {4,8,16,32}) {
        assert(QaHeading(0,headings)==0);
        assert(std::abs(QaHeading(headings/2,headings)-Pi)<.00001);
        assert(QaHeading(headings-1,headings)<2*Pi);
    }

    const uint8_t color=42;
    const IndexedMaterialView material{&color,1,1,3};
    const WorldQuad q{{MeshVertex{{2,-.8},0,0,1},MeshVertex{{2,.8},0,1,1},
                      MeshVertex{{2,.8},2,1,0},MeshVertex{{2,-.8},2,0,0}},material};
    unsigned n=0;
    TestSurface out;
    std::vector<float> depth(64*64,std::numeric_limits<float>::infinity());
    const SoftwareMeshView view{{0,0},0,1,32,32,64};
    EmitWorldQuad(q,[&](const WorldTriangle&t){
        assert(t.material.pixels==&color&&t.material.light==3);
        assert(t.vertices[0].position.y==q.vertices[0].position.y);
        assert(t.vertices[1].position.y==(n==0?q.vertices[1].position.y:q.vertices[2].position.y));
        assert(t.vertices[2].height==(n==0?q.vertices[2].height:q.vertices[3].height));
        ++n;
        RasterizeWorldTriangle(out,depth,view,t,[](uint8_t c,int light){return uint8_t(c+light);});
    });
    assert(n==2);
    assert(out.pixels[32*64+32]==45);
    assert(std::abs(depth[32*64+32]-2.0f)<.001f);
    // Transparent pixels must never overwrite color or depth.
    const uint8_t transparent=0;
    WorldQuad t=q;t.material.pixels=&transparent;
    TestSurface empty;
    std::vector<float> untouched(64*64,std::numeric_limits<float>::infinity());
    EmitWorldQuad(t,[&](const WorldTriangle &tri){
        RasterizeWorldTriangle(empty,untouched,view,tri,[](uint8_t c,int){return c;});
    });
    assert(empty.pixels[32*64+32]==0&&std::isinf(untouched[32*64+32]));
    // Reversed winding should still draw, as in Preview 7.5.
    WorldTriangle reversed{{q.vertices[2],q.vertices[1],q.vertices[0]},material};
    RasterizeWorldTriangle(out,depth,view,reversed,[](uint8_t c,int light){return uint8_t(c+light);});
    assert(out.pixels[32*64+32]==45);
}
