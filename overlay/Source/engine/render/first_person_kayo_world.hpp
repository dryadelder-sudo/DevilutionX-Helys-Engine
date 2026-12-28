#pragma once

// Renderer-neutral local scene container for authorized Kayo FPL meshes.
// No stock scene placements, game textures or maps are supplied.
#include "first_person_kayo_house_formats.hpp"
#include <sstream>
#include <locale>
#include <map>

namespace devilution::first_person {
struct KayoWorldInstance {
    PropVolume mesh;
    std::vector<size_t> cells;
};

template<class TileAt>
inline uint64_t KayoLayoutSignature(int width,int height,TileAt tileAt)
{
    uint64_t hash=14695981039346656037ULL;
    const auto mix=[&](uint32_t value){
        for(unsigned i=0;i<4;++i){hash^=uint8_t(value>>(8*i));hash*=1099511628211ULL;}
    };
    mix(uint32_t(width));mix(uint32_t(height));
    for(int x=0;x<width;++x)for(int y=0;y<height;++y)mix(uint32_t(tileAt(x,y)));
    return hash;
}

// KWP1 + four little-endian uint32 fields (type, level, FPL bytes,
// placement text bytes), then FPL pack and KWPLAC1 placement text.
// Validate the whole scene before publishing anything to the renderer.
inline bool ParseKayoWorld(const std::vector<uint8_t>& bytes,int type,int level,
    int width,int height,const TownVolumePalette& palette,
    std::vector<KayoWorldInstance>& output,uint64_t layoutSignature=0,bool* fullWorld=nullptr)
{
    if(bytes.size()<20||bytes.size()>KayoPackLimit||width<=0||height<=0||type<0||level<0)return false;
    const bool full=std::memcmp(bytes.data(),"KWP2",4)==0;
    if(!full&&std::memcmp(bytes.data(),"KWP1",4)!=0)return false;
    const size_t header=full?28:20;
    if(bytes.size()<header)return false;
    auto u32=[&](size_t p){uint32_t x=0;for(unsigned i=0;i<4;++i)x|=uint32_t(bytes[p+i])<<(8*i);return x;};
    const size_t fplSize=u32(12),textSize=u32(16);
    if(u32(4)!=unsigned(type)||u32(8)!=unsigned(level)||fplSize>bytes.size()-header
        ||textSize!=bytes.size()-header-fplSize||textSize>1024U*1024U)return false;
    // Full worlds must match the exact runtime tile layout, not merely a
    // level number (procedurally generated dungeons can change on each run).
    if(full&&(!layoutSignature||(uint64_t(u32(20))|(uint64_t(u32(24))<<32))!=layoutSignature))return false;
    if(!full&&type!=0)return false; // legacy unbound world placements only in static town
    std::vector<uint8_t> fpl(bytes.begin()+header,bytes.begin()+header+fplSize);
    ArchitectureCatalog catalog;
    std::string error;
    if(!ParseKayoModelPack(fpl,palette,catalog,error,type==0))return false;
    const auto materials=MakeArchitectureMaterials(palette);
    std::istringstream input(std::string(bytes.begin()+header+fplSize,bytes.end()));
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
            ||n>claimed.size()||(full&&n!=0))return false;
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
    output=std::move(staged);if(fullWorld)*fullWorld=full;return true;
}
// A local tile kit reuses real FPL geometry on changing input grids. No
// procedural shapes and no shipped tile ID/model mapping. Every nonzero tile
// needs an explicit rule (an author can mark a tile as intentionally empty).
// KWK1 header: type, FPL bytes, rule text bytes; KWKIT1 rows:
// tileId meshIndex offsetX offsetY z yaw sx sy sz. meshIndex=-1 is empty.
template<class TileAt>
inline bool ParseKayoTileKit(const std::vector<uint8_t>& bytes,int type,int width,int height,
    const TownVolumePalette& palette,TileAt tileAt,std::vector<KayoWorldInstance>& output)
{
    if(bytes.size()<16||bytes.size()>KayoPackLimit||std::memcmp(bytes.data(),"KWK1",4)!=0
        ||type<0||width<=0||height<=0||width>256||height>256)return false;
    auto u32=[&](size_t p){uint32_t x=0;for(unsigned i=0;i<4;++i)x|=uint32_t(bytes[p+i])<<(8*i);return x;};
    const size_t fplSize=u32(8),textSize=u32(12);
    if(u32(4)!=unsigned(type)||fplSize>bytes.size()-16||textSize!=bytes.size()-16-fplSize||textSize>1024U*1024U)return false;
    std::vector<uint8_t> fpl(bytes.begin()+16,bytes.begin()+16+fplSize);
    ArchitectureCatalog catalog;std::string error;
    if(!ParseKayoModelPack(fpl,palette,catalog,error,type==0))return false;
    const auto materials=MakeArchitectureMaterials(palette);
    std::istringstream input(std::string(bytes.begin()+16+fplSize,bytes.end()));
    input.imbue(std::locale::classic());
    struct Rule { int model=-1;Vec2 offset{};double z=0,yaw=0;std::array<double,3> scale{}; };
    std::map<unsigned,std::vector<Rule>> rules;
    std::string magic;size_t count=0;
    if(!(input>>magic>>count)||magic!="KWKIT1"||!count||count>4096)return false;
    for(size_t i=0;i<count;++i) {
        unsigned tile=0;Rule rule;
        if(!(input>>tile>>rule.model>>rule.offset.x>>rule.offset.y>>rule.z>>rule.yaw>>rule.scale[0]>>rule.scale[1]>>rule.scale[2])
            ||!tile||tile>65535||rule.model< -1||(rule.model>=0&&size_t(rule.model)>=catalog.size())
            ||!std::isfinite(rule.offset.x)||!std::isfinite(rule.offset.y)||std::abs(rule.offset.x)>16||std::abs(rule.offset.y)>16
            ||!std::isfinite(rule.z)||rule.z< -4||rule.z>12||!std::isfinite(rule.yaw)||rule.yaw<0||rule.yaw>=360)return false;
        for(double s:rule.scale)if(!std::isfinite(s)||s<.05||s>32)return false;
        auto& list=rules[tile];
        if(list.size()>=16||(!list.empty()&&(rule.model==-1||list.front().model==-1)))return false;
        list.push_back(rule);
    }
    input>>std::ws;if(!input.eof())return false;
    std::vector<KayoWorldInstance> staged;size_t triangles=0;
    for(int x=0;x<width;++x)for(int y=0;y<height;++y) {
        const auto tile=unsigned(tileAt(x,y));if(!tile)continue;
        const auto it=rules.find(tile);if(it==rules.end())return false;
        for(const auto& rule:it->second) {
            if(rule.model<0)continue;
            if(staged.size()>=8192)return false;
            const Vec2 root{x+.5+rule.offset.x,y+.5+rule.offset.y};
            auto mesh=InstantiateArchitectureTransform(catalog,size_t(rule.model),root,rule.z,rule.yaw,rule.scale,PropPrimitive::Authored,materials);
            if(mesh.faces.empty()||mesh.faces.size()>65000-triangles)return false;
            triangles+=mesh.faces.size();mesh.architectureModel=-1;
            staged.push_back({std::move(mesh),{}});
        }
    }
    if(staged.empty())return false;
    output=std::move(staged);return true;
}
} // namespace devilution::first_person
