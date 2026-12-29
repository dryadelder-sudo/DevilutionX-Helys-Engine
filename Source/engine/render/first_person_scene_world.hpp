#pragma once
#include "engine/render/first_person_scene.hpp"
#include <cmath>
#include <stdexcept>
namespace devilution::first_person {

// Model-space world geometry shared by the diagnostic and future indexed
// GPU material pass. Native simulation and the original CPU reference are
// unchanged. Texture IDs remain local to the source SceneFrame.
enum class WorldSurfaceKind:uint8_t { Floor, Ceiling, Wall, Mesh, Panel };
struct WorldSurfaceTriangle {
    std::array<MeshVertex,3> vertices;
    WorldSurfaceKind kind;
    MaterialId image,fallback;
    int lightX,lightY,light;
    bool side;
    // Occupied rectangle in panel texel space; used to sample side faces
    // inside the same prism rather than crossing into a transparent neighbor.
    std::array<double,4> sampleBounds{};
    bool kayoFiltered=false;
    bool sourceLit=false,sourceLiquid=false,sourceShore=false;
    uint32_t sourceRowSet=NoMaterial;
};

// Each nonzero texel in the legacy panel represents an occupied vertical
// prism (TracePanel). Coalesce identical horizontal runs across rows;
// do not fill holes with a single bounding box. Face zero reverses U
// exactly as TracePanel(..., face == 0). Adjacent prisms may retain internal
// faces; the union of their exterior boundaries is the intended volume.
template<class Submit>
void EmitScenePanelGeometry(const SceneFrame &scene,const ScenePanel &p,Submit &&submit)
{
    if(p.face!=0&&p.face!=1)throw std::runtime_error("Invalid panel face");
    const auto &image=scene.materials.Get(p.image);
    if(image.width!=64||image.height!=128||!std::isfinite(p.thickness)||p.thickness<=0||p.thickness>1||
        p.bounds.x0<0||p.bounds.x1>64||p.bounds.y0<0||p.bounds.y1>128||
        p.bounds.x0>=p.bounds.x1||p.bounds.y0>=p.bounds.y1)
        throw std::runtime_error("Invalid panel geometry");
    const auto box=[&](int a,int b,int top,int bottom) {
        const double u0=a/64.0,u1=b/64.0,v0=top/128.0,v1=bottom/128.0;
        const double z0=scene.view.roomHeight*(1-v1),z1=scene.view.roomHeight*(1-v0);
        const auto vertex=[&](double u,double cross,double z,double v) {
            const Vec2 xy=p.face==0?Vec2{p.x+cross,p.y+1-u}:Vec2{p.x+u,p.y+cross};
            // UVs retained; the final indexed/side sampling policy belongs
            // to Core3.3. Constant edge U on a side is intentional.
            return MeshVertex{xy,z,u,v};
        };
        const MeshVertex A=vertex(u0,0,z0,v1),B=vertex(u1,0,z0,v1),
            C=vertex(u1,p.thickness,z0,v1),D=vertex(u0,p.thickness,z0,v1),
            E=vertex(u0,0,z1,v0),F=vertex(u1,0,z1,v0),
            G=vertex(u1,p.thickness,z1,v0),H=vertex(u0,p.thickness,z1,v0);
        const auto quad=[&](MeshVertex a,MeshVertex b,MeshVertex c,MeshVertex d) {
            submit(WorldSurfaceTriangle{{a,b,c},WorldSurfaceKind::Panel,p.image,NoMaterial,p.x,p.y,p.nativeLight,p.face!=0,{u0,u1,v0,v1}});
            submit(WorldSurfaceTriangle{{a,c,d},WorldSurfaceKind::Panel,p.image,NoMaterial,p.x,p.y,p.nativeLight,p.face!=0,{u0,u1,v0,v1}});
        };
        quad(A,B,F,E);quad(B,C,G,F);quad(C,D,H,G);
        quad(D,A,E,H);quad(E,F,G,H);quad(D,C,B,A);
    };
    using Run=std::pair<int,int>;
    std::map<Run,int> active;
    for(int y=p.bounds.y0;y<=p.bounds.y1;++y) {
        std::map<Run,int> next;
        if(y<p.bounds.y1) {
            int x=p.bounds.x0;
            while(x<p.bounds.x1) {
                if(image.pixels[size_t(y)*64+x]==0){++x;continue;}
                const int start=x;
                while(x<p.bounds.x1&&image.pixels[size_t(y)*64+x]!=0)++x;
                const Run run{start,x};
                const auto old=active.find(run);
                next.emplace(run,old==active.end()?y:old->second);
            }
        }
        for(const auto &entry:active)
            if(next.find(entry.first)==next.end())box(entry.first.first,entry.first.second,entry.second,y);
        active=std::move(next);
    }
}

// Retain model-space faces while the captured grid and its topology match.
// The next frame supplies every material and lighting value.
class WorldTerrainCache {
public:
    template<class Submit>
    void Emit(const SceneFrame &scene, Submit &&submit)
    {
        constexpr size_t MaxCells = 16384;
        if (scene.cells.size() > MaxCells) {
            EmitSceneTerrain(scene, submit);
            return;
        }

        const std::array<int, 4> bounds { scene.x0, scene.x1, scene.y0, scene.y1 };
        const auto matchesCell = [](const SceneCell &a, const SceneCell &b) {
            return a.x == b.x && a.y == b.y && a.solidWall == b.solidWall && a.floorHole == b.floorHole && a.surface == b.surface;
        };
        if (bounds_ != bounds || town_ != scene.town || sky_ != (scene.skyImage!=NoMaterial) || iso_ != scene.view.isometric || roomHeight_ != scene.view.roomHeight
            || !std::equal(topology_.begin(), topology_.end(), scene.cells.begin(), scene.cells.end(), matchesCell)) {
            faces_.clear();
            EmitSceneTerrain(scene, [&](TerrainFace face) {
                face.image = face.fallback = NoMaterial;
                faces_.push_back(face);
            });
            topology_ = scene.cells;
            bounds_ = bounds;
            town_ = scene.town;sky_=scene.skyImage!=NoMaterial;
            iso_ = scene.view.isometric;
            roomHeight_ = scene.view.roomHeight;
        }

        for (auto face : faces_) {
            const auto *owner = scene.Cell(face.ownerX, face.ownerY);
            if (owner == nullptr)
                throw std::runtime_error("Invalid cached terrain face owner");
            face.image = (face.kind == TerrainKind::Floor || face.kind == TerrainKind::Bank) ? owner->floor
                : face.kind == TerrainKind::Ceiling ? (owner->ceiling==NoMaterial?scene.ceiling:owner->ceiling) : owner->walls[face.side];
            face.fallback = face.kind == TerrainKind::Wall ? scene.wallFallback : scene.floorFallback;
            submit(face);
        }
    }

private:
    std::array<int, 4> bounds_ {};
    bool town_ = false, iso_ = false, sky_=false;
    double roomHeight_ = 0;
    std::vector<SceneCell> topology_;
    std::vector<TerrainFace> faces_;
};

template<class Submit,class PanelVisible>
void EmitSceneWorld(const SceneFrame &scene,Submit &&submit,PanelVisible &&panelVisible, WorldTerrainCache *terrainCache = nullptr, bool includeTerrain = true, bool includeMeshes = true)
{
    const auto material=[&](MaterialId id){ (void)scene.materials.Get(id); };
    const auto emitTerrain = [&](const TerrainFace &face) {
        material(face.image);material(face.fallback);
        const auto kind=face.kind==TerrainKind::Floor?WorldSurfaceKind::Floor:
            face.kind==TerrainKind::Ceiling?WorldSurfaceKind::Ceiling:WorldSurfaceKind::Wall;
        const auto *cell=scene.Cell(face.lightX,face.lightY);
        const int light=cell?cell->nativeLight:-1;
        const auto &v=face.vertices;
        submit(WorldSurfaceTriangle{{v[0],v[1],v[2]},kind,face.image,face.fallback,face.lightX,face.lightY,light,face.side});
        submit(WorldSurfaceTriangle{{v[0],v[2],v[3]},kind,face.image,face.fallback,face.lightX,face.lightY,light,face.side});
    };
    if (includeTerrain) {
        if (terrainCache != nullptr)
            terrainCache->Emit(scene, emitTerrain);
        else
            EmitSceneTerrain(scene, emitTerrain);
    }
    if (includeMeshes) for(const auto &mesh:scene.triangles) {
        material(mesh.image);
        submit(WorldSurfaceTriangle{mesh.vertices,WorldSurfaceKind::Mesh,mesh.image,NoMaterial,0,0,mesh.light,false,{},mesh.kayoFiltered,mesh.sourceLit,mesh.sourceLiquid,mesh.sourceShore,mesh.sourceRowSet});
    }
    for(const auto &panel:scene.panels)
        if(panelVisible(panel))EmitScenePanelGeometry(scene,panel,submit);
}
} // namespace devilution::first_person
