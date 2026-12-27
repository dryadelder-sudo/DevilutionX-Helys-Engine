#pragma once

// Generic FPL1/FPL2 wire format adapted from Kayo-b/DevilutionX1p,
// Source/fp/fp_buildings.cpp LoadMeshFile (Sustainable Use License 1.0).
// Modified for bounded local inputs and Helys shared CPU/Vulkan geometry.
// This imports one authorized standalone mesh; no level placement tables,
// copyrighted art, external texture blobs, or other game-specific content.
#include "first_person_architecture_catalog.hpp"
#include <cstring>
#include <stdexcept>

namespace devilution::first_person {
inline bool IsKayoMesh(const std::vector<uint8_t>& b)
{
    return b.size()>=8 && b[0]=='F'&&b[1]=='P'&&b[2]=='L'&&(b[3]=='1'||b[3]=='2');
}
// Split a bounded multi-mesh pack into one immutable cache entry per model.
// FPL2 texture tables are deliberately omitted, while per-face UVs survive.
inline bool SplitKayoMeshes(const std::vector<uint8_t>& bytes,std::vector<std::vector<uint8_t>>& out)
{
    out.clear();if(!IsKayoMesh(bytes)||bytes.size()>16U*1024U*1024U)return false;
    try {
        size_t pos=4;
        const auto read=[&](unsigned n){if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");uint32_t v=0;for(unsigned i=0;i<n;++i)v|=uint32_t(bytes[pos++])<<(8*i);return v;};
        const auto skip=[&](size_t n){if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");pos+=n;};
        const bool textured=bytes[3]=='2';unsigned count=read(4);
        if(textured){if(count>256)return false;for(unsigned i=0;i<count;++i){const auto w=read(2),h=read(2);if(!w||!h||w>2048||h>2048)return false;skip(size_t(w)*h*3);}count=read(4);}
        if(!count||count>128)return false;
        std::vector<std::vector<uint8_t>> parsed;
        for(unsigned m=0;m<count;++m){
            const size_t start=pos;const auto name=read(1);if(!name||name>64)return false;skip(name+4);
            const auto tris=read(4);if(!tris||tris>20000)return false;skip(size_t(tris)*(textured?63:37));
            std::vector<uint8_t> v{'F','P','L',bytes[3]};if(textured)v.insert(v.end(),{0,0,0,0});v.insert(v.end(),{1,0,0,0});
            v.insert(v.end(),bytes.begin()+start,bytes.begin()+pos);parsed.push_back(std::move(v));
        }
        if(pos!=bytes.size())return false;
        out=std::move(parsed);return true;
    } catch(const std::exception&){return false;}
}
inline bool ParseKayoMesh(const std::vector<uint8_t>& bytes,const TownVolumePalette& palette,
    ArchitectureModel& out,std::string& error)
{
    try {
        if(!IsKayoMesh(bytes)||bytes.size()>16U*1024U*1024U)throw std::runtime_error("FPL header/size");
        size_t pos=4;
        const auto read=[&](unsigned n){
            if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");
            uint32_t v=0;for(unsigned i=0;i<n;++i)v|=uint32_t(bytes[pos++])<<(8*i);return v;
        };
        const auto skip=[&](size_t n){if(n>bytes.size()-pos)throw std::runtime_error("FPL truncated");pos+=n;};
        const auto real=[&](){auto bits=read(4);float f;std::memcpy(&f,&bits,4);if(!std::isfinite(f)||std::abs(f)>10000)throw std::runtime_error("FPL coordinate");return double(f);};
        const bool textured=bytes[3]=='2';
        unsigned count=read(4);
        if(textured){
            if(count>256)throw std::runtime_error("FPL texture count");
            for(unsigned i=0;i<count;++i){const auto w=read(2),h=read(2);if(!w||!h||w>2048||h>2048)throw std::runtime_error("FPL texture size");skip(size_t(w)*h*3);}
            count=read(4);
        }
        if(count!=1)throw std::runtime_error("FPL needs one standalone mesh");
        const auto nameLen=read(1);if(!nameLen||nameLen>64)throw std::runtime_error("FPL name");skip(nameLen);
        const auto nominalHeight=real();if(nominalHeight<=0)throw std::runtime_error("FPL height");
        const auto n=read(4);if(!n||n>20000)throw std::runtime_error("FPL triangle count");
        ArchitectureModel model{ArchitectureKind::Prop,1,1,1,{},{}};
        model.vertices.reserve(n*3);model.faces.reserve(n);model.uv.reserve(n*3);
        TownVolumePoint lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
        for(unsigned t=0;t<n;++t){
            std::array<TownVolumePoint,3> points;
            for(auto& p:points)p={real(),real(),real()};
            std::array<Vec2,3> uv{};
            if(textured)for(auto& u:uv)u={real(),real()};
            const unsigned material=read(1)&0x3f;
            if(textured)read(2); // skip unverified embedded texture ID; original generated surfaces only
            const auto normal=VolumeCross(points[1]-points[0],points[2]-points[0]);
            if(VolumeDot(normal,normal)<1e-14)continue;
            const auto base=uint16_t(model.vertices.size());
            for(unsigned i=0;i<3;++i){const auto p=points[i];model.vertices.push_back(p);
                lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
                hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
                model.uv.push_back(textured?uv[i]:Vec2{p.x+p.y,-p.z});
            }
            model.faces.push_back({{base,uint16_t(base+1),uint16_t(base+2)},uint8_t(std::min(material,4u))});
        }
        if(pos!=bytes.size()||model.faces.empty())throw std::runtime_error("FPL empty/trailing bytes");
        const auto extent=hi-lo;
        const double maxHorizontal=std::max(extent.x,extent.y);
        if(maxHorizontal<1e-6||extent.z<1e-6)throw std::runtime_error("FPL degenerate extent");
        // FPL land meshes use local normalized footprint coordinates. Match
        // Helys default one-tile largest horizontal dimension, maintain ratios.
        const double scale=1.0/maxHorizontal;
        model.width=std::max(.01,extent.x*scale);model.depth=std::max(.01,extent.y*scale);model.height=extent.z*scale;
        if(model.height>32)throw std::runtime_error("FPL extreme aspect ratio");
        for(auto& p:model.vertices)p={(p.x-(lo.x+hi.x)*.5)*scale,(p.y-(lo.y+hi.y)*.5)*scale,(p.z-lo.z)*scale};
        model.custom=true;model.customMaterials=MakeArchitectureMaterials(palette);
        out=std::move(model);error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
} // namespace devilution::first_person
