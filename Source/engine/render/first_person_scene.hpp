#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <vector>

#include "engine/render/first_person_world.hpp"
#include "engine/render/first_person_actor_presentation.hpp"
#include "engine/render/first_person_surface.hpp"
#include "engine/render/first_person_architecture.hpp"
#include "engine/render/first_person_kayo_filter.hpp"

namespace devilution::first_person {

// Frame-owned indexed images. IDs are local to the immutable snapshot;
// a backend can cache GPU uploads by content fingerprint, dimensions and
// byte equality. Source-address memoization is only valid within a capture,
// for immutable level/frame storage, never for stack or changing pixels.
using MaterialId = uint32_t;
constexpr MaterialId NoMaterial = std::numeric_limits<MaterialId>::max();
struct OwnedIndexedImage {
    int width, height;
    uint64_t fingerprint;
    std::vector<uint8_t> pixels;
};

class SceneMaterials {
public:
    static bool IsValidImage(const uint8_t *pixels, int width, int height)
    {
        return pixels != nullptr && width > 0 && height > 0 && width <= 8192 && height <= 8192;
    }

    MaterialId Intern(const uint8_t *pixels,int w,int h,bool stable=false)
    {
        if (!IsValidImage(pixels, w, h))
            throw std::invalid_argument("Invalid scene image");
        const auto key=std::make_tuple(reinterpret_cast<uintptr_t>(pixels),w,h);
        if(stable) {
            const auto found=borrowed_.find(key);
            if(found!=borrowed_.end())return found->second;
        }
        const size_t count=size_t(w)*h;
        uint64_t hash=14695981039346656037ULL;
        for(size_t i=0;i<count;++i){hash^=pixels[i];hash*=1099511628211ULL;}
        const auto range=hashes_.equal_range(hash);
        for(auto it=range.first;it!=range.second;++it) {
            const auto &image=images_[it->second];
            if(image.width==w&&image.height==h&&std::equal(image.pixels.begin(),image.pixels.end(),pixels)) {
                if(stable)borrowed_.emplace(key,it->second);
                return it->second;
            }
        }
        constexpr size_t MaxOwnedImageBytes=64U*1024U*1024U;
        if(count>MaxOwnedImageBytes-ownedBytes_)throw std::runtime_error("Scene image memory budget exceeded");
        if(images_.size()>=NoMaterial)throw std::overflow_error("Scene image ID overflow");
        const auto id=static_cast<MaterialId>(images_.size());
        images_.push_back({w,h,hash,std::vector<uint8_t>(pixels,pixels+count)});
        ownedBytes_+=count;
        hashes_.emplace(hash,id);
        if(stable)borrowed_.emplace(key,id);
        return id;
    }
    const OwnedIndexedImage &Get(MaterialId id)const{return images_.at(id);}
    const std::vector<OwnedIndexedImage> &Images()const{return images_;}
    void Seal() { borrowed_.clear(); hashes_.clear(); }
    void BeginLiveFrame() { borrowed_.clear(); }
    size_t OwnedBytes() const { return ownedBytes_; }
private:
    size_t ownedBytes_=0;
    std::vector<OwnedIndexedImage> images_;
    std::map<std::tuple<uintptr_t,int,int>,MaterialId> borrowed_;
    std::multimap<uint64_t,MaterialId> hashes_;
};

struct SceneView {
    Vec2 camera;
    double yaw, pitch, eyeHeight, roomHeight, planeScale, focal, horizon, farPlane;
    int width,height;
    bool isometric=false;
    double screenOriginX=0;
    bool perspectivePitch=false;
};
inline Vec2 KayoPanoramaUv(const SceneView& view,double x,double y)
{
    const auto basis=PerspectiveBasis::FromSlope(view.perspectivePitch?view.pitch:0.);
    const double center=view.perspectivePitch?view.horizon-view.pitch*view.focal:view.horizon;
    const double side=(x-view.width*.5)/view.focal,down=(y-center)/view.focal;
    const double forward=basis.cosine+basis.sine*down,z=basis.sine-basis.cosine*down;
    const double elev=std::atan2(z,std::hypot(forward,side));
    return {(view.yaw+std::atan2(side,forward))/(2*Pi),std::clamp((Pi*.5-elev)/(Pi*.5+Pi/16),0.,1.-1./512)};
}
struct SceneTriangle {
    std::array<MeshVertex,3> vertices;
    MaterialId image;
    int light;
    uint32_t visualKey=0;
    bool kayoFiltered=false;
    bool sourceLit=false,sourceLiquid=false,sourceShore=false;
    uint32_t sourceRowSet=NoMaterial;
};
struct SceneCell {
    int x,y;
    MaterialId floor;
    std::array<MaterialId,2> walls;
    int nativeLight;
    bool solidWall, floorHole;
    SurfaceType surface=SurfaceType::Native;
    MaterialId ceiling=NoMaterial; // optional phase-dependent authored surface
};
struct ScenePanel {
    int x,y,face;
    double thickness;
    PanelBounds bounds;
    MaterialId image;
    int nativeLight;
};
enum class SceneEntityKind : uint8_t { Anonymous, Towner, Monster, Object, Corpse, Player, Item, Missile, Scenery };
struct SceneEntityId {
    SceneEntityKind kind = SceneEntityKind::Anonymous;
    uintptr_t slot = 0;
    uint64_t incarnation = 0;
};
struct SceneBillboard {
    Vec2 position;
    double elevation,worldWidth,worldHeight,basePadding;
    MaterialId image,translation;
    int light;
    // Legacy software billboard rounded screen rectangle, for parity tests.
    int left,top,width,height;
    SceneEntityId entity {};
    uint32_t visualKey=0;
    std::shared_ptr<const ActorReliefGrid> actorRelief {};
    ActorReliefMode reliefMode=ActorReliefMode::Normal;
    std::optional<ActorWarpGrid> actorWarp {};
    bool energyField=false;
};
enum class SceneDrawKind:uint8_t { Triangle,Billboard };
struct SceneDraw { SceneDrawKind kind; size_t index; };
struct LabGeometry;
struct GeometryLabScene {
    std::shared_ptr<const LabGeometry> geometry;
    uint32_t triangles=0;
    unsigned cap=0;
    bool clay=false, raw=false, frustum=true, active=false, sustained=false;
    int thermal=-1;
    bool worldReplacement=false;
};
struct SceneFrame {
    GeometryLabScene lab;
    ActorReliefEvidence reliefEvidence {};
    SceneView view {};
    uint64_t sequence=0, materialGeneration=0, terrainRevision=0, lightRevision=0;
    bool liveCapture=false, terrainRetained=false;
    std::vector<uint64_t> terrainStamp;
    void BeginLiveFrame()
    {
        lab = {};
        reliefEvidence = {};
        materials.BeginLiveFrame();
        triangles.clear();
        sourceLight={};sourceRowSets.clear();sourceRowLookup.clear();
        billboards.clear();
        draws.clear();
        invalidMeshTriangles = 0;
        terrainRetained = false;
    }
    bool town=false;
    int x0=0,y0=0,x1=0,y1=0;
    MaterialId floorFallback=NoMaterial,ceiling=NoMaterial,wallFallback=NoMaterial;
    uint8_t skyColor=0;
    MaterialId skyImage=NoMaterial;
    std::vector<MaterialId> kayoFilteredMaterials;
    bool IsKayoFiltered(MaterialId id) const {return std::find(kayoFilteredMaterials.begin(),kayoFilteredMaterials.end(),id)!=kayoFilteredMaterials.end();}
    size_t missingTerrainMaterials=0,missingPanelMaterials=0,invalidTiles=0,invalidMeshTriangles=0;
    bool Complete()const{return missingTerrainMaterials==0&&missingPanelMaterials==0&&invalidTiles==0&&invalidMeshTriangles==0;}
    std::array<std::array<uint8_t,3>,256> palette {};
    std::vector<std::array<uint8_t,256>> lighting;
    SceneMaterials materials;
    SourceLightField sourceLight;
    std::vector<std::vector<MaterialId>> sourceRowSets;
    std::map<std::tuple<uintptr_t,int,int,unsigned>,uint32_t> sourceRowLookup;
    std::vector<SceneCell> cells; // x-major, y-minor
    std::vector<ScenePanel> panels;
    std::vector<SceneTriangle> triangles;
    std::vector<SceneBillboard> billboards;
    std::vector<SceneDraw> draws;
    const SceneCell *Cell(int x,int y)const
    {
        if(x<x0||x>=x1||y<y0||y>=y1)return nullptr;
        return &cells.at(size_t(x-x0)*(y1-y0)+y-y0);
    }
    void AddTriangle(const WorldTriangle&t,uint32_t visualKey=0)
    {
        if (!SceneMaterials::IsValidImage(t.material.pixels, t.material.width, t.material.height)) {
            ++invalidMeshTriangles;
            return;
        }
        // Tiny arrow textures can be stack temporaries, so hash by value.
        const auto id=materials.Intern(t.material.pixels,t.material.width,t.material.height,
            t.material.width*t.material.height>1);
        draws.push_back({SceneDrawKind::Triangle,triangles.size()});
        uint32_t rowSet=NoMaterial;
        if(t.material.sourceLight&&t.material.sourceRowCount) {
            const auto key=std::make_tuple(reinterpret_cast<uintptr_t>(t.material.sourceRows[0]),t.material.width,t.material.height,unsigned(t.material.sourceRowCount));
            auto found=sourceRowLookup.find(key);
            if(found!=sourceRowLookup.end())rowSet=found->second;
            else {
                if(t.material.sourceRowCount>t.material.sourceRows.size())throw std::runtime_error("Invalid source light rows");
                rowSet=uint32_t(sourceRowSets.size());
                std::vector<MaterialId> ids;
                for(unsigned i=0;i<t.material.sourceRowCount;++i)
                    ids.push_back(materials.Intern(t.material.sourceRows[i],t.material.width,t.material.height,true));
                sourceRowSets.push_back(std::move(ids));sourceRowLookup.emplace(key,rowSet);
            }
        }
        triangles.push_back({t.vertices,id,t.material.light,visualKey,t.material.kayoFiltered,
            t.material.sourceLight!=nullptr,t.material.sourceLiquid,t.material.sourceShore,rowSet});
    }
    void AddBillboard(SceneBillboard b)
    {
        draws.push_back({SceneDrawKind::Billboard,billboards.size()});
        billboards.push_back(b);
    }
};

// The legacy light equation is shared by the CPU and future GPU consumer.
// Native light and distance are not baked into terrain mesh vertices.
inline int SceneLight(bool town,int native,double distance,bool side,int levels)
{
    if(town)return std::clamp(static_cast<int>(distance/12)+(side?1:0),0,5);
    if(native<0)return levels-1;
    const int lantern=static_cast<int>(1+distance*.8);
    return std::clamp(std::min(native,lantern)+(side?1:0),0,levels-1);
}

// GPU-ready terrain face descriptions, independent of rasterization.
// Floor/ceiling/wall index zero uses an opaque fallback, unlike sprite
// and mesh alpha-test. Wall UVs reproduce DDA orientation and 12..127 crop.
enum class TerrainKind:uint8_t { Floor,Ceiling,Wall,Bank };
struct TerrainFace {
    std::array<MeshVertex,4> vertices;
    MaterialId image,fallback;
    TerrainKind kind;
    int lightX,lightY;
    bool side;
    int ownerX, ownerY;
};
template<class Submit>
void EmitSceneTerrain(const SceneFrame &scene,Submit &&submit)
{
    const double z=scene.view.roomHeight;
    for(const auto &c:scene.cells) {
        const double x=c.x,y=c.y;
        const Vec2 a{x,y},b{x+1,y},d{x,y+1},e{x+1,y+1};
        const double floorZ=SurfaceHeight(c.surface);
        if(!c.floorHole)
            submit(TerrainFace{{MeshVertex{a,floorZ,0,0},MeshVertex{b,floorZ,1,0},MeshVertex{e,floorZ,1,1},MeshVertex{d,floorZ,0,1}},
                c.floor,scene.floorFallback,TerrainKind::Floor,c.x,c.y,false,c.x,c.y});
        if(!scene.town&&scene.skyImage==NoMaterial&&!scene.view.isometric)
            submit(TerrainFace{{MeshVertex{a,z,0,0},MeshVertex{d,z,0,1},MeshVertex{e,z,1,1},MeshVertex{b,z,1,0}},
                c.ceiling==NoMaterial?scene.ceiling:c.ceiling,scene.floorFallback,TerrainKind::Ceiling,c.x,c.y,false,c.x,c.y});
        // Raised banks and bridge sides between the dry deck/ground and
        // recessed water. Emit each edge once from its higher owner.
        if (!c.floorHole && !c.solidWall) {
            const auto bank=[&](int nx,int ny,Vec2 u0,Vec2 u1,bool side) {
                const auto *neighbor=scene.Cell(nx,ny);
                if(!neighbor || neighbor->floorHole || neighbor->solidWall) return;
                const double lower=SurfaceHeight(neighbor->surface);
                if(lower>=floorZ)return;
                submit(TerrainFace{{MeshVertex{u0,lower,0,1},MeshVertex{u1,lower,1,1},
                    MeshVertex{u1,floorZ,1,0},MeshVertex{u0,floorZ,0,0}},
                    c.floor,scene.floorFallback,TerrainKind::Bank,c.x,c.y,side,c.x,c.y});
            };
            bank(c.x-1,c.y,d,a,false); bank(c.x+1,c.y,b,e,false);
            bank(c.x,c.y-1,a,b,true); bank(c.x,c.y+1,e,d,true);
        }
        if(!c.solidWall)continue;
        // Only exposed boundaries. Neighbors outside the captured rectangle
        // are omitted: it already includes a one-cell far-clip margin.
        const auto face=[&](int nx,int ny,Vec2 u0,Vec2 u1,bool side){
            const auto *neighbor=scene.Cell(nx,ny);
            if(!neighbor||neighbor->solidWall)return;
            constexpr double top=12.0/128, bottom=1.0;
            submit(TerrainFace{{MeshVertex{u0,0,0,bottom},MeshVertex{u1,0,1,bottom},
                MeshVertex{u1,z,1,top},MeshVertex{u0,z,0,top}},
                c.walls[side?1:0],scene.wallFallback,TerrainKind::Wall,nx,ny,side,c.x,c.y});
        };
        face(c.x-1,c.y,d,a,false);
        face(c.x+1,c.y,b,e,false);
        face(c.x,c.y-1,a,b,true);
        face(c.x,c.y+1,e,d,true);
    }
}
} // namespace devilution::first_person
