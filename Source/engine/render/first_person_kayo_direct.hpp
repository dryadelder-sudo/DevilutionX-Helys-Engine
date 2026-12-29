#pragma once

// Renderer-neutral direct input for an authorized local geometry producer.
// Shape follows the generic quad output of Kayo's CleanQuad API, not a game
// map or model format. Coordinates are already world tiles: no fitting,
// recentering, primitive generation, asset lookup or export is performed.
#include "first_person_kayo_world.hpp"
#include "first_person_kayo_filter.hpp"

namespace devilution::first_person {

struct KayoDirectMaterial {
    PropMaterialAtlas indexed;
    double tilesAcross=1,tilesDown=1;
    std::vector<PropMaterialAtlas> lightRows; // optional producer-provided prelit rows
    bool filtered=false;
};
struct KayoDirectQuad {
    std::array<std::array<float,3>,4> p{};
    std::array<std::array<float,2>,4> uv{};
    uint16_t material=0;
    float darkness=0;
    bool triangle=false;
    bool sky=false; // always excluded, Helys retains its own sky
    bool sourceLiquid=false,sourceShore=false;
};
struct KayoDirectScene {
    std::vector<KayoDirectMaterial> materials;
    std::vector<KayoDirectQuad> quads;
};

// A linked local provider can submit already produced world geometry in
// memory. No pack conversion or per-tile binding is needed. Provider must
// only submit input it is authorized to use; there is no stock provider here.
using KayoSceneProvider=bool (*)(int,int,uint64_t,const TownVolumePalette&,KayoDirectScene&);

// A source module linked at configure time supplies this single symbol.
// No dynamic libraries, binary execution from a model pack, or hardcoded
// scene data. The ordinary build has no linked provider and falls back.
#ifdef HELYS_KAYO_LINKED_PROVIDER
bool HelysProduceLocalWorld(int type,int level,uint64_t layout,const TownVolumePalette& palette,KayoDirectScene& out);
#endif
inline KayoSceneProvider LinkedKayoSceneProvider()
{
#ifdef HELYS_KAYO_LINKED_PROVIDER
    return &HelysProduceLocalWorld;
#else
    return nullptr;
#endif
}
inline KayoSceneProvider ResolveKayoSceneProvider(KayoSceneProvider registered)
{
    return registered?registered:LinkedKayoSceneProvider();
}


// Use the very same live light sample for source surfaces, stairs and
// imported objects; the caller owns the current frame's light grid.
template<class Sample>
inline int KayoFaceLight(const TownVolumeFace& face,int levels,Sample sample)
{
    const auto center=(face.vertices[0].position+face.vertices[1].position+face.vertices[2].position)*(1./3.);
    if(levels<=0)return 0;
    const double light=sample(center.x,center.y);
    return int(std::clamp(std::round(std::isfinite(light)?light:double(levels-1))+double(face.lightBias),0.,double(levels-1)));
}

// For Kayo-compatible producers: adapt their quad layout directly. Callers
// resolve material slot / optional cutout texture; no dependency on game
// classes, procedural layout code or source art.
template<class Quad>
inline KayoDirectQuad AdaptKayoQuad(const Quad& q,uint16_t material)
{
    KayoDirectQuad result{q.p,q.uv,material,q.darkness,q.triangle,false};
    if constexpr(requires { q.sourceLiquid; })result.sourceLiquid=q.sourceLiquid;
    if constexpr(requires { q.sourceShore; })result.sourceShore=q.sourceShore;
    return result;
}

// A generic adapter for Kayo's CleanSampler: use its existing palette/light
// conversion, not a second quantization. Sampling remains in the Helys GPU.
template<class Sampler>
inline bool AdaptKayoSampler(const Sampler& sampler,KayoDirectMaterial& output)
{
    if(!sampler.lit||sampler.maskU<0||sampler.maskU>=2048||sampler.maskV<0||sampler.maskV>=2048
        ||!std::isfinite(sampler.scaleU)||!std::isfinite(sampler.scaleV)||sampler.scaleU<=0||sampler.scaleV<=0)return false;
    const int w=sampler.maskU+1,h=sampler.maskV+1;
    const auto& rows=*sampler.lit;
    if(rows.empty()||rows.size()>32||size_t(w)*h>8U*1024U*1024U/rows.size())return false;
    KayoDirectMaterial staged;
    staged.tilesAcross=double(w)/sampler.scaleU;staged.tilesDown=double(h)/sampler.scaleV;
    for(const auto& row:rows) {
        if(row.size()!=size_t(w)*h)return false;
        staged.lightRows.push_back({w,h,row});
    }
    staged.indexed=staged.lightRows.front();
    output=std::move(staged);return true;
}

inline bool BuildKayoDirectScene(const KayoDirectScene& scene,std::vector<KayoWorldInstance>& output)
{
    if(scene.materials.empty()||scene.materials.size()>256||scene.quads.empty()||scene.quads.size()>65000)return false;
    auto textures=std::make_shared<PropTextureTable>();textures->reserve(scene.materials.size());
    size_t pixelBudget=0;
    std::vector<uint16_t> bases(scene.materials.size(),KayoNoTexture);
    std::vector<uint8_t> rows(scene.materials.size());
    std::vector<bool> used(scene.materials.size(),false);
    for(const auto& q:scene.quads)if(!q.sky) {
        if(q.material>=used.size())return false;
        used[q.material]=true;
    }
    for(size_t i=0;i<scene.materials.size();++i) {
        if(!used[i])continue; // do not copy even the sky-only material bytes
        const auto& m=scene.materials[i];
        if(!m.indexed.Valid()||m.indexed.width>2048||m.indexed.height>2048
            ||!std::isfinite(m.tilesAcross)||!std::isfinite(m.tilesDown)||m.tilesAcross<.01||m.tilesAcross>1024
            ||m.tilesDown<.01||m.tilesDown>1024||m.lightRows.size()>32
            ||(m.filtered&&!IsKayoMipAtlas(m.indexed.width,m.indexed.height)))return false;
        bases[i]=uint16_t(textures->size());rows[i]=uint8_t(m.lightRows.size());
        const auto append=[&](const PropMaterialAtlas& t) {
            if(!t.Valid()||t.width!=m.indexed.width||t.height!=m.indexed.height
                ||t.pixels.size()>8U*1024U*1024U-pixelBudget||textures->size()>=1024)return false;
            pixelBudget+=t.pixels.size();textures->push_back(t);return true;
        };
        if(m.lightRows.empty()) {if(!append(m.indexed))return false;}
        else for(const auto& t:m.lightRows)if(!append(t))return false;
    }
    // Spatial batches retain world-space vertices and share all material bytes.
    // These are render batches, not reconstructed solids or collision proxies.
    std::map<std::pair<int,int>,PropVolume> batches;
    size_t triangles=0;
    for(const auto& q:scene.quads) {
        if(q.sky)continue;
        if(q.material>=scene.materials.size()||!std::isfinite(q.darkness)||q.darkness< -8||q.darkness>31)return false;
        const auto& m=scene.materials[q.material];
        std::array<MeshVertex,4> v{};
        const unsigned n=q.triangle?3:4;
        Vec2 center{};
        for(unsigned i=0;i<n;++i) {
            for(float c:q.p[i])if(!std::isfinite(c)||std::abs(c)>4096)return false;
            for(float c:q.uv[i])if(!std::isfinite(c)||std::abs(c)>10000)return false;
            v[i]={{q.p[i][0],q.p[i][1]},q.p[i][2],q.uv[i][0]/m.tilesAcross,q.uv[i][1]/m.tilesDown};
            center=center+v[i].position*(1.0/n);
        }
        const int bx=int(std::floor(center.x/8)),by=int(std::floor(center.y/8));
        auto& mesh=batches[{bx,by}];
        mesh.kind=PropPrimitive::Authored;mesh.center={bx*8.+4,by*8.+4};mesh.meshTextures=textures;
        mesh.directWorld=true;
        const auto append=[&](unsigned a,unsigned b,unsigned c) {
            const auto point=[&](unsigned i){return TownVolumePoint{v[i].position.x,v[i].position.y,v[i].height};};
            const auto cross=VolumeCross(point(b)-point(a),point(c)-point(a));
            if(VolumeDot(cross,cross)<1e-14)return true; // harmless degenerate split
            if(triangles>=65000)return false;
            TownVolumeFace face{{v[a],v[b],v[c]},0,false,bases[q.material]};
            face.bakedLightRows=rows[q.material];face.kayoFiltered=m.filtered;face.sourceLiquid=q.sourceLiquid;face.sourceShore=q.sourceShore;
            face.lightBias=int8_t(std::lround(q.darkness));
            mesh.faces.push_back(face);++triangles;
            for(unsigned i:{a,b,c})mesh.radius=std::max(mesh.radius,std::hypot(v[i].position.x-mesh.center.x,v[i].position.y-mesh.center.y));
            return true;
        };
        if(!append(0,1,2)||(!q.triangle&&!append(0,2,3)))return false;
    }
    if(!triangles)return false;
    std::vector<KayoWorldInstance> staged;staged.reserve(batches.size());
    for(auto& batch:batches)if(!batch.second.faces.empty())staged.push_back({std::move(batch.second),{}});
    output=std::move(staged);return true;
}
} // namespace devilution::first_person
