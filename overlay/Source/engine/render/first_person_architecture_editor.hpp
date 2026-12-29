#pragma once

// Generic local standalone model transform authoring, independent of simulation.
#include "first_person_architecture_catalog.hpp"
#include <iomanip>
#include <sstream>
#include <locale>

namespace devilution::first_person {

inline constexpr size_t ArchitectureEditLimit=64, ArchitectureEditTriangleLimit=65000;

struct ArchitectureEdit {
    uint32_t id=0;
    uint64_t owner=0; // zero denotes a new visual instance
    size_t model=0;
    Vec2 root{};
    double z=0,yaw=0;
    std::array<double,3> scale{1,1,1};
    bool hidden=false; // persistent visual suppression of an automatic owner
};

inline bool ArchitectureEditVisible(const ArchitectureEdit &e,bool blank)
{
    return !e.hidden&&(!blank||!e.owner);
}

inline uint64_t ArchitectureOwner(std::vector<size_t> cells)
{
    std::sort(cells.begin(),cells.end());
    uint64_t hash=14695981039346656037ULL;
    for(const auto cell:cells) {
        for(unsigned i=0;i<8;++i) {
            hash^=(uint64_t(cell)>>(8*i))&255;
            hash*=1099511628211ULL;
        }
    }
    return hash?hash:1;
}

// Deletion is an independent map-origin exclusion, not a catalog/model
// operation or a transform with hidden=true. Cells are the runtime-owned
// origin, never a copied level or a model ID; manually authored instances
// (owner zero) are intentionally not constrained by these records.
struct ArchitectureDeletion {
    uint64_t owner=0;
    std::vector<size_t> cells;
};
inline constexpr size_t ArchitectureDeletionLimit=256;
inline bool ArchitectureDeletionValid(const ArchitectureDeletion &d,size_t cellCount)
{
    return d.owner!=0&&!d.cells.empty()&&d.cells.size()<=cellCount
        &&d.cells.back()<cellCount&&std::is_sorted(d.cells.begin(),d.cells.end())
        &&std::adjacent_find(d.cells.begin(),d.cells.end())==d.cells.end()
        &&ArchitectureOwner(d.cells)==d.owner;
}
inline bool ArchitectureOriginDeleted(const std::vector<ArchitectureDeletion> &deleted,uint64_t owner)
{
    return owner&&std::any_of(deleted.begin(),deleted.end(),[&](const auto &d){return d.owner==owner;});
}
inline bool AddArchitectureDeletion(std::vector<ArchitectureDeletion> &deleted,uint64_t owner,std::vector<size_t> cells,size_t cellCount)
{
    std::sort(cells.begin(),cells.end());
    ArchitectureDeletion d{owner,std::move(cells)};
    if(!ArchitectureDeletionValid(d,cellCount))return false;
    if(ArchitectureOriginDeleted(deleted,owner))return true;
    if(deleted.size()>=ArchitectureDeletionLimit)return false;
    // The total record budget is bounded by the map. A source component can
    // change or merge, but cells already excluded remain reserved.
    size_t total=d.cells.size();
    for(const auto &prior:deleted)total+=prior.cells.size();
    if(total>cellCount*2)return false;
    deleted.push_back(std::move(d));return true;
}
inline void WriteArchitectureDeletions(std::ostream &out,const std::vector<ArchitectureDeletion> &deleted)
{
    out.imbue(std::locale::classic());
    out<<"ARCDELETE1 "<<deleted.size()<<'\n';
    for(const auto &d:deleted) {
        out<<d.owner<<' '<<d.cells.size();
        for(size_t cell:d.cells)out<<' '<<cell;
        out<<'\n';
    }
}
inline bool ReadArchitectureDeletions(std::istream &in,std::vector<ArchitectureDeletion> &out,size_t cellCount)
{
    in.imbue(std::locale::classic());
    std::string magic;size_t count=0,total=0;
    if(!(in>>magic>>count)||magic!="ARCDELETE1"||count>ArchitectureDeletionLimit)return false;
    std::vector<ArchitectureDeletion> result;
    for(size_t i=0;i<count;++i) {
        ArchitectureDeletion d;size_t n=0;
        if(!(in>>d.owner>>n)||n==0||n>cellCount||n>cellCount*2-total)return false;
        total+=n;d.cells.resize(n);
        for(auto &cell:d.cells)if(!(in>>cell))return false;
        if(!ArchitectureDeletionValid(d,cellCount)||ArchitectureOriginDeleted(result,d.owner))return false;
        result.push_back(std::move(d));
    }
    in>>std::ws;if(!in.eof())return false;
    out=std::move(result);return true;
}
inline std::vector<uint8_t> ArchitectureDeletionMask(const std::vector<ArchitectureDeletion> &deleted,size_t cellCount)
{
    std::vector<uint8_t> mask(cellCount);
    for(const auto &d:deleted)for(size_t cell:d.cells)if(cell<cellCount)mask[cell]=1;
    return mask;
}

inline bool ArchitectureEditValid(const ArchitectureEdit &e,size_t models,int width,int height)
{
    if(!e.id||(e.hidden&&!e.owner)||e.model>=models||!std::isfinite(e.root.x)||!std::isfinite(e.root.y)
        ||e.root.x<0||e.root.x>=width||e.root.y<0||e.root.y>=height
        ||!std::isfinite(e.z)||e.z< -4||e.z>12||!std::isfinite(e.yaw)||e.yaw<0||e.yaw>=360)return false;
    for(double s:e.scale)if(!std::isfinite(s)||s<.05||s>10)return false;
    return true;
}

inline void WriteArchitectureEdits(std::ostream &out,const std::vector<ArchitectureEdit> &edits)
{
    out.imbue(std::locale::classic());
    out<<"ARCEDIT2 "<<edits.size()<<'\n'<<std::setprecision(17);
    for(const auto &e:edits)out<<e.id<<' '<<e.owner<<' '<<e.model<<' '<<e.root.x<<' '<<e.root.y<<' '
        <<e.z<<' '<<e.yaw<<' '<<e.scale[0]<<' '<<e.scale[1]<<' '<<e.scale[2]<<' '<<int(e.hidden)<<'\n';
}

inline bool ReadArchitectureEdits(std::istream &in,std::vector<ArchitectureEdit> &out,size_t models,int width,int height)
{
    in.imbue(std::locale::classic());
    std::string magic;size_t count;
    if(!(in>>magic>>count)||(magic!="ARCEDIT1"&&magic!="ARCEDIT2")||count>ArchitectureEditLimit)return false;
    std::vector<ArchitectureEdit> result;
    for(size_t i=0;i<count;++i) {
        ArchitectureEdit e;
        if(!(in>>e.id>>e.owner>>e.model>>e.root.x>>e.root.y>>e.z>>e.yaw>>e.scale[0]>>e.scale[1]>>e.scale[2]))return false;
        if(magic=="ARCEDIT2") {
            int hidden=0;
            if(!(in>>hidden)||(hidden!=0&&hidden!=1))return false;
            e.hidden=hidden==1;
        }
        if(!ArchitectureEditValid(e,models,width,height))return false;
        for(const auto &p:result)if(p.id==e.id||(e.owner&&p.owner==e.owner))return false;
        result.push_back(e);
    }
    in>>std::ws;if(!in.eof())return false;
    out=std::move(result);return true;
}

inline std::string ArchitectureEditsJson(const std::vector<ArchitectureEdit> &edits,bool blank=false,const std::vector<ArchitectureDeletion> &deleted={})
{
    std::ostringstream out;out.imbue(std::locale::classic());out<<std::setprecision(17);
    out<<"{\"schema\":\"architecture-edits-v3\",\"scene\":\""<<(blank?"blank":"generated")<<"\",\"units\":\"world_tiles\",\"yaw_units\":\"degrees_about_z\",\"scale_space\":\"model_local_xyz\",\"placements\":[";
    bool first=true;
    for(const auto &e:edits) {
        if(ArchitectureOriginDeleted(deleted,e.owner))continue;
        if(!first)out<<',';
        first=false;
        out<<"{\"id\":"<<e.id<<",\"owner\":\""<<e.owner<<"\",\"model\":"<<e.model
            <<",\"position\":["<<e.root.x<<','<<e.root.y<<','<<e.z<<"],\"yaw\":"<<e.yaw
            <<",\"hidden\":"<<(e.hidden?"true":"false")<<",\"scale\":["<<e.scale[0]<<','<<e.scale[1]<<','<<e.scale[2]<<"]}";
    }
    out<<"],\"deleted_origins\":[";
    first=true;
    if(!blank)for(const auto &d:deleted) {
        if(!first)out<<',';
        first=false;
        out<<"{\"owner\":\""<<d.owner<<"\",\"source_cells\":"<<d.cells.size()<<'}';
    }
    out<<"]}";return out.str();
}

// Shared 2D/3D browser categories. Filtering affects authoring selection,
// not scene visibility, native gameplay or the model identity.
enum class ArchitectureCategory : uint8_t { All, Buildings, Halls, Walls, Props };
inline bool ArchitectureCategoryMatches(ArchitectureCategory category,ArchitectureKind kind)
{
    return category==ArchitectureCategory::All||unsigned(category)==unsigned(kind);
}
inline size_t ArchitectureBrowse(const ArchitectureCatalog &catalog,size_t current,ArchitectureCategory category,int direction)
{
    if(catalog.empty())return 0;
    current%=catalog.size();
    for(size_t n=1;n<=catalog.size();++n) {
        const size_t i=(current+(direction<0?catalog.size()-n:n))%catalog.size();
        if(catalog[i].available&&ArchitectureCategoryMatches(category,catalog[i].kind))return i;
    }
    return current;
}

// Renderer-neutral map projection: the same world coordinate is stored by
// 2D pinpoint and by the 3D editor, regardless of viewport size/zoom.
struct ArchitectureMapView {
    Vec2 center;
    double pixelsPerTile;
    int width,height;
    Vec2 Screen(Vec2 world)const {
        return {(world.x-center.x)*pixelsPerTile+width*.5,(world.y-center.y)*pixelsPerTile+height*.5};
    }
    Vec2 World(Vec2 screen)const {
        return {(screen.x-width*.5)/pixelsPerTile+center.x,(screen.y-height*.5)/pixelsPerTile+center.y};
    }
};
inline ArchitectureMapView MakeArchitectureMapView(Vec2 center,int width,int height,int worldWidth,int worldHeight,double zoom)
{
    return {center,std::max(.01,std::min(double(width)/std::max(1,worldWidth),double(height)/std::max(1,worldHeight))*std::clamp(zoom,1.,32.)),width,height};
}
inline Vec2 ClampArchitecturePoint(Vec2 p,int width,int height)
{
    return {std::clamp(p.x,0.,double(width)-.01),std::clamp(p.y,0.,double(height)-.01)};
}
// Detached authoring camera: only world extent, never game collision,
// occupancy, pathfinding or actor positions.
inline Vec2 ArchitectureFreeCameraStep(Vec2 position,Vec2 movement,int width,int height)
{
    const double length=std::hypot(movement.x,movement.y);
    return length<.01?position:ClampArchitecturePoint(position+movement*(.24/std::max(1.,length)),width,height);
}
inline constexpr std::array<double,4> ArchitectureRotationSteps{45.,5.,1.,.1};
inline constexpr std::array<double,4> ArchitecturePositionSteps{.25,.1,.025,.005};
inline constexpr std::array<double,4> ArchitectureScaleSteps{.25,.1,.025,.005};
inline double ArchitectureRotate(double yaw,double delta)
{
    double a=std::fmod(yaw+delta,360.);
    if(a<0)a+=360.;
    return a>=360?0:a;
}
inline std::array<Vec2,4> ArchitectureFootprintCorners(const ArchitectureEdit &e,const ArchitectureModel &m)
{
    const double w=m.width*e.scale[0]*.5,d=m.depth*e.scale[1]*.5;
    const auto f=Forward(e.yaw*Pi/180.),r=Right(e.yaw*Pi/180.);
    return {e.root-f*w-r*d,e.root+f*w-r*d,e.root+f*w+r*d,e.root-f*w+r*d};
}
inline bool ArchitecturePointInFootprint(const ArchitectureEdit &e,const ArchitectureModel &m,Vec2 point,double tolerance=0.)
{
    const auto p=point-e.root;
    const auto f=Forward(e.yaw*Pi/180.),r=Right(e.yaw*Pi/180.);
    return std::abs(p.x*f.x+p.y*f.y)<=m.width*e.scale[0]*.5+tolerance
        &&std::abs(p.x*r.x+p.y*r.y)<=m.depth*e.scale[1]*.5+tolerance;
}

// Oriented footprint hit test along the camera's horizontal aim direction.
inline double ArchitecturePickDistance(const ArchitectureEdit &e,const ArchitectureModel &m,Vec2 origin,double yaw)
{
    const double a=e.yaw*Pi/180.,c=std::cos(a),s=std::sin(a);
    const auto local=[&](Vec2 p){return Vec2{p.x*c+p.y*s,-p.x*s+p.y*c};};
    const auto o=local(origin-e.root),d=local(Forward(yaw));
    double entryDistance=0,exitDistance=64;
    const auto clip=[&](double pos,double dir,double h) {
        if(std::abs(dir)<1e-10)return std::abs(pos)<=h;
        double l=(-h-pos)/dir,r=(h-pos)/dir;
        if(l>r)std::swap(l,r);
        entryDistance=std::max(entryDistance,l);exitDistance=std::min(exitDistance,r);return entryDistance<=exitDistance;
    };
    return clip(o.x,d.x,m.width*e.scale[0]*.5)&&clip(o.y,d.y,m.depth*e.scale[1]*.5)?entryDistance:1e9;
}

} // namespace devilution::first_person
