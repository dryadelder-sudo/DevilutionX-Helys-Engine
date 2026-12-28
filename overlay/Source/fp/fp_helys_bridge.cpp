#include "fp/fp_helys_bridge.hpp"

#include "levels/gendung.h"
#include "fp/fp_hell.hpp"

namespace devilution::first_person {

bool ReadKayoAuthoredTown(std::istream& input, uint64_t expectedLayout,
    int width, int height, std::vector<KayoWorldInstance>& output,
    std::vector<Point>& footprintCells)
{
    if(!expectedLayout||width<=0||height<=0||width>256||height>256)return false;
    std::string magic;uint64_t layout=0;size_t count=0;
    if(!(input>>magic>>layout>>count)||magic!="KBT1"||layout!=expectedLayout||!count||count>128)return false;
    std::vector<uint8_t> claimed(size_t(width)*height);
    std::vector<Point> cells;
    KayoDirectScene scene;
    std::array<int,256> materials{};materials.fill(-1);
    const auto material=[&](int color) {
        auto &slot=materials[size_t(color)];
        if(slot<0) {
            slot=int(scene.materials.size());
            KayoDirectMaterial m;
            m.indexed={1,1,{uint8_t(color)}};
            scene.materials.push_back(std::move(m));
        }
        return uint16_t(slot);
    };
    for(size_t i=0;i<count;++i) {
        fp::AuthoredBuildingSpec spec;
        int ridge=0,wall=0,roof=0;
        if(!(input>>spec.x0>>spec.y0>>spec.x1>>spec.y1>>spec.eave>>spec.rise>>spec.overhang>>ridge>>wall>>roof)
            ||spec.x0<0||spec.y0<0||spec.x1>width||spec.y1>height||ridge<0||ridge>1
            ||wall<1||wall>255||roof<1||roof>255)return false;
        spec.ridgeAlongX=ridge!=0;
        std::vector<fp::CleanQuad> quads;
        if(!fp::BuildAuthoredBuildingGeometry(spec,quads))return false;
        for(int x=spec.x0;x<spec.x1;++x)for(int y=spec.y0;y<spec.y1;++y) {
            auto &used=claimed[size_t(x)*height+y];
            if(used)return false;
            used=1;cells.push_back({x,y});
        }
        const auto w=material(wall),r=material(roof);
        for(const auto& q:quads)scene.quads.push_back(AdaptKayoQuad(q,q.surface==fp::CleanSurface::Top?r:w));
    }
    input>>std::ws;if(!input.eof())return false;
    std::vector<KayoWorldInstance> batches;
    if(!BuildKayoDirectScene(scene,batches))return false;
    output=std::move(batches);footprintCells=std::move(cells);
    return true;
}

bool BuildUpstreamKayoTerrain(const std::vector<uint8_t>& transitions,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& structures)
{
    if(!fp::IsCleanDungeon())return false;
    fp::PrepareHelysCleanDungeon();
    std::vector<fp::CleanQuad> terrain,quads;
    std::vector<Point> stands;
    std::vector<std::array<float,4>> holes;
    fp::HelysArchitectureSlice slice;
    if(!fp::BuildHelysRuntimeTerrain(transitions,terrain))return false;
    fp::BuildCleanGeometry(quads,stands,holes,&slice,true);
    KayoDirectScene scene;
    std::vector<KayoWorldInstance> batches,extra;
    if(!AdaptKayoArchitecture(terrain,terrain.size(),1,1,fp::PrepareCleanSampler,scene)
        ||!BuildKayoDirectScene(scene,batches))return false;
    if(slice.quadCount) {
        if(!AdaptKayoArchitecture(quads,slice.quadCount,1,1,fp::PrepareCleanSampler,scene)
            ||!BuildKayoDirectScene(scene,extra))return false;
        batches.reserve(batches.size()+extra.size());
        for(auto& batch:extra)batches.push_back(std::move(batch));
    }
    output=std::move(batches);
    structures=std::move(slice.pillarCells);
    return true;
}

bool BuildUpstreamKayoArchitecture(float targetCeiling,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& pillarCells)
{
    // Generic architecture for each dungeon theme; the town accepts
    // user-authored local world providers instead of inferred stock buildings.
    if (!fp::IsCleanDungeon()) return false;
    fp::PrepareHelysCleanDungeon();
    std::vector<fp::CleanQuad> quads;
    std::vector<Point> stands;
    std::vector<std::array<float,4>> holes;
    fp::HelysArchitectureSlice slice;
    fp::BuildCleanGeometry(quads,stands,holes,&slice);
    KayoDirectScene scene;
    if(!AdaptKayoArchitecture(quads,slice.quadCount,leveltype == DTYPE_HELL ? fp::HellWallTop() : fp::CleanCeiling(),
        targetCeiling,fp::PrepareCleanSampler,scene)) return false;
    std::vector<KayoWorldInstance> batches;
    if(!BuildKayoDirectScene(scene,batches))return false;
    output=std::move(batches);
    pillarCells=std::move(slice.pillarCells);
    return true;
}
} // namespace devilution::first_person
