#pragma once

// Helys bridge for the actual Kayo CleanQuad producer. No model extraction,
// art reconstruction, map data, camera replacement or software framebuffer
// transfer. Bounds and ownership are validated before publication.
#include "engine/render/first_person_kayo_direct.hpp"
#include "fp/fp_dungeon.hpp"
#include "fp/fp_buildings.hpp"
#include <istream>

namespace devilution::first_person {

// Adapt real upstream surface mip chains and lighting rows, choosing the
// highest atlas base that fits the shared material budget. Preserve repeat
// periods and select mip per fragment in both renderers.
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
                || sampler.maskV<0 || sampler.maskV>=2048
                || sampler.scaleU<=0||sampler.scaleV<=0||!std::isfinite(sampler.scaleU)||!std::isfinite(sampler.scaleV))return false;
            const int w=sampler.maskU+1,h=sampler.maskV+1,base=std::max(w,h);
            if(base>256||base<4||(base&(base-1))!=0)continue;
            const int packedHeight=2*base-4;
            if(size_t(base)*packedHeight*sampler.lit->size()>perMaterial)continue;
            KayoDirectMaterial material;
            material.tilesAcross=double(w)/sampler.scaleU;material.tilesDown=double(h)/sampler.scaleV;material.filtered=true;
            material.lightRows.resize(sampler.lit->size());
            for(auto& row:material.lightRows)row={base,packedHeight,std::vector<uint8_t>(size_t(base)*packedHeight)};
            // Sample each original lighting row at the original mip levels.
            // Non-square source levels are represented in a square normalized
            // atlas; repeat periods remain the original world-space periods.
            for(int level=0,n=base;n>=4;++level,n>>=1) {
                fp::CleanSampler mip=sampler;
                if(level)prepare(mip,static_cast<fp::CleanSurface>(slot),
                    .76f*float(1<<level)/sampler.scaleU);
                if(!mip.lit||mip.maskU<0||mip.maskU>=2048||mip.maskV<0||mip.maskV>=2048
                    ||mip.lit->size()!=material.lightRows.size())return false;
                const int mw=mip.maskU+1,mh=mip.maskV+1,off=KayoMipOffset(level,base);
                for(size_t row=0;row<material.lightRows.size();++row) {
                    const auto& src=(*mip.lit)[row];if(src.size()!=size_t(mw)*mh)return false;
                    auto& dst=material.lightRows[row].pixels;
                    for(int y=0;y<n;++y)for(int x=0;x<n;++x)
                        dst[size_t(off+y)*base+x]=src[size_t(y*mh/n)*mw+x*mw/n];
                }
            }
            material.indexed=material.lightRows.front();
            staged.materials[size_t(slots[slot])]=std::move(material);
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
bool BuildKayoFootprintGeometry(const std::vector<fp::AuthoredBuildingSpec>& buildings,
    Prepare prepare,std::vector<KayoWorldInstance>& output,std::vector<Point>& footprintCells)
{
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

template<class Prepare>
bool BuildAutomaticKayoTown(const std::vector<fp::BuildingFootprintCell>& grid,
    int width,int height,Prepare prepare,std::vector<KayoWorldInstance>& output,
    std::vector<Point>& footprintCells)
{
    std::vector<fp::AuthoredBuildingSpec> buildings;
    return fp::DetectBuildingFootprints(grid,width,height,buildings)
        &&BuildKayoFootprintGeometry(buildings,prepare,output,footprintCells);
}

// Use an independently-authored house catalog as geometry for the same
// semantic footprints. Selection is based on proportions (not names, tile
// IDs or art). Fit within the claimed rectangle; native collision still owns
// gameplay. Any invalid instance rejects the batch before claims are made.
inline bool BuildKayoModelFootprints(const std::vector<fp::AuthoredBuildingSpec>& buildings,
    const ArchitectureCatalog& catalog,const TownVolumePalette& palette,
    std::vector<KayoWorldInstance>& output,std::vector<Point>& footprintCells,
    std::vector<fp::AuthoredBuildingSpec>* missed=nullptr)
{
    std::vector<KayoWorldInstance> staged;std::vector<Point> cells;
    auto materials=MakeArchitectureMaterials(palette);
    size_t total=0;
    for(const auto& spec:buildings) {
        const double w=spec.x1-spec.x0,d=spec.y1-spec.y0;
        size_t best=catalog.size();double score=1e9;bool rotate=false;
        for(size_t i=0;i<catalog.size();++i)for(bool r:{false,true}) {
            const auto& m=catalog[i];if(!m.available||m.width<=0||m.depth<=0||m.height<=0)continue;
            const double mw=r?m.depth:m.width,md=r?m.width:m.depth;
            const double vertical=std::abs(std::log((spec.eave+spec.rise)/std::max(.01,m.height*std::min(w/mw,d/md))));
            const double ratio=std::abs(std::log((w/d)/(mw/md)))+.25*vertical;
            if(ratio<score){score=ratio;best=i;rotate=r;}
        }
        if(best==catalog.size()||score>2.0){if(missed)missed->push_back(spec);continue;}
        const auto& m=catalog[best];
        if(m.faces.empty()||m.faces.size()>65000-total){if(missed)missed->push_back(spec);continue;}
        const double sx=(rotate?d:w)/m.width,sy=(rotate?w:d)/m.depth;
        const double sz=std::min({sx,sy,26.0/m.height});
        auto mesh=InstantiateArchitectureTransform(catalog,best,{spec.x0+w*.5,spec.y0+d*.5},0,rotate?90.:0.,
            {sx,sy,sz},PropPrimitive::Authored,materials);
        if(mesh.faces.empty()||mesh.faces.size()>65000-total){if(missed)missed->push_back(spec);continue;}
        total+=mesh.faces.size();mesh.architectureModel=-1;
        staged.push_back({std::move(mesh),{}});
        for(int x=spec.x0;x<spec.x1;++x)for(int y=spec.y0;y<spec.y1;++y)cells.push_back({x,y});
    }
    if(staged.empty())return false;
    output=std::move(staged);footprintCells=std::move(cells);return true;
}

inline bool BuildAutomaticKayoModelTown(const std::vector<fp::BuildingFootprintCell>& grid,
    int width,int height,const ArchitectureCatalog& catalog,const TownVolumePalette& palette,
    std::vector<KayoWorldInstance>& output,std::vector<Point>& footprintCells)
{
    std::vector<fp::AuthoredBuildingSpec> buildings;
    return fp::DetectBuildingFootprints(grid,width,height,buildings)
        &&BuildKayoModelFootprints(buildings,catalog,palette,output,footprintCells);
}

struct KayoTownReport {
    size_t landmarkModels=0,decorations=0,houseModels=0,generatedHouses=0,uncoveredHouses=0;
};

// Detect once: never split a rejected model's footprint into smaller houses.
// Keep successful model instances when procedural material admission fails.
template<class Prepare>
bool ComposeKayoTownHouses(const std::vector<fp::BuildingFootprintCell>& grid,
    int width,int height,const ArchitectureCatalog& catalog,const TownVolumePalette& palette,
    Prepare prepare,std::vector<KayoWorldInstance>& output,std::vector<Point>& footprintCells,
    KayoTownReport& report)
{
    std::vector<fp::AuthoredBuildingSpec> specs,missed;
    if(!fp::DetectBuildingFootprints(grid,width,height,specs))return false;
    std::vector<KayoWorldInstance> models,procedural;
    std::vector<Point> modelCells,proceduralCells;
    BuildKayoModelFootprints(specs,catalog,palette,models,modelCells,&missed);
    report.houseModels=models.size();
    if(!missed.empty()&&BuildKayoFootprintGeometry(missed,prepare,procedural,proceduralCells))
        report.generatedHouses=missed.size();
    report.uncoveredHouses=missed.size()-report.generatedHouses;
    if(models.empty()&&procedural.empty())return false;
    for(auto& batch:models)output.push_back(std::move(batch));
    for(auto& batch:procedural)output.push_back(std::move(batch));
    footprintCells.insert(footprintCells.end(),modelCells.begin(),modelCells.end());
    footprintCells.insert(footprintCells.end(),proceduralCells.begin(),proceduralCells.end());
    return true;
}

// Adapt Kayo's independently authored model placement records to the already
// loaded town. These are render transforms, not generated level or collision data.
// Admit only when live native occupancy confirms the expected model footprint.
struct KayoLandmarkPlacement {
    const char* name; int x0,y0,x1,y1; double left,right,top,bottom,zScale,eave,above; bool flip;
};
inline bool BuildKayoTownLandmarks(const std::vector<fp::BuildingFootprintCell>& grid,int width,int height,
    const ArchitectureCatalog& catalog,const TownVolumePalette& palette,std::vector<KayoWorldInstance>& output,
    std::vector<Point>& footprintCells,const std::vector<uint8_t>* existingClaims=nullptr,
    KayoTownReport* report=nullptr)
{
    // Kayo-b/DevilutionX1p Source/fp/fp_buildings.cpp: Landmarks (SUL 1.0),
    // use only the replacement mesh transform; never project native artwork.
    static constexpr KayoLandmarkPlacement placements[] = {
        {"cottage_long",45,42,55,46,45.64,55.34,42.09,46.45,.931,100,.931,true},
        {"farnham",67,78,73,82,67.59,73.30,78.04,82.41,.919,100,.919,true},
        {"gillian",37,64,43,68,37.64,43.34,64.09,68.45,.950,100,.950,true},
        {"ogden",48,56,56,64,48.95,56.60,56.61,64.50,.934,100,.934,true},
        {"pepin",48,74,55,81,48.31,55.01,74.38,81.02,.687,100,.687,true},
        {"cottage_small",25,48,30,53,25.78,30.90,48.48,53.39,.875,100,.875,true},
        {"cottage_tall",69,66,74,73,69.74,74.86,66.35,73.25,.881,100,.881,true},
        {"smithy",60,56,70,64,60.17,70.87,56.78,64.08,1.59,1,.60,true},
        {"fountain",59,69,61,71,59.65,61.46,69.75,71.53,.643,100,.643,true},
        {"church",19,14,31,29,19.78,32.22,14.31,30.19,.85,100,.85,true},
        {"mausoleum",48,18,50,21,48,51,18,22,1,100,1,false},
        {"adria",74,16,79,21,74.519,79.041,16.571,20.951,.875,100,.875,true},
        {"cauldron",81,18,83,19,81.537,83.367,18.464,19.434,.956,100,.956,true},
    };
    if(width<=0||height<=0||grid.size()!=size_t(width)*height
        ||(existingClaims&&existingClaims->size()!=grid.size()))return false;
    std::vector<KayoWorldInstance> staged;std::vector<Point> cells;std::vector<uint8_t> claimed(grid.size());
    const auto materials=MakeArchitectureMaterials(palette);
    for(const auto& place:placements) {
        if(place.x0<0||place.y0<0||place.x1>=width||place.y1>=height)continue;
        auto it=std::find_if(catalog.begin(),catalog.end(),[&](const auto& m){return m.name==place.name&&m.available;});
        if(it==catalog.end())continue;
        int witness=0,total=0;bool overlaps=false;std::vector<Point> owned;
        for(int x=place.x0;x<=place.x1;++x)for(int y=place.y0;y<=place.y1;++y) {
            size_t k=size_t(x)*height+y;const auto& cell=grid[k];++total;
            if(!cell.excluded&&(cell.solid||cell.structureHint))++witness;
            if(claimed[k]||(existingClaims&&(*existingClaims)[k]))overlaps=true;
            if(cell.solid&&!cell.excluded&&!claimed[k])owned.push_back({x,y});
        }
        if(overlaps||witness*4<total||owned.empty())continue;
        ArchitectureCatalog single{*it};auto& m=single.front();
        const auto raw=m.sourceMax-m.sourceMin;const double rawHorizontal=std::max(raw.x,raw.y);
        if(rawHorizontal<=0||m.width<=0||m.depth<=0)continue;
        const auto zMap=[&](double z){return z<=place.eave?z*place.zScale:place.eave*place.zScale+(z-place.eave)*place.above;};
        const double base=zMap(m.sourceMin.z),top=zMap(m.sourceMax.z);
        for(auto& p:m.vertices){if(place.flip)p.y=-p.y;p.z=zMap(p.z*rawHorizontal+m.sourceMin.z)-base;}
        if(place.flip)for(auto& face:m.faces)std::swap(face.vertex[1],face.vertex[2]);
        m.height=top-base;
        auto mesh=InstantiateArchitectureTransform(single,0,{(place.left+place.right)/2,(place.top+place.bottom)/2},base,0,
            {(place.right-place.left)/m.width,(place.bottom-place.top)/m.depth,1},PropPrimitive::Authored,materials);
        if(mesh.faces.empty())continue;
        mesh.architectureModel=-1;
        mesh.townLampAnchor=it->name=="ogden"||it->name=="smithy"||it->name=="church";
        BuildTownLampProbes(mesh);
        for(auto p:owned){claimed[size_t(p.x)*height+p.y]=1;cells.push_back(p);}
        staged.push_back({std::move(mesh),{}});
        if(report) {
            if(it->name=="fountain"||it->name=="cauldron")++report->decorations;
            else ++report->landmarkModels;
        }
    }
    if(staged.empty())return false;
    output=std::move(staged);footprintCells=std::move(cells);return true;
}

// Runtime material adapter only: the caller resolves an already-loaded
// material by opaque key. No source geometry or artwork is manufactured here.
using KayoRuntimeMaterialProvider=PropMaterialAtlas (*)(int key);
bool BuildKayoRuntimeBatches(const std::map<int,std::vector<fp::CleanQuad>>& groups,
    KayoRuntimeMaterialProvider material,std::vector<KayoWorldInstance>& output);

struct KayoSourceAdmission {
    const char* reason="not attempted";
    const char* structureReason="not attempted";
    bool structuresAccepted=false,stairsAccepted=false;
    size_t terrain=0, structures=0, runtime=0, stairs=0, terrainBatches=0, runtimeFallback=0;
    const char* stairReason="not attempted";
};
bool BuildUpstreamKayoTerrain(const std::vector<uint8_t>& transitions, KayoRuntimeMaterialProvider material,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& structures, KayoSourceAdmission& report,
    const ArchitectureCatalog* kit=nullptr,const TownVolumePalette* palette=nullptr);

bool BuildUpstreamKayoArchitecture(float targetCeiling,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& pillarCells);

} // namespace devilution::first_person
