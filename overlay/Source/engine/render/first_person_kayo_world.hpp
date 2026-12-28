#pragma once

// Renderer-neutral local scene container for authorized Kayo FPL meshes.
// No stock scene placements, game textures or maps are supplied.
#include "first_person_kayo_mesh.hpp"
#include <sstream>
#include <locale>

namespace devilution::first_person {
struct KayoWorldInstance {
    PropVolume mesh;
    std::vector<size_t> cells;
};

// KWP1 + four little-endian uint32 fields (type, level, FPL bytes,
// placement text bytes), then FPL pack and KWPLAC1 placement text.
// Validate the whole scene before publishing anything to the renderer.
inline bool ParseKayoWorld(const std::vector<uint8_t>& bytes,int type,int level,
    int width,int height,const TownVolumePalette& palette,
    std::vector<KayoWorldInstance>& output)
{
    if(bytes.size()<20||bytes.size()>16U*1024U*1024U||std::memcmp(bytes.data(),"KWP1",4)!=0
        ||width<=0||height<=0||type<0||level<0)return false;
    auto u32=[&](size_t p){uint32_t x=0;for(unsigned i=0;i<4;++i)x|=uint32_t(bytes[p+i])<<(8*i);return x;};
    const size_t fplSize=u32(12),textSize=u32(16);
    if(u32(4)!=unsigned(type)||u32(8)!=unsigned(level)||fplSize>bytes.size()-20
        ||textSize!=bytes.size()-20-fplSize||textSize>1024U*1024U)return false;
    std::vector<uint8_t> fpl(bytes.begin()+20,bytes.begin()+20+fplSize);
    std::vector<std::vector<uint8_t>> split;
    if(!SplitKayoMeshes(fpl,split))return false;
    ArchitectureCatalog catalog;
    std::string error;
    for(const auto& model:split) {
        ArchitectureModel m{};
        if(!ParseKayoMesh(model,palette,m,error))return false;
        catalog.push_back(std::move(m));
    }
    const auto materials=MakeArchitectureMaterials(palette);
    std::istringstream input(std::string(bytes.begin()+20+fplSize,bytes.end()));
    input.imbue(std::locale::classic());
    std::string magic;size_t count=0,totalTriangles=0;
    if(!(input>>magic>>count)||magic!="KWPLAC1"||!count||count>512)return false;
    std::vector<KayoWorldInstance> staged;
    std::vector<uint8_t> claimed(size_t(width)*height);
    for(size_t i=0;i<count;++i) {
        size_t index=0,n=0;Vec2 root{};double z=0,yaw=0;std::array<double,3> scale{};
        if(!(input>>index>>root.x>>root.y>>z>>yaw>>scale[0]>>scale[1]>>scale[2]>>n)
            ||index>=catalog.size()||!std::isfinite(root.x)||!std::isfinite(root.y)
            ||root.x<0||root.x>=width||root.y<0||root.y>=height
            ||!std::isfinite(z)||z< -4||z>12||!std::isfinite(yaw)||yaw<0||yaw>=360
            ||n>claimed.size())return false;
        for(double s:scale)if(!std::isfinite(s)||s<.05||s>32)return false;
        auto mesh=InstantiateArchitectureTransform(catalog,index,root,z,yaw,scale,PropPrimitive::Authored,materials);
        if(mesh.faces.empty()||mesh.faces.size()>65000-totalTriangles)return false;
        totalTriangles+=mesh.faces.size();
        mesh.architectureModel=-1; // not an editable legacy catalog index
        KayoWorldInstance instance{std::move(mesh),{}};
        for(size_t j=0;j<n;++j) {
            size_t cell=0;
            if(!(input>>cell)||cell>=claimed.size()||claimed[cell])return false;
            claimed[cell]=1;instance.cells.push_back(cell);
        }
        staged.push_back(std::move(instance));
    }
    input>>std::ws;if(!input.eof())return false;
    output=std::move(staged);return true;
}
} // namespace devilution::first_person
