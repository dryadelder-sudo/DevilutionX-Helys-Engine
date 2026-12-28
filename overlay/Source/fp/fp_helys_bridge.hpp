#pragma once

// Helys bridge for the actual Kayo CleanQuad producer. No model extraction,
// art reconstruction, map data, camera replacement or software framebuffer
// transfer. Bounds and ownership are validated before publication.
#include "engine/render/first_person_kayo_direct.hpp"
#include "fp/fp_dungeon.hpp"
#include "fp/fp_buildings.hpp"
#include <istream>

namespace devilution::first_person {

// Adapt the real upstream surface samplers, choosing the highest available
// mip that fits the shared direct scene material budget. Preserve repeat
// sizes and the producer's complete light rows.
template<class Prepare>
bool AdaptKayoArchitecture(const std::vector<fp::CleanQuad>& input, size_t count,
    float sourceCeiling, float targetCeiling, Prepare prepare, KayoDirectScene& out)
{
    if (!count || count > input.size() || count > 32500
        || !std::isfinite(sourceCeiling) || !std::isfinite(targetCeiling)
        || sourceCeiling <= 0 || targetCeiling <= 0) return false;
    constexpr size_t SurfaceCount=static_cast<size_t>(fp::CleanSurface::Count);
    std::array<int,SurfaceCount> slots{};
    slots.fill(-1);
    size_t used=0;
    for(size_t i=0;i<count;++i) {
        const auto& q=input[i];
        const size_t slot=static_cast<size_t>(q.surface);
        if(slot>=SurfaceCount||q.sprite>=0||q.runtimeMaterial>=0) return false;
        if(slots[slot]<0) slots[slot]=int(used++);
    }
    KayoDirectScene staged;
    staged.materials.resize(used);
    const size_t perMaterial=8U*1024U*1024U/used;
    for(size_t slot=0;slot<SurfaceCount;++slot) {
        if(slots[slot]<0)continue;
        bool accepted=false;
        for(float footprint=.001f;footprint<=8.f;footprint*=2.f) {
            fp::CleanSampler sampler;
            prepare(sampler,static_cast<fp::CleanSurface>(slot),footprint);
            if(!sampler.lit || sampler.maskU<0 || sampler.maskU>=2048
                || sampler.maskV<0 || sampler.maskV>=2048) return false;
            const size_t bytes=size_t(sampler.maskU+1)*(sampler.maskV+1)*sampler.lit->size();
            if(bytes>perMaterial)continue;
            if(!AdaptKayoSampler(sampler,staged.materials[size_t(slots[slot])]))return false;
            accepted=true;break;
        }
        if(!accepted)return false;
    }
    const float zScale=targetCeiling/sourceCeiling;
    staged.quads.reserve(count);
    for(size_t i=0;i<count;++i) {
        const auto& q=input[i];
        auto direct=AdaptKayoQuad(q,uint16_t(slots[size_t(q.surface)]));
        // Align the original generator's height datum to the shared Helys
        // base surface height; horizontal coordinates and UVs are untouched.
        for(auto& p:direct.p) p[2]*=zScale;
        staged.quads.push_back(direct);
    }
    out=std::move(staged);
    return true;
}

// Local, author-supplied town footprints and palette indices. The layout
// signature prevents unintentionally applying a file to a different world.
bool ReadKayoAuthoredTown(std::istream& input, uint64_t expectedLayout,
    int width, int height, std::vector<KayoWorldInstance>& output,
    std::vector<Point>& footprintCells);

// The actual Kayo source footprint detector and convex wall/roof bodies
// operate on generic semantic input. Caller supplies a safe material sampler.
template<class Prepare>
bool BuildAutomaticKayoTown(const std::vector<fp::BuildingFootprintCell>& grid,
    int width,int height,Prepare prepare,std::vector<KayoWorldInstance>& output,
    std::vector<Point>& footprintCells)
{
    std::vector<fp::AuthoredBuildingSpec> buildings;
    if(!fp::DetectBuildingFootprints(grid,width,height,buildings))return false;
    std::vector<fp::CleanQuad> quads;
    std::vector<Point> cells;
    for(const auto &spec:buildings) {
        const auto first=quads.size();
        if(!fp::BuildAuthoredBuildingGeometry(spec,quads))return false;
        // Generic credited timber for roof surfaces, stone for walls.
        for(size_t i=first;i<quads.size();++i)
            if(quads[i].surface==fp::CleanSurface::Top)quads[i].surface=fp::CleanSurface::Wood;
        for(int x=spec.x0;x<spec.x1;++x)for(int y=spec.y0;y<spec.y1;++y)cells.push_back({x,y});
    }
    KayoDirectScene scene;
    std::vector<KayoWorldInstance> batches;
    if(!AdaptKayoArchitecture(quads,quads.size(),1,1,prepare,scene)
        ||!BuildKayoDirectScene(scene,batches))return false;
    output=std::move(batches);footprintCells=std::move(cells);
    return true;
}

// Runtime material adapter only: the caller resolves an already-loaded
// material by opaque key. No source geometry or artwork is manufactured here.
using KayoRuntimeMaterialProvider=PropMaterialAtlas (*)(int key);
bool BuildKayoRuntimeBatches(const std::map<int,std::vector<fp::CleanQuad>>& groups,
    KayoRuntimeMaterialProvider material,std::vector<KayoWorldInstance>& output);

struct KayoSourceAdmission {
    const char* reason="not attempted";
    size_t terrain=0, structures=0, runtime=0, stairs=0;
};
bool BuildUpstreamKayoTerrain(const std::vector<uint8_t>& transitions, KayoRuntimeMaterialProvider material,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& structures, KayoSourceAdmission& report);

bool BuildUpstreamKayoArchitecture(float targetCeiling,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& pillarCells);

} // namespace devilution::first_person
