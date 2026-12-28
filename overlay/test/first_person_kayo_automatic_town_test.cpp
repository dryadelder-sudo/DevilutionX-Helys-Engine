#include <cassert>
#include "fp/fp_helys_bridge.hpp"
using namespace devilution;
using namespace devilution::first_person;
int main()
{
    constexpr int W=20,H=20;
    std::vector<fp::BuildingFootprintCell> grid(W*H);
    auto at=[&](int x,int y)->auto& {return grid[size_t(x)*H+y];};
    auto fill=[&](int x0,int y0,int x1,int y1){for(int x=x0;x<x1;++x)for(int y=y0;y<y1;++y)at(x,y).solid=true;};
    fill(1,1,4,4);at(1,1).structureHint=true;
    fill(6,1,9,4);at(6,1).structureHint=true;at(7,2).excluded=true; // central protected hole
    fill(11,1,12,8);at(11,1).structureHint=true; // thin wall
    fill(1,9,13,16);at(1,9).structureHint=true; // oversized solid mass
    fill(15,1,18,4); // no structural evidence
    std::vector<fp::AuthoredBuildingSpec> buildings;
    assert(fp::DetectBuildingFootprints(grid,W,H,buildings));
    assert(buildings.size()==1 && buildings[0].x0==1 && buildings[0].y0==1 && buildings[0].x1==4 && buildings[0].y1==4);
    std::array<std::vector<uint8_t>,NumLightingLevels> light;
    for(size_t i=0;i<light.size();++i)light[i].assign(16,uint8_t(i+1));
    auto sampler=[&](fp::CleanSampler& s,fp::CleanSurface,float){s.lit=&light;s.maskU=3;s.maskV=3;s.shift=2;s.scaleU=4;s.scaleV=4;};
    std::vector<KayoWorldInstance> batches;
    std::vector<Point> cells;
    assert(BuildAutomaticKayoTown(grid,W,H,sampler,batches,cells));
    assert(cells.size()==9&&!batches.empty());
    for(const auto p:cells)assert(at(p.x,p.y).solid&&!at(p.x,p.y).excluded);
    for(const auto& batch:batches)for(const auto& face:batch.mesh.faces)for(const auto& v:face.vertices) {
        assert(v.position.x>=.999&&v.position.x<=4.001&&v.position.y>=.999&&v.position.y<=4.001);
    }
    ArchitectureCatalog catalog;
    TownVolumePalette palette{};
    // Independent synthetic triangular model, no stock mesh or game map.
    ArchitectureModel model{ArchitectureKind::Building,1,1,1,{{-.5,-.5,0},{.5,-.5,0},{-.5,.5,1}},{{{0,1,2},0}}};
    catalog.push_back(model);
    std::vector<KayoWorldInstance> modelBatches;std::vector<Point> modelCells;
    assert(BuildAutomaticKayoModelTown(grid,W,H,catalog,palette,modelBatches,modelCells));
    assert(modelBatches.size()==1&&modelCells.size()==9&&modelBatches[0].mesh.faces.size()==1);
    catalog.front().depth=.01;
    assert(!BuildAutomaticKayoModelTown(grid,W,H,catalog,palette,modelBatches,modelCells)&&modelBatches.size()==1);
    const auto oldCount=batches.size();
    auto invalid=[](fp::CleanSampler&,fp::CleanSurface,float){};
    assert(!BuildAutomaticKayoTown(grid,W,H,invalid,batches,cells));
    assert(cells.size()==9&&batches.size()==oldCount);
}
