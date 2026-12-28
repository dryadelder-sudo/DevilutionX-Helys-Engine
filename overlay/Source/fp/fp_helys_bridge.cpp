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

bool BuildKayoRuntimeBatches(const std::map<int,std::vector<fp::CleanQuad>>& groups,
    KayoRuntimeMaterialProvider material,std::vector<KayoWorldInstance>& output)
{
    if(!material||groups.empty()||groups.size()>1024)return false;
    std::vector<KayoWorldInstance> staged;
    KayoDirectScene scene;
    size_t pixelBudget=0,totalQuads=0;
    const auto flush=[&]() {
        if(scene.quads.empty())return true;
        std::vector<KayoWorldInstance> batch;
        if(!BuildKayoDirectScene(scene,batch))return false;
        staged.reserve(staged.size()+batch.size());
        for(auto& b:batch)staged.push_back(std::move(b));
        scene={};return true;
    };
    for(const auto& [key,items]:groups) {
        if(items.empty())continue;
        for(const auto& q:items)if(q.sprite>=0||(q.runtimeMaterial>=0&&q.runtimeMaterial!=key))return false;
        if(items.size()>fp::HelysTerrainQuadLimit-totalQuads)return false;
        totalQuads+=items.size();
        auto pixels=material(key);
        if(!pixels.Valid()||pixels.pixels.size()>8U*1024U*1024U-pixelBudget)return false;
        pixelBudget+=pixels.pixels.size();
        for(size_t offset=0;offset<items.size();) {
            if((scene.materials.size()>=128||scene.quads.size()>=32000)&&!flush())return false;
            KayoDirectMaterial m;m.indexed=pixels;
            const auto slot=uint16_t(scene.materials.size());
            scene.materials.push_back(std::move(m));
            const size_t count=std::min(items.size()-offset,32000-scene.quads.size());
            for(size_t i=0;i<count;++i)scene.quads.push_back(AdaptKayoQuad(items[offset+i],slot));
            offset+=count;
        }
    }
    if(!flush()||staged.empty())return false;
    output=std::move(staged);return true;
}

// Bounded source batches prevent a detailed crest or a large map from
// invalidating an otherwise valid scene at the single-batch triangle limit.
static bool AppendSourceQuads(const std::vector<fp::CleanQuad>& input,size_t count,
    std::vector<KayoWorldInstance>& output)
{
    if(count>input.size()||count>fp::HelysTerrainQuadLimit)return false;
    for(size_t offset=0;offset<count;) {
        const size_t n=std::min(size_t(32000),count-offset);
        std::vector<fp::CleanQuad> chunk(input.begin()+offset,input.begin()+offset+n);
        KayoDirectScene scene;
        std::vector<KayoWorldInstance> batches;
        if(!AdaptKayoArchitecture(chunk,n,1,1,fp::PrepareCleanSampler,scene)
            ||!BuildKayoDirectScene(scene,batches))return false;
        output.reserve(output.size()+batches.size());
        for(auto& batch:batches)output.push_back(std::move(batch));
        offset+=n;
    }
    return true;
}

bool BuildUpstreamKayoTerrain(const std::vector<uint8_t>& transitions, KayoRuntimeMaterialProvider material,
    std::vector<KayoWorldInstance>& output, std::vector<Point>& structures, KayoSourceAdmission& report,
    const ArchitectureCatalog* kit,const TownVolumePalette* palette)
{
    report={};
    if(!fp::IsCleanDungeon()){report.reason="unsupported theme";return false;}
    fp::PrepareHelysCleanDungeon();
    if(transitions.size()!=size_t(MAXDUNX)*MAXDUNY){report.reason="invalid transition grid";return false;}
    // Optional source structures do not own admission of the primary terrain.
    // Stage them separately; protected/conflicting geometry is discarded as
    // a unit, preserving native visual fallbacks and transition ownership.
    std::vector<KayoWorldInstance> structureBatches;
    std::vector<Point> stagedClaims;
    std::vector<KayoWorldInstance> stairBatches;
    std::vector<fp::CleanQuad> quads;
    std::vector<Point> stands;
    std::vector<std::array<float,4>> holes;
    fp::HelysArchitectureSlice slice;
    size_t pillar=kit?kit->size():0;
    if(kit&&palette&&leveltype==DTYPE_CATHEDRAL) {
        for(size_t i=0;i<kit->size();++i)if((*kit)[i].name=="column"&&(*kit)[i].available){pillar=i;break;}
        slice.replacePillars=pillar<kit->size();
    }
    bool geometryReady=false;
    try {
        fp::BuildCleanGeometry(quads,stands,holes,&slice,true,&transitions);
        geometryReady=slice.stairStart<=slice.quadCount&&slice.quadCount<=quads.size();
    } catch(const std::exception&) {}
    report.structures=slice.stairStart;report.stairs=slice.stairCount;
    if(geometryReady&&slice.stairCount&&slice.quadCount>slice.stairStart) {
        try {
            const std::vector<fp::CleanQuad> stairQuads(quads.begin()+slice.stairStart,quads.begin()+slice.quadCount);
            report.stairsAccepted=AppendSourceQuads(stairQuads,stairQuads.size(),stairBatches);
            report.stairReason=report.stairsAccepted?"accepted":"stair material or mesh rejected";
        } catch(const std::exception&) {report.stairReason="stair exception";}
    } else report.stairReason=geometryReady?"no independent stairs":"geometry rejected";
    if(!report.stairsAccepted)stairBatches.clear();
    const auto buildStructures=[&]() {
        if(!geometryReady){report.structureReason="structure geometry rejected";return false;}
        if(slice.stairStart&&!AppendSourceQuads(quads,slice.stairStart,structureBatches)){
            report.structureReason="structure material or batch rejected";return false;
        }
        if(slice.replacePillars) {
            const auto& m=(*kit)[pillar];
            const auto materials=MakeArchitectureMaterials(*palette);
            for(auto p:slice.pillarCells) {
                if(fp::CleanKindAt(p)!=fp::CleanKind::Pillar)continue;
                const double h=fp::CleanCeiling();
                auto mesh=InstantiateArchitectureTransform(*kit,pillar,{p.x+.5,p.y+.5},0,0,
                    {.8/m.width,.8/m.depth,h/m.height},PropPrimitive::Authored,materials);
                if(mesh.faces.empty()){report.structureReason="kit pillar rejected";return false;}
                mesh.architectureModel=-1;
                structureBatches.push_back({std::move(mesh),{}});
            }
        }
        if(kit&&palette) {
            const auto stand=std::find_if(kit->begin(),kit->end(),[](const auto& m){return m.name=="torch_stand"&&m.available;});
            const auto materials=MakeArchitectureMaterials(*palette);
            if(stand!=kit->end()&&stand->width>0&&stand->depth>0&&stand->height>0)for(auto p:stands) {
                if(!InDungeonBounds(p)||transitions[size_t(p.y)*MAXDUNX+p.x]&7
                    ||std::find(slice.pillarCells.begin(),slice.pillarCells.end(),p)!=slice.pillarCells.end())continue;
                auto mesh=InstantiateArchitectureTransform(*kit,size_t(stand-kit->begin()),{p.x+.5,p.y+.5},0,0,
                    {.65/stand->width,.65/stand->depth,1.3/stand->height},PropPrimitive::Authored,materials);
                if(mesh.faces.empty())continue;
                mesh.architectureModel=-1;
                slice.pillarCells.push_back(p);
                structureBatches.push_back({std::move(mesh),{}});
            }
        }
        for(const auto& p:slice.pillarCells) {
            if(!InDungeonBounds(p)||transitions[size_t(p.y)*MAXDUNX+p.x]&7) {
                report.structureReason="structure ownership conflict";return false;
            }
        }
        stagedClaims=std::move(slice.pillarCells);
        report.structureReason="accepted";
        return true;
    };
    try {report.structuresAccepted=buildStructures();}
    catch(const std::exception&) {report.structureReason="structure exception";}
    if(!report.structuresAccepted) {
        structureBatches.clear();stagedClaims.clear();
        // Unrelated stairs remain independently admitted; rejected source
        // stair meshes alone restore their own backing in primary terrain.
    }
    std::vector<fp::CleanQuad> terrain;
    if(!fp::BuildHelysRuntimeTerrain(transitions,terrain,report.stairsAccepted)){
        report.reason="terrain geometry rejected";return false;
    }
    report.terrain=terrain.size();
    std::vector<KayoWorldInstance> batches,special;
    std::map<int,std::vector<fp::CleanQuad>> runtime;
    std::vector<fp::CleanQuad> generic;
    generic.reserve(terrain.size());
    for(const auto& q:terrain) {
        if(q.runtimeMaterial>=0){runtime[q.runtimeMaterial].push_back(q);++report.runtime;}
        else generic.push_back(q);
    }
    if(!generic.empty()&&!AppendSourceQuads(generic,generic.size(),batches)){report.reason="generic terrain material or batch rejected";return false;}
    if(!runtime.empty()) {
        if(!BuildKayoRuntimeBatches(runtime,material,special)) {
            // Recover each surviving live surface separately. Only a
            // rejected group gets a generic source material fallback.
            for(const auto& [key,items]:runtime) {
                std::vector<KayoWorldInstance> group;
                if(!BuildKayoRuntimeBatches({{key,items}},material,group)) {
                    auto fallback=items;
                    for(auto& q:fallback){q.runtimeMaterial=-1;q.darkness=0;}
                    if(!AppendSourceQuads(fallback,fallback.size(),group)){
                        report.reason="runtime and source fallback rejected";return false;
                    }
                    report.runtimeFallback+=items.size();
                }
                for(auto& batch:group)special.push_back(std::move(batch));
            }
        }
        batches.reserve(batches.size()+special.size());
        for(auto& batch:special)batches.push_back(std::move(batch));
    }
    if(batches.empty()){report.reason="empty terrain";return false;}
    report.terrainBatches=batches.size();
    batches.reserve(batches.size()+structureBatches.size()+stairBatches.size());
    for(auto& batch:structureBatches)batches.push_back(std::move(batch));
    for(auto& batch:stairBatches)batches.push_back(std::move(batch));
    output=std::move(batches);
    structures=std::move(stagedClaims);
    report.reason="accepted";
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
