#pragma once

// Standalone, renderer-neutral architecture meshes. Local coordinates only;
// no source-scene origin, game piece identifiers, placements or simulation.
#include "first_person_model.hpp"
#include "first_person_procedural_props.hpp"
#include "first_person_kayo_filter.hpp"
#include <limits>
#include <memory>
#include <string>

namespace devilution::first_person {

enum class ArchitectureKind : uint8_t { Building=1, Hall=2, Wall=3, Prop=4 };
struct ArchitectureFace { std::array<uint16_t,3> vertex; uint8_t material; uint16_t texture=0xffff; };
struct ArchitectureModel {
    ArchitectureKind kind;
    double width,depth,height;
    std::vector<TownVolumePoint> vertices;
    std::vector<ArchitectureFace> faces;
    std::vector<Vec2> uv{};
    std::shared_ptr<const PropSharedMaterials> customMaterials{};
    bool custom=false,available=true;
    std::string name{};
    std::shared_ptr<const PropTextureTable> meshTextures{};
    TownVolumePoint sourceMin{},sourceMax{}; // original FPL bounds for multipart placement
    bool kayoMipTextures=false;
};
using ArchitectureCatalog=std::vector<ArchitectureModel>;
using ArchitectureMaterials=PropSharedMaterials;

// The built-in catalog is a versioned release asset, not a moddable game
// archive override. Fingerprint rejects stale or altered bytes at runtime;
// the build pipeline verifies the cryptographic SHA-256 separately.
inline constexpr size_t BuiltinArchitectureBytes=320954,BuiltinArchitectureModels=14;
inline constexpr uint64_t BuiltinArchitectureFingerprint=0xc1a08263ac0e32fdULL;
inline uint64_t ArchitectureCatalogFingerprint(const std::vector<uint8_t> &data)
{
    uint64_t hash=14695981039346656037ULL;
    for(auto v:data){hash^=v;hash*=1099511628211ULL;}
    return hash;
}
inline bool IsBuiltinArchitectureCatalog(const std::vector<uint8_t> &data)
{
    return data.size()==BuiltinArchitectureBytes&&ArchitectureCatalogFingerprint(data)==BuiltinArchitectureFingerprint;
}


inline bool ParseArchitectureCatalog(const std::vector<uint8_t> &data, ArchitectureCatalog &out)
{
    out.clear();
    if(data.size()<8||data.size()>2U*1024U*1024U||data[0]!='A'||data[1]!='R'||data[2]!='C'||data[3]!='1')return false;
    size_t i=4;
    const auto get=[&](unsigned n) {
        uint32_t v=0;for(unsigned j=0;j<n;++j)v|=uint32_t(data[i++])<<(8*j);return v;
    };
    const auto count=get(4);
    if(!count||count>32)return false;
    ArchitectureCatalog parsed;size_t triangles=0;
    for(unsigned m=0;m<count;++m) {
        if(data.size()-i<18)return false;
        const auto kind=get(1);const auto flags=get(3);
        const auto w=get(2),d=get(2),h=get(2),nv=get(4),nf=get(4);
        if(flags||kind<1||kind>4||!w||!d||!h||w>32767||d>32767||h>32767||nv<3||nv>65535||!nf||nf>20000
            ||triangles+nf>80000||6ULL*nv+7ULL*nf>data.size()-i)return false;
        ArchitectureModel model{ArchitectureKind(kind),w*.001,d*.001,h*.001,{},{}};
        model.vertices.reserve(nv);model.faces.reserve(nf);
        const auto signedShort=[&]() {const int v=int(get(2));return (v>=32768?v-65536:v)*.001;};
        TownVolumePoint lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
        for(unsigned j=0;j<nv;++j) {
            const TownVolumePoint p{signedShort(),signedShort(),signedShort()};
            if(std::abs(p.x)>model.width*.5+.002||std::abs(p.y)>model.depth*.5+.002||p.z<-.002||p.z>model.height+.002)return false;
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
            model.vertices.push_back(p);
        }
        if(std::abs(hi.x-lo.x-model.width)>.003||std::abs(hi.y-lo.y-model.depth)>.003||std::abs(hi.z-lo.z-model.height)>.003||std::abs(lo.z)>.002)return false;
        for(unsigned j=0;j<nf;++j) {
            ArchitectureFace face{{uint16_t(get(2)),uint16_t(get(2)),uint16_t(get(2))},uint8_t(get(1))};
            if(face.material>=5||face.vertex[0]>=nv||face.vertex[1]>=nv||face.vertex[2]>=nv)return false;
            const auto &a=model.vertices[face.vertex[0]],&b=model.vertices[face.vertex[1]],&c=model.vertices[face.vertex[2]];
            const auto n=VolumeCross(b-a,c-a);
            if(VolumeDot(n,n)<1e-16)return false;
            model.faces.push_back(face);
        }
        triangles+=nf;parsed.push_back(std::move(model));
    }
    if(i!=data.size())return false;
    out=std::move(parsed);return true;
}

inline std::shared_ptr<const ArchitectureMaterials> MakeArchitectureMaterials(const TownVolumePalette &palette)
{
    auto result=std::make_shared<ArchitectureMaterials>();
    const auto native=MakeModelTextures(palette);
    (*result)[0]=native[size_t(ModelFinish::Stone)];
    (*result)[1]=native[size_t(ModelFinish::Slate)];
    (*result)[2]=native[size_t(ModelFinish::Trim)];
    (*result)[3].fill(ModelPaletteColor(palette,24,23,21)); // opaque recess, not a game texture
    (*result)[4]=native[size_t(ModelFinish::Stone)];
    return result;
}

struct ArchitectureFit { size_t model=0; bool rotate=false; double score=1e9; bool valid=false; };

inline ArchitectureFit SelectArchitectureModel(const ArchitectureCatalog &catalog,ArchitectureKind kind,
    double w,double d,double height)
{
    ArchitectureFit result;
    if(!(w>0&&d>0&&height>0&&std::isfinite(w)&&std::isfinite(d)&&std::isfinite(height)))return result;
    for(size_t i=0;i<catalog.size();++i) {
        const auto &m=catalog[i];if(m.kind!=kind||m.custom||!m.available)continue;
        for(bool rotate:{false,true}) {
            const double x=w/(rotate?m.depth:m.width),y=d/(rotate?m.width:m.depth);
            // Wall modules are independently scalable along their run. Buildings
            // and halls need a much tighter fit; never stretch across a scene.
            const double minScale=kind==ArchitectureKind::Wall?.15:.55;
            const double maxScale=kind==ArchitectureKind::Wall?3.5:1.75;
            if(x<minScale||y<minScale||x>maxScale||y>maxScale)continue;
            const double z=height/m.height;
            if(kind==ArchitectureKind::Wall&&(z<.35||z>2.5))continue;
            const double score=std::abs(std::log(x))+std::abs(std::log(y))
                +std::abs(std::log(x/y))*.6
                +std::abs(std::log(std::clamp(z,.25,4.0)))*.20;
            if(score<result.score)result={i,rotate,score,true};
        }
    }
    return result;
}

// Scale in mesh-local XYZ; yaw in degrees about world Z, root in world tiles.
inline PropVolume InstantiateArchitectureTransform(const ArchitectureCatalog &catalog,size_t index,
    Vec2 root,double z,double yaw,std::array<double,3> factors,PropPrimitive primitive,
    const std::shared_ptr<const ArchitectureMaterials> &materials)
{
    PropVolume out;
    if(index>=catalog.size()||!materials||!std::isfinite(root.x)||!std::isfinite(root.y)
        ||!std::isfinite(z)||!std::isfinite(yaw))return out;
    const auto &model=catalog[index];
    if(!model.available)return out;
    const double w=model.width*factors[0],d=model.depth*factors[1],h=model.height*factors[2];
    if(!(w>0&&d>0&&h>0&&w<=32&&d<=32&&h<=26))return out;
    const double angle=std::remainder(yaw,360.)*Pi/180.;
    const double c=std::cos(angle),s=std::sin(angle);
    out.center=root;out.faces.reserve(model.faces.size());out.sharedMaterials=model.customMaterials?model.customMaterials:materials;
    out.meshTextures=model.meshTextures;
    out.architectureModel=int(index);out.architectureYaw=yaw;out.architectureZ=z;out.architectureScale=factors;
    const auto scale=[&](TownVolumePoint p) {
        const double x=p.x*factors[0],y=p.y*factors[1];
        return TownVolumePoint{root.x+x*c-y*s,root.y+x*s+y*c,z+p.z*factors[2]};
    };
    for(const auto &f:model.faces) {
        const auto a=scale(model.vertices[f.vertex[0]]),b=scale(model.vertices[f.vertex[1]]),c=scale(model.vertices[f.vertex[2]]);
        const auto n=VolumeCross(b-a,c-a);
        if(VolumeDot(n,n)<1e-16)return {};
        TownVolumeFace face;face.shade=f.material;face.foliage=false;face.texture=f.texture;
        if(model.kayoMipTextures&&model.meshTextures&&f.texture<model.meshTextures->size()) {
            const auto& tex=(*model.meshTextures)[f.texture];
            face.kayoFiltered=IsKayoMipAtlas(tex.width,tex.height);
        }
        const bool horizontal=std::abs(n.z)>std::max(std::abs(n.x),std::abs(n.y));
        const bool useX=std::abs(n.y)>=std::abs(n.x);
        for(unsigned k=0;k<3;++k) {
            const auto p=std::array<TownVolumePoint,3>{a,b,c}[k];
            // World-unit planar repeat, not projection of an entire isometric object.
            const double x=p.x-root.x,y=p.y-root.y;
            // Keep the existing planar world UV policy for the auto-fit path.
            const auto uv=model.uv.size()==model.vertices.size()?model.uv[f.vertex[k]]:Vec2{horizontal?x:(useX?x:y),horizontal?y:-(p.z-z)};
            face.vertices[k]={{p.x,p.y},p.z,uv.x,uv.y};
            out.radius=std::max(out.radius,std::hypot(x,y));
        }
        out.faces.push_back(face);
    }
    if(out.faces.size()!=model.faces.size()||out.faces.empty()||out.radius>24)return {};
    out.kind=primitive;return out;
}

inline PropVolume InstantiateArchitecture(const ArchitectureCatalog &catalog,ArchitectureFit fit,
    Vec2 root,double w,double d,double h,PropPrimitive primitive,
    const std::shared_ptr<const ArchitectureMaterials> &materials)
{
    if(!fit.valid||fit.model>=catalog.size())return {};
    const auto &model=catalog[fit.model];
    return InstantiateArchitectureTransform(catalog,fit.model,root,0,fit.rotate?90.:0.,
        {(fit.rotate?d:w)/model.width,(fit.rotate?w:d)/model.depth,h/model.height},primitive,materials);
}

// Dimensions and ground anchor exclusively from the live structural owner.
struct ArchitectureFootprint { bool valid=false; Vec2 center{}; double width=0,depth=0,height=0; ArchitectureKind kind=ArchitectureKind::Building; };
inline ArchitectureFootprint FindArchitectureFootprint(const PropOwnership &component,
    const std::vector<PropOwnershipCell> &grid,int width,int height,const std::vector<uint8_t> *claimed=nullptr)
{
    ArchitectureFootprint out;
    if(width<=0||height<=0||size_t(width)*height!=grid.size()||(claimed&&claimed->size()!=grid.size())||component.special||!component.structural||component.cells.size()<6)return out;
    int x0=width,y0=height,x1=-1,y1=-1;unsigned solids=0,structural=0;
    for(auto idx:component.cells) {
        if(idx>=grid.size())return {};
        const auto &c=grid[idx];if(c.special||c.semantic)return {};
        if(!c.solid)continue;
        const int x=int(idx/height),y=int(idx%height);
        x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);
        ++solids;structural+=c.structural;
    }
    if(solids<6||structural<2)return out;
    const int w=x1-x0+1,d=y1-y0+1;
    if(w<3||d<3||w>24||d>24||solids*3<unsigned(w*d))return out;
    for(int x=x0;x<=x1;++x)for(int y=y0;y<=y1;++y) {
        const auto idx=size_t(x)*height+y;
        // An existing owner must never be enclosed by the new shell.
        if(grid[idx].special||(claimed&&(*claimed)[idx]&&grid[idx].solid))return out;
    }
    out.center={x0+w*.5,y0+d*.5};out.width=w;out.depth=d;
    out.kind=(w*d>=85&&std::max(w,d)>=10)?ArchitectureKind::Hall:ArchitectureKind::Building;
    out.height=out.kind==ArchitectureKind::Hall?std::min(17.,std::max(w,d)*1.1):std::clamp(std::max(w,d)*.65,2.4,8.);
    out.valid=true;return out;
}

inline PropVolume ReplaceLinearArchitecture(const ArchitectureCatalog &catalog,const PropVolume &old,
    const std::shared_ptr<const ArchitectureMaterials> &materials)
{
    if(old.kind!=PropPrimitive::Linear||old.faces.empty())return {};
    double minX=1e9,minY=1e9,maxX=-1e9,maxY=-1e9,h=0;
    for(const auto &face:old.faces)for(const auto &v:face.vertices) {
        minX=std::min(minX,v.position.x);maxX=std::max(maxX,v.position.x);
        minY=std::min(minY,v.position.y);maxY=std::max(maxY,v.position.y);
        h=std::max(h,v.height);
    }
    const auto w=maxX-minX,d=maxY-minY;
    if(std::min(w,d)<=0||std::max(w,d)<std::min(w,d)*1.8)return {};
    const auto fit=SelectArchitectureModel(catalog,ArchitectureKind::Wall,w,d,h);
    return InstantiateArchitecture(catalog,fit,{(minX+maxX)*.5,(minY+maxY)*.5},w,d,h,PropPrimitive::Linear,materials);
}

} // namespace devilution::first_person
