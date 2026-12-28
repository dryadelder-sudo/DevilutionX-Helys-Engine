#pragma once

// Generic FPL1/FPL2 wire format and indexed texture quantization adapted from
// Kayo-b/DevilutionX1p, Source/fp/fp_buildings.cpp LoadMeshFile /
// QuantizeMeshTextures / MeshTexel (Sustainable Use License 1.0).
// Reads authorized replacements, whether bundled or locally imported.
#include "first_person_architecture_catalog.hpp"
#include "first_person_kayo_filter.hpp"
#include <cstring>
#include <stdexcept>

namespace devilution::first_person {
inline constexpr uint16_t KayoNoTexture=0xffff;
inline constexpr size_t KayoPackLimit=16U*1024U*1024U;
inline bool IsKayoMesh(const std::vector<uint8_t>& b)
{
    return b.size()>=8 && b[0]=='F'&&b[1]=='P'&&b[2]=='L'&&(b[3]=='1'||b[3]=='2');
}
struct KayoReader {
    const std::vector<uint8_t>& bytes;
    size_t pos=0;
    uint32_t Read(unsigned n) {
        if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");
        uint32_t v=0;for(unsigned i=0;i<n;++i)v|=uint32_t(bytes[pos++])<<(8*i);return v;
    }
    void Skip(size_t n) {
        if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");
        pos+=n;
    }
    double Real() {
        auto bits=Read(4);float f;std::memcpy(&f,&bits,4);
        if(!std::isfinite(f)||std::abs(f)>10000)throw std::runtime_error("FPL coordinate");
        return double(f);
    }
};
struct KayoTextureRecord { size_t begin=0,pixels=0,end=0; int width=0,height=0; bool artColors=false; };
struct KayoMeshRecord { size_t begin=0,triangles=0,end=0; unsigned count=0; bool metadata=false; };
struct KayoPackLayout {
    bool textured=false;
    std::vector<KayoTextureRecord> textures;
    std::vector<KayoMeshRecord> meshes;
};
inline KayoPackLayout InspectKayoPack(const std::vector<uint8_t>& bytes)
{
    if(!IsKayoMesh(bytes)||bytes.size()>KayoPackLimit)throw std::runtime_error("FPL header/size");
    KayoReader r{bytes,4};KayoPackLayout layout;layout.textured=bytes[3]=='2';
    unsigned count=r.Read(4);
    if(layout.textured) {
        if(count>256)throw std::runtime_error("FPL texture count");
        for(unsigned i=0;i<count;++i) {
            KayoTextureRecord t;t.begin=r.pos;t.width=int(r.Read(2));t.height=int(r.Read(2));
            if(t.width<=0||t.height<=0||t.width>2048||t.height>2048)throw std::runtime_error("FPL texture size");
            t.pixels=r.pos;r.Skip(size_t(t.width)*t.height*3);t.end=r.pos;layout.textures.push_back(t);
        }
        count=r.Read(4);
    }
    if(!count||count>128)throw std::runtime_error("FPL mesh count");
    size_t total=0;
    for(unsigned m=0;m<count;++m) {
        KayoMeshRecord mesh;mesh.begin=r.pos;
        const auto name=r.Read(1);if(!name||name>64)throw std::runtime_error("FPL name");
        const size_t nameAt=r.pos;r.Skip(name);
        const std::string meshName(reinterpret_cast<const char*>(bytes.data()+nameAt),name);
        const auto height=r.Real();
        // Upstream FPL2 dungeon kit has a zero-height material-only record.
        mesh.metadata=layout.textured&&meshName=="surfaces"&&height==0;
        if(height<=0&&!mesh.metadata)throw std::runtime_error("FPL height");
        mesh.count=r.Read(4);mesh.triangles=r.pos;
        if(!mesh.count||mesh.count>20000||mesh.count>130000-total)throw std::runtime_error("FPL triangle count");
        total+=mesh.count;
        for(unsigned t=0;t<mesh.count;++t) {
            if(mesh.metadata) {
                for(unsigned j=0;j<9;++j)if(r.Real()!=0)throw std::runtime_error("FPL material record geometry");
                r.Skip(24);
            } else r.Skip(layout.textured?60:36);
            const auto flags=r.Read(1);
            if(layout.textured) {
                const auto ref=r.Read(2);
                // The original wire uses signed int16, negative = missing.
                if(ref<0x8000) {
                    if(ref>=layout.textures.size())throw std::runtime_error("FPL texture reference");
                    if(flags&0x80)layout.textures[ref].artColors=true;
                }
            }
        }
        mesh.end=r.pos;layout.meshes.push_back(mesh);
    }
    if(r.pos!=bytes.size())throw std::runtime_error("FPL trailing bytes");
    return layout;
}
inline void KayoWriteU32(std::vector<uint8_t>& out,uint32_t n)
{
    for(unsigned i=0;i<4;++i)out.push_back(uint8_t(n>>(8*i)));
}
// Split editor imports without copying unused texture data into every model.
// The primary world parser reads the whole pack once and shares its texture table.
inline bool SplitKayoMeshes(const std::vector<uint8_t>& bytes,std::vector<std::vector<uint8_t>>& out)
{
    try {
        const auto layout=InspectKayoPack(bytes);
        std::vector<std::vector<uint8_t>> parsed;size_t budget=0;
        for(const auto& mesh:layout.meshes) {
            if(mesh.metadata)continue;
            std::vector<uint8_t> v{'F','P','L',bytes[3]};
            std::vector<int> remap(layout.textures.size(),-1);
            std::vector<size_t> used;
            if(layout.textured) {
                for(unsigned t=0;t<mesh.count;++t) {
                    const size_t p=mesh.triangles+size_t(t)*63+61;
                    const unsigned ref=unsigned(bytes[p])|(unsigned(bytes[p+1])<<8);
                    if(ref<0x8000&&remap[ref]<0) { remap[ref]=int(used.size());used.push_back(ref); }
                }
                KayoWriteU32(v,uint32_t(used.size()));
                for(auto i:used) {
                    const auto& tex=layout.textures[i];
                    v.insert(v.end(),bytes.begin()+tex.begin,bytes.begin()+tex.end);
                }
            }
            KayoWriteU32(v,1);const size_t start=v.size();
            v.insert(v.end(),bytes.begin()+mesh.begin,bytes.begin()+mesh.end);
            if(layout.textured)for(unsigned t=0;t<mesh.count;++t) {
                const size_t p=start+(mesh.triangles-mesh.begin)+size_t(t)*63+61;
                const unsigned ref=unsigned(v[p])|(unsigned(v[p+1])<<8);
                if(ref<0x8000) {
                    // Preserve pack-wide art-colour policy when splitting.
                    if(layout.textures[ref].artColors)v[p-1]|=0x80;
                    const auto mapped=unsigned(remap[ref]);v[p]=uint8_t(mapped);v[p+1]=uint8_t(mapped>>8);
                }
            }
            if(v.size()>KayoPackLimit||v.size()>32U*1024U*1024U-budget)throw std::runtime_error("FPL split budget");
            budget+=v.size();parsed.push_back(std::move(v));
        }
        out=std::move(parsed);return true;
    } catch(const std::exception&){return false;}
}

// Preserve Kayo's opaque index policy, dusk treatment and weighted RGB nearest
// palette selection. The LUT is shared across the pack; the reserved dungeon
// near-black band can turn red under shade ramps and is deliberately skipped.
inline std::shared_ptr<const PropTextureTable> QuantizeKayoTextures(const std::vector<uint8_t>& bytes,
    const KayoPackLayout& layout,const TownVolumePalette& palette,bool dusk,bool buildModelMips=false)
{
    auto result=std::make_shared<PropTextureTable>();result->reserve(layout.textures.size());
    std::vector<int16_t> lut(32768,-1);
    for(const auto& t:layout.textures) {
        const float sat=t.artColors?1.0F:(dusk?.75F:.85F);
        const float dim=t.artColors?1.0F:(dusk?.42F:.45F);
        const std::array<float,3> cast=t.artColors||!dusk?std::array<float,3>{1,1,1}:std::array<float,3>{.92F,.95F,1.08F};
        const auto quantize=[&](const std::array<float,3>& rgb) {
            const float grey=(rgb[0]+rgb[1]+rgb[2])/3.0F;
            std::array<int,3> color{};
            for(unsigned c=0;c<3;++c)color[c]=std::clamp(int((rgb[c]*sat+grey*(1-sat))*dim*cast[c]),0,255);
            const int key=(color[0]>>3)*1024+(color[1]>>3)*32+(color[2]>>3);
            if(lut[key]<0) {
                int best=std::numeric_limits<int>::max();
                for(int j=1;j<256;++j) {
                    if(j>=112&&j<=127)continue;
                    const int dr=int(palette[j][0])-((color[0]&~7)+4);
                    const int dg=int(palette[j][1])-((color[1]&~7)+4);
                    const int db=int(palette[j][2])-((color[2]&~7)+4);
                    const int distance=3*dr*dr+6*dg*dg+db*db;
                    if(distance<best){best=distance;lut[key]=int16_t(j);}
                }
            }
            return uint8_t(lut[key]);
        };
        // Build every level from RGB averages, not already-quantized indices.
        // Match the existing shared CPU/Vulkan normalized-repeat mip ABI.
        const int longest=std::max(t.width,t.height);
        int base=4;while(base<longest&&base<KayoMipBase)base*=2;
        const bool mip=buildModelMips&&longest>=8;
        PropMaterialAtlas tex{mip?base:t.width,mip?2*base-4:t.height,{}};
        tex.pixels.resize(size_t(tex.width)*tex.height);
        for(int level=0,n=base;;++level,n/=2) {
            const int w=mip?n:t.width,h=mip?n:t.height;
            const int off=mip?KayoMipOffset(level,base):0;
            for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
                const int x0=x*t.width/w,x1=std::min(t.width,std::max(x0+1,(x+1)*t.width/w));
                const int y0=y*t.height/h,y1=std::min(t.height,std::max(y0+1,(y+1)*t.height/h));
                std::array<float,3> rgb{};
                const float weight=1.f/((x1-x0)*(y1-y0));
                for(int sy=y0;sy<y1;++sy)for(int sx=x0;sx<x1;++sx) {
                    const auto* p=bytes.data()+t.pixels+(size_t(sy)*t.width+sx)*3;
                    for(unsigned c=0;c<3;++c)rgb[c]+=p[c]*weight;
                }
                tex.pixels[size_t(off+y)*tex.width+x]=quantize(rgb);
            }
            if(!mip||n==4)break;
        }
        result->push_back(std::move(tex));
    }
    return result;
}
inline bool ParseKayoPack(const std::vector<uint8_t>& bytes,const TownVolumePalette& palette,
    ArchitectureCatalog& out,std::string& error,bool dusk=true)
{
    try {
        const auto layout=InspectKayoPack(bytes);
        const auto textures=QuantizeKayoTextures(bytes,layout,palette,dusk,true);
        const auto fallback=MakeArchitectureMaterials(palette);
        ArchitectureCatalog catalog;catalog.reserve(layout.meshes.size());
        for(const auto& entry:layout.meshes) {
            if(entry.metadata)continue;
            KayoReader r{bytes,entry.begin};
            const auto nameLen=r.Read(1);
            ArchitectureModel model{ArchitectureKind::Prop,1,1,1,{},{}};
            model.name.assign(reinterpret_cast<const char*>(bytes.data()+r.pos),nameLen);
            r.Skip(nameLen);r.Real();r.Read(4);
            model.vertices.reserve(entry.count*3);model.faces.reserve(entry.count);model.uv.reserve(entry.count*3);
            TownVolumePoint lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
            for(unsigned t=0;t<entry.count;++t) {
                std::array<TownVolumePoint,3> points;
                for(auto& p:points)p={r.Real(),r.Real(),r.Real()};
                std::array<Vec2,3> uv{};
                if(layout.textured)for(auto& u:uv)u={r.Real(),-r.Real()}; // Kayo V origin is bottom
                const unsigned material=r.Read(1)&0x3f;
                unsigned texture=layout.textured?r.Read(2):KayoNoTexture;
                if(texture>=0x8000)texture=KayoNoTexture;
                const auto normal=VolumeCross(points[1]-points[0],points[2]-points[0]);
                if(VolumeDot(normal,normal)<1e-14)continue;
                const auto base=uint16_t(model.vertices.size());
                for(unsigned i=0;i<3;++i) {
                    const auto p=points[i];model.vertices.push_back(p);
                    lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                    hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
                    model.uv.push_back(layout.textured?uv[i]:Vec2{p.x+p.y,-p.z});
                }
                model.faces.push_back({{base,uint16_t(base+1),uint16_t(base+2)},uint8_t(std::min(material,4u)),uint16_t(texture)});
            }
            if(r.pos!=entry.end||model.faces.empty())throw std::runtime_error("FPL empty/trailing bytes");
            model.sourceMin=lo;model.sourceMax=hi;
            const auto extent=hi-lo;
            const double maxHorizontal=std::max(extent.x,extent.y);
            if(maxHorizontal<1e-6)throw std::runtime_error("FPL degenerate extent");
            const double scale=1.0/maxHorizontal;
            model.width=std::max(.01,extent.x*scale);model.depth=std::max(.01,extent.y*scale);model.height=std::max(.01,extent.z*scale);
            if(model.height>32)throw std::runtime_error("FPL extreme aspect ratio");
            for(auto& p:model.vertices)p={(p.x-(lo.x+hi.x)*.5)*scale,(p.y-(lo.y+hi.y)*.5)*scale,(p.z-lo.z)*scale};
            model.custom=true;model.customMaterials=fallback;model.meshTextures=textures;model.kayoMipTextures=true;
            catalog.push_back(std::move(model));
        }
        if(catalog.empty())throw std::runtime_error("FPL no mesh geometry");
        out=std::move(catalog);error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
inline bool ParseKayoMesh(const std::vector<uint8_t>& bytes,const TownVolumePalette& palette,
    ArchitectureModel& out,std::string& error)
{
    ArchitectureCatalog catalog;
    if(!ParseKayoPack(bytes,palette,catalog,error))return false;
    if(catalog.size()!=1){error="FPL needs one standalone mesh";return false;}
    out=std::move(catalog.front());return true;
}
} // namespace devilution::first_person
