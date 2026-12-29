#pragma once
#include "engine/render/first_person_scene_world.hpp"
#include "engine/render/first_person_iso_projection.hpp"
#include "engine/render/first_person_visual_replacement.hpp"
#include "engine/render/first_person_indexed_material.hpp"
#include <stdexcept>
#include <limits>
#include <cstring>
namespace devilution::first_person {
inline constexpr std::array<std::array<uint8_t,3>,8> WorldColors {{
    {{0,0,0}},{{112,112,112}},{{160,160,160}},{{64,80,112}},
    {{144,104,64}},{{64,200,112}},{{224,176,48}},{{208,80,224}}
}};
struct WorldProbeVertex {
    float x,y,z,w,r,g,b;
    float u=0,v=0;
    uint32_t image=0,fallback=NoMaterial,kind=0,flags=0;
    int32_t light=0;
};
struct WorldBufferRange {
    size_t offset, size;
};
inline std::vector<WorldBufferRange> WorldDirtyRanges(const uint8_t *current, size_t size,
    const std::vector<uint8_t> &previous, size_t immutableStart = 0, size_t immutableEnd = 0, size_t blockSize = 4096)
{
    std::vector<WorldBufferRange> ranges;
    for (size_t offset = 0; offset < size;) {
        if (offset >= immutableStart && offset < immutableEnd) {
            offset = immutableEnd;
            continue;
        }
        const size_t end = offset < immutableStart ? std::min(size, immutableStart) : size;
        const size_t count = std::min(blockSize, end - offset);
        if (offset + count > previous.size() || std::memcmp(current + offset, previous.data() + offset, count) != 0) {
            if (!ranges.empty() && ranges.back().offset + ranges.back().size == offset)
                ranges.back().size += count;
            else
                ranges.push_back({ offset, count });
        }
        offset += count;
    }
    return ranges;
}

inline constexpr uint32_t ModelSpaceTerrain = 2048, ModelSpaceBillboard = 4096, ActorReliefGridDebug = 16384;
struct WorldCameraPush {
    std::array<float, 4> axis; // forward.xy, right.xy
    std::array<float, 4> lens; // camera.xy, focal X, focal Y
    std::array<float, 4> depth; // eye height, horizon, far scale, viewport fraction
    uint32_t billboardOrder = uint32_t(ResidentWorldMaterials::BillboardOrder);
    uint32_t geometryMode=0, geometryColor=0;
    uint32_t projectionMode=0;
    float originX=0, isoDepthScale=0;
    float pitchCos=1,pitchSin=0;
};
inline WorldCameraPush BuildWorldCameraPush(const SceneView &view, float fraction)
{
    const auto f = Forward(view.yaw), r = Right(view.yaw);
    WorldCameraPush result{{float(f.x), float(f.y), float(r.x), float(r.y)},
        {float(view.camera.x), float(view.camera.y), float(2 * view.focal / view.width), float(2 * view.focal / view.height)},
        {float(view.eyeHeight), float(2 * view.horizon / view.height - 1), float(view.farPlane / (view.farPlane - .04)), fraction}};
    if(view.isometric) { result.projectionMode=1;result.originX=float(2*view.screenOriginX/view.width-1);result.isoDepthScale=float(1/(2*view.farPlane)); }
    if(view.perspectivePitch&&!view.isometric) {
        const auto basis=PerspectiveBasis::FromSlope(view.pitch);
        result.pitchCos=float(basis.cosine);result.pitchSin=float(basis.sine);
        result.depth[1]=float(2*(view.horizon-view.pitch*view.focal)/view.height-1);
    }
    return result;
}

struct WorldChunk {
    uint32_t first, count;
};
class ResidentTerrain {
public:
    static constexpr int ChunkSize = 8;
    const std::vector<WorldProbeVertex> &Vertices() const { return vertices_; }
    uint64_t Revision() const { return revision_; }
    size_t ChunkCount() const { return chunks_.size(); }
    size_t geometryChunks = 0, lightChunks = 0;
    bool boundsChanged = false, compacted = false;

    std::vector<WorldBufferRange> DirtySince(uint64_t revision) const
    {
        std::vector<WorldBufferRange> ranges;
        for (const auto &entry : chunks_) {
            const auto &chunk = entry.second;
            if (chunk.revision > revision)
                ranges.push_back({ chunk.draw.first * sizeof(WorldProbeVertex), chunk.draw.count * sizeof(WorldProbeVertex) });
        }
        std::sort(ranges.begin(), ranges.end(), [](const auto &a, const auto &b) { return a.offset < b.offset; });
        size_t used = 0;
        for (const auto range : ranges) {
            if (used && ranges[used-1].offset + ranges[used-1].size == range.offset)
                ranges[used-1].size += range.size;
            else
                ranges[used++] = range;
        }
        ranges.resize(used);
        return ranges;
    }

    void Refresh(const SceneFrame &scene, WorldMaterialData &material)
    {
        geometryChunks = lightChunks = 0;
        boundsChanged = compacted = false;
        if (scene.terrainRevision != 0 && scene.terrainRevision == sourceTerrain_) {
            if (scene.lightRevision != sourceLight_) RefreshLight(scene);
            sourceLight_ = scene.lightRevision;
            return;
        }

        const std::array<int, 4> bounds { scene.x0, scene.x1, scene.y0, scene.y1 };
        boundsChanged = bounds != bounds_;
        const auto origin = [](int coordinate) {
            const int remainder = (coordinate % ChunkSize + ChunkSize) % ChunkSize;
            return coordinate - remainder;
        };
        std::map<Key, Candidate> groups;
        EmitSceneTerrain(scene, [&](const TerrainFace &face) {
            auto &group = groups[{origin(face.ownerX), origin(face.ownerY)}];
            const auto image = material.Add(scene, face.image), back = material.Add(scene, face.fallback);
            const auto *cell = scene.Cell(face.lightX, face.lightY);
            const unsigned kind = face.kind == TerrainKind::Floor ? 1 + unsigned((face.lightX + face.lightY) & 1)
                : face.kind == TerrainKind::Ceiling ? 3 : 4;
            group.lightCells.emplace_back(face.lightX, face.lightY);
            for (unsigned index : { 0U, 1U, 2U, 0U, 2U, 3U }) {
                const auto &v = face.vertices[index];
                WorldProbeVertex vertex {float(v.position.x),float(v.position.y),float(v.height),1,0,0,0};
                vertex.u = float(v.u); vertex.v = float(v.v);
                vertex.image = image; vertex.fallback = back; vertex.kind = kind;
                vertex.flags = ModelSpaceTerrain | (face.side ? 1U : 0U)
                    | (face.kind == TerrainKind::Ceiling ? 2U : 0U)
                    | (scene.IsKayoFiltered(face.image) ? KayoFilteredFlag : 0U);
                vertex.light = cell ? cell->nativeLight : -1;
                group.vertices.push_back(vertex);
            }
        });

        constexpr size_t MaxVertices = 600000;
        size_t active = 0;
        size_t pending = 0;
        for (const auto &entry : groups) {
            active += entry.second.vertices.size();
            const auto old = chunks_.find(entry.first);
            if (old == chunks_.end() || old->second.draw.count != entry.second.vertices.size())
                pending += entry.second.vertices.size();
        }
        if (active > MaxVertices) throw std::runtime_error("Resident terrain vertex budget");
        // New or resized chunks first reuse released ranges. Compact only
        // when worst-case append would cross the bounded high-water mark.
        if (pending > MaxVertices - vertices_.size()) {
            vertices_.clear();
            chunks_.clear();
            free_.clear();
            compacted = true;
        }

        for (auto it = chunks_.begin(); it != chunks_.end();) {
            const auto found = groups.find(it->first);
            if (found != groups.end() && found->second.vertices.size() == it->second.draw.count) {
                ++it;
                continue;
            }
            const auto draw = it->second.draw;
            Release(draw.first, draw.count);
            it = chunks_.erase(it);
        }

        const auto sameGeometry = [](const WorldProbeVertex &a, const WorldProbeVertex &b) {
            return a.x == b.x && a.y == b.y && a.z == b.z && a.u == b.u && a.v == b.v
                && a.image == b.image && a.fallback == b.fallback && a.kind == b.kind && a.flags == b.flags;
        };
        for (auto &entry : groups) {
            auto &candidate = entry.second;
            auto [position, inserted] = chunks_.try_emplace(entry.first);
            auto &chunk = position->second;
            if (inserted)
                chunk.draw = { Allocate(candidate.vertices.size()), uint32_t(candidate.vertices.size()) };
            const auto old = vertices_.begin() + chunk.draw.first;
            if (inserted || chunk.lightCells != candidate.lightCells
                    || !std::equal(candidate.vertices.begin(), candidate.vertices.end(), old, sameGeometry)) {
                std::copy(candidate.vertices.begin(), candidate.vertices.end(), old);
                chunk.lightCells = std::move(candidate.lightCells);
                chunk.revision = revision_ + 1;
                ++geometryChunks;
            } else if (ApplyLight(scene, chunk)) {
                chunk.revision = revision_ + 1;
                ++lightChunks;
            }
        }
        if (geometryChunks || lightChunks) ++revision_;
        bounds_ = bounds;
        height_ = scene.view.roomHeight;
        sourceTerrain_ = scene.terrainRevision;
        sourceLight_ = scene.lightRevision;
    }

    std::vector<WorldChunk> Visible(const SceneView &view) const;

private:
    using Key = std::pair<int, int>;
    struct Candidate {
        std::vector<WorldProbeVertex> vertices;
        std::vector<Key> lightCells;
    };
    struct Chunk {
        WorldChunk draw {};
        std::vector<Key> lightCells;
        uint64_t revision = 0;
    };

    bool ApplyLight(const SceneFrame &scene, const Chunk &chunk)
    {
        bool changed = false;
        size_t vertex = chunk.draw.first;
        for (const auto &coords : chunk.lightCells) {
            const auto *cell = scene.Cell(coords.first, coords.second);
            const int light = cell ? cell->nativeLight : -1;
            if (vertices_[vertex].light != light) {
                changed = true;
                for (size_t i = 0; i < 6; ++i) vertices_[vertex + i].light = light;
            }
            vertex += 6;
        }
        return changed;
    }

    void RefreshLight(const SceneFrame &scene)
    {
        for (auto &entry : chunks_) {
            if (!ApplyLight(scene, entry.second)) continue;
            entry.second.revision = revision_ + 1;
            ++lightChunks;
        }
        if (lightChunks) ++revision_;
    }

    uint32_t Allocate(size_t count)
    {
        for (auto it = free_.begin(); it != free_.end(); ++it) {
            if (it->second < count) continue;
            const auto first = it->first;
            const auto remaining = it->second - count;
            free_.erase(it);
            if (remaining) free_.emplace(first + count, remaining);
            return uint32_t(first);
        }
        const auto first = uint32_t(vertices_.size());
        vertices_.resize(vertices_.size() + count);
        return first;
    }

    void Release(size_t first, size_t count)
    {
        auto after = free_.lower_bound(first);
        if (after != free_.end() && first + count == after->first) {
            count += after->second;
            free_.erase(after);
        }
        auto before = free_.lower_bound(first);
        if (before != free_.begin()) {
            --before;
            if (before->first + before->second == first) {
                first = before->first;
                count += before->second;
                free_.erase(before);
            }
        }
        free_.emplace(first, count);
    }

    std::map<Key, Chunk> chunks_;
    std::map<size_t, size_t> free_;
    std::vector<WorldProbeVertex> vertices_;
    std::array<int, 4> bounds_ {};
    double height_ = 0;
    uint64_t revision_ = 0, sourceTerrain_ = 0, sourceLight_ = 0;
};

class ResidentBillboards {
public:
    uint64_t reused = 0, revised = 0, created = 0, removed = 0;

    void Begin()
    {
        ++frame_;
        reused = revised = created = removed = 0;
    }

    void End()
    {
        for (auto it = entries_.begin(); it != entries_.end();) {
            if (it->second.seen == frame_) {
                ++it;
            } else {
                it = entries_.erase(it);
                ++removed;
            }
        }
    }

    void Emit(const SceneBillboard &b, MaterialId image, MaterialId translation, std::vector<WorldProbeVertex> &out)
    {
        const std::array<double, 6> transform { b.position.x, b.position.y, b.elevation,
            b.worldWidth, b.worldHeight, b.basePadding };
        Entry transient;
        Entry *entry = &transient;
        if (b.entity.kind != SceneEntityKind::Anonymous) {
            entry = &entries_[{ b.entity.kind, b.entity.slot }];
            if (entry->generation == 0 || entry->incarnation != b.entity.incarnation) {
                *entry = {};
                entry->generation = ++generation_;
                entry->incarnation = b.entity.incarnation;
                ++created;
            }
            entry->seen = frame_;
        }
        if (entry->revision == 0 || transform != entry->transform || image != entry->image
                || translation != entry->translation || b.light != entry->light) {
            entry->transform = transform;
            entry->image = image;
            entry->translation = translation;
            entry->light = b.light;
            ++entry->revision;
            ++revised;
            const float bottom = float(b.elevation - b.basePadding);
            const float top = float(b.elevation - b.basePadding + b.worldHeight);
            const float half = float(b.worldWidth * .5);
            constexpr std::array<unsigned, 6> Corners { 0, 1, 2, 0, 2, 3 };
            size_t i = 0;
            for (const auto corner : Corners) {
                auto &v = entry->vertices[i++];
                v = { float(b.position.x), float(b.position.y), corner < 2 ? top : bottom,
                    corner == 0 || corner == 3 ? -half : half, 0, 0, 0 };
                v.u = corner == 1 || corner == 2 ? 1 : 0;
                v.v = corner >= 2 ? 1 : 0;
                v.image = image; v.fallback = translation; v.kind = 7; v.light = b.light;
                v.flags = 16 | ModelSpaceTerrain | ModelSpaceBillboard;
            }
        } else {
            ++reused;
        }
        out.insert(out.end(), entry->vertices.begin(), entry->vertices.end());
    }

private:
    struct Entry {
        uint64_t seen = 0, incarnation = 0, generation = 0, revision = 0;
        std::array<double, 6> transform {};
        MaterialId image = NoMaterial, translation = NoMaterial;
        int light = 0;
        std::array<WorldProbeVertex, 6> vertices {};
    };
    uint64_t frame_ = 0, generation_ = 0;
    std::map<std::pair<SceneEntityKind, uintptr_t>, Entry> entries_;
};

// Billboard slots stay at fixed GPU offsets. A separate order stream preserves
// the collector's native traversal even when a slot is recycled or reorders.
class GpuBillboardSlots {
public:
    using Record = std::array<uint32_t, ResidentWorldMaterials::BillboardStride>;
    using Key = std::tuple<SceneEntityKind, uintptr_t, uint64_t, unsigned>;
    static constexpr size_t Capacity = ResidentWorldMaterials::BillboardSlots;

    const std::vector<Record> &Records() const { return records_; }
    uint64_t reused=0,revised=0,created=0,removed=0;

    void Begin()
    {
        ++frame_;
        occurrences_.clear();
        reused = revised = created = removed = 0;
    }

    uint32_t Add(const SceneBillboard &b, MaterialId image, MaterialId translation, unsigned ordinal)
    {
        const auto identity = std::make_tuple(b.entity.kind, b.entity.slot, b.entity.incarnation);
        const Key key = b.entity.kind == SceneEntityKind::Anonymous
            ? Key { b.entity.kind, 0, 0, ordinal }
            : Key { b.entity.kind, b.entity.slot, b.entity.incarnation, occurrences_[identity]++ };
        auto it = slots_.find(key);
        const bool inserted = it == slots_.end();
        if (inserted) {
            uint32_t slot;
            if (!free_.empty()) {
                slot = free_.back();
                free_.pop_back();
            } else {
                if (records_.size() == Capacity) return UINT32_MAX;
                slot = uint32_t(records_.size());
                records_.emplace_back();
            }
            it = slots_.emplace(key, Slot { slot, frame_ }).first;
            ++created;
        }
        it->second.seen = frame_;
        const float model[] { float(b.position.x), float(b.position.y),
            float(b.elevation - b.basePadding),
            float(b.elevation - b.basePadding + b.worldHeight), float(b.worldWidth * .5) };
        Record record {};
        std::memcpy(record.data(), model, sizeof(model));
        record[5] = image;
        record[6] = translation;
        record[7] = uint32_t(b.light);
        auto &stored = records_[it->second.index];
        if (inserted || stored != record) {
            stored = record;
            ++revised;
        } else {
            ++reused;
        }
        return it->second.index;
    }

    void End()
    {
        for (auto it = slots_.begin(); it != slots_.end();) {
            if (it->second.seen == frame_) ++it;
            else {
                free_.push_back(it->second.index);
                ++removed;
                it = slots_.erase(it);
            }
        }
    }

private:
    struct Slot { uint32_t index; uint64_t seen; };
    uint64_t frame_ = 0;
    std::map<Key, Slot> slots_;
    std::map<std::tuple<SceneEntityKind, uintptr_t, uint64_t>, unsigned> occurrences_;
    std::vector<Record> records_;
    std::vector<uint32_t> free_;
};

class ResidentMeshes {
public:
    uint64_t reused = 0, revised = 0;

    void Emit(const SceneFrame &scene, WorldMaterialData &material, std::vector<WorldProbeVertex> &out, const VisualReplacementLayer *replacements)
    {
        entries_.resize(scene.triangles.size());
        reused = revised = 0;
        for (size_t i = 0; i < entries_.size(); ++i) {
            const auto &mesh = scene.triangles[i];
            if (replacements && replacements->Contains(mesh.visualKey)) continue;
            const auto image = material.Add(scene, mesh.image);
            const auto rowAddress=material.AddSourceRows(scene,mesh.sourceRowSet);
            const uint32_t flags=4U|ModelSpaceTerrain|(mesh.kayoFiltered?KayoFilteredFlag:0U)
                |(mesh.sourceLit?SourceLightFlag:0U)|(mesh.sourceLiquid?SourceLiquidFlag:0U)|(mesh.sourceShore?SourceShoreFlag:0U)
                |(rowAddress!=NoMaterial?SourceRowsFlag:0U);
            auto &entry = entries_[i];
            const auto sameVertex = [](const MeshVertex &a, const MeshVertex &b) {
                return a.position.x == b.position.x && a.position.y == b.position.y
                    && a.height == b.height && a.u == b.u && a.v == b.v;
            };
            if (entry.image != image || entry.light != mesh.light || entry.flags!=flags || entry.rows!=rowAddress
                    || !std::equal(mesh.vertices.begin(), mesh.vertices.end(), entry.model.begin(), sameVertex)) {
                entry.image = image;
                entry.light = mesh.light;entry.flags=flags;entry.rows=rowAddress;
                entry.model = mesh.vertices;
                entry.degenerate = WorldProbeDegenerateForMesh(mesh.vertices);
                for (size_t j = 0; j < mesh.vertices.size(); ++j) {
                    const auto &v = mesh.vertices[j];
                    if (!std::isfinite(v.position.x) || !std::isfinite(v.position.y)
                            || !std::isfinite(v.height) || !std::isfinite(v.u) || !std::isfinite(v.v))
                        throw std::runtime_error("Invalid resident mesh vertex");
                    auto &p = entry.vertices[j];
                    p = { float(v.position.x), float(v.position.y), float(v.height), 1, 0, 0, 0 };
                    p.u = float(v.u); p.v = float(v.v); p.image = image; p.kind = 5;
                    p.flags=flags;p.fallback=rowAddress;p.light=mesh.light;
                }
                ++revised;
            } else {
                ++reused;
            }
            if (entry.degenerate) continue;
            if (out.size() > 999999 - 3) throw std::runtime_error("World vertex budget");
            out.insert(out.end(), entry.vertices.begin(), entry.vertices.end());
        }
    }

private:
    static bool WorldProbeDegenerateForMesh(const std::array<MeshVertex,3> &v);
    struct Entry {
        MaterialId image = NoMaterial;
        uint32_t flags=0,rows=NoMaterial;
        int light = 0;
        bool degenerate = false;
        std::array<MeshVertex,3> model {};
        std::array<WorldProbeVertex,3> vertices {};
    };
    std::vector<Entry> entries_;
};

struct WorldProbeGeometry {
    ActorReliefEvidence reliefEvidence {};
    uint32_t reliefDebugFlags=0;
    GeometryLabScene lab;
    SceneView labView;
    uint32_t clayPalette=0;
    VisualReplacementStats replacements;
    std::vector<WorldProbeVertex> vertices;
    unsigned width=64,height=64;
    WorldMaterialData material;
    WorldCameraPush camera {};
    size_t uiFirstVertex=0, skyVertices=0, atlasBytes=0;
    const GpuBillboardSlots *billboards = nullptr;
    std::vector<uint32_t> billboardOrder;
    size_t billboardFirstVertex = 0;
    bool terrainReused = false;
    const ResidentTerrain *residentTerrain = nullptr;
    std::vector<WorldChunk> terrainDraws;
    bool Textured()const{return !material.words.empty();}
    size_t terrain=0, meshes=0, panels=0, sprites=0, translatedSprites=0, culled=0, degenerate=0;
};
inline WorldProbeVertex WorldProbeProject(const SceneView &view,const MeshVertex &v,unsigned kind, Vec2 forward, Vec2 right)
{
    constexpr double nearClip=.04;
    const Vec2 delta=v.position-view.camera;
    const double flatDepth=delta.x*forward.x+delta.y*forward.y, side=delta.x*right.x+delta.y*right.y;
    const auto &color=WorldColors.at(kind);
    if(view.isometric) {
        const auto p=ProjectIso(delta,v.height,forward,right,view.focal,view.width,view.height,view.screenOriginX,view.horizon,view.farPlane);
        return {float(p.x),float(p.y),float(p.z),1,color[0]/255.f,color[1]/255.f,color[2]/255.f};
    }
    const auto basis=PerspectiveBasis::FromSlope(view.perspectivePitch?view.pitch:0.);
    const double down=view.eyeHeight-v.height,depth=basis.Depth(flatDepth,down);
    const double center=view.horizon-(view.perspectivePitch?view.pitch*view.focal:0.);
    return {float(side*2*view.focal/view.width),
        float((2*center/view.height-1)*depth+2*view.focal*basis.Down(flatDepth,down)/view.height),
        float(view.farPlane/(view.farPlane-nearClip)*(depth-nearClip)),float(depth),
        color[0]/255.0f,color[1]/255.0f,color[2]/255.0f};
}
inline WorldProbeVertex WorldProbeProject(const SceneView &view, const MeshVertex &vertex, unsigned kind)
{
    return WorldProbeProject(view, vertex, kind, Forward(view.yaw), Right(view.yaw));
}

// Reject only if every vertex is outside the SAME clip plane. Crossing
// triangles retain their original vertices for Vulkan homogeneous clipping.
template<size_t N>
inline bool WorldProbeOutside(const std::array<WorldProbeVertex,N>& v)
{
    return std::all_of(v.begin(),v.end(),[](auto p){return p.x < -p.w;})
        || std::all_of(v.begin(),v.end(),[](auto p){return p.x > p.w;})
        || std::all_of(v.begin(),v.end(),[](auto p){return p.y < -p.w;})
        || std::all_of(v.begin(),v.end(),[](auto p){return p.y > p.w;})
        || std::all_of(v.begin(),v.end(),[](auto p){return p.z < 0;})
        || std::all_of(v.begin(),v.end(),[](auto p){return p.z > p.w;});
}
inline std::vector<WorldChunk> ResidentTerrain::Visible(const SceneView &view) const
{
    const Vec2 forward = Forward(view.yaw), right { -forward.y, forward.x };
    std::vector<WorldChunk> visible;
    for (const auto &entry : chunks_) {
        const auto [x0, y0] = entry.first;
        std::array<WorldProbeVertex, 8> corners;
        size_t i = 0;
        for (double x : { double(x0), double(x0 + ChunkSize) })
            for (double y : { double(y0), double(y0 + ChunkSize) })
                for (double z : { 0.0, height_ })
                    corners[i++] = WorldProbeProject(view, { { x, y }, z, 0, 0 }, 1, forward, right);
        // Keep a small margin around the shader's float-precision clip planes.
        for (auto &corner : corners) {
            constexpr float Epsilon = .001f;
            corner.w += Epsilon;
            corner.z += Epsilon * .5f;
        }
        if (!WorldProbeOutside(corners)) visible.push_back(entry.second.draw);
    }
    return visible;
}

inline bool WorldProbeDegenerate(const std::array<MeshVertex,3> &v)
{
    const Vec2 a=v[1].position-v[0].position,b=v[2].position-v[0].position;
    const double az=v[1].height-v[0].height,bz=v[2].height-v[0].height;
    const double x=a.y*bz-az*b.y,y=az*b.x-a.x*bz,z=a.x*b.y-a.y*b.x;
    return x*x+y*y+z*z==0;
}
inline bool ResidentMeshes::WorldProbeDegenerateForMesh(const std::array<MeshVertex,3> &vertices)
{
    return WorldProbeDegenerate(vertices);
}

// Camera-facing world-space quads use the native image's top-down UVs.
inline void EmitWorldProbeBillboard(const SceneFrame &scene,const SceneBillboard &b,WorldProbeGeometry &result,bool textured, Vec2 forward, Vec2 right, PackedImageCache *images, bool modelSpaceRelief=false)
{
    const auto &view=scene.view;
    if(!std::isfinite(b.position.x)||!std::isfinite(b.position.y)||
        !std::isfinite(b.elevation)||!std::isfinite(b.basePadding)||
        !std::isfinite(b.worldWidth)||!std::isfinite(b.worldHeight)||
        b.worldWidth<=0||b.worldHeight<=0||b.basePadding<0||b.image==NoMaterial)
        throw std::runtime_error("Invalid scene billboard");
    const double depth=MeshDepth({b.position,b.elevation,0,0},view.camera,forward);
    if(!view.isometric&&!view.perspectivePitch&&(depth<.08||depth>view.farPlane)){++result.culled;if(b.actorRelief)++result.reliefEvidence.culled;return;}
    if (b.actorRelief && result.vertices.size() <= 999999 - ActorReliefGrid::Vertices) {
        const auto reliefStart=result.vertices.size();
        if(b.reliefMode==ActorReliefMode::Grid&&result.reliefDebugFlags==0) {
            const auto nearest=[&](int r,int g,int blue) {
                unsigned best=0;int error=std::numeric_limits<int>::max();
                for(unsigned i=0;i<scene.palette.size();++i) {
                    const auto &p=scene.palette[i];
                    const int dr=int(p[0])-r,dg=int(p[1])-g,db=int(p[2])-blue;
                    const int e=dr*dr+dg*dg+db*db;
                    if(e<error){best=i;error=e;}
                }
                return best;
            };
            result.reliefDebugFlags=ActorReliefGridDebug|(nearest(0,255,255)<<16)|(nearest(0,75,140)<<24);
        }
        MaterialId image=NoMaterial, translation=NoMaterial;
        if(textured) {
            image=result.material.Add(scene,b.image,images);
            if(b.translation!=NoMaterial) {
                const auto &trn=scene.materials.Get(b.translation);
                if(trn.width!=256||trn.height!=1)throw std::runtime_error("Invalid sprite translation");
                translation=result.material.Add(scene,b.translation,images);
                ++result.translatedSprites;
            }
        }
        EmitActorReliefTriangles(*b.actorRelief,b.position,b.elevation-b.basePadding,
            b.worldWidth,b.worldHeight,forward,right,[&](const std::array<MeshVertex,3> &triangle) {
            std::array<WorldProbeVertex,3> clip;
            for(size_t i=0;i<clip.size();++i) {
                const auto &v=triangle[i];
                auto &p=clip[i];
                p=WorldProbeProject(view,v,7,forward,right);
                if(textured) {
                    p.u=float(v.u);p.v=float(v.v);p.image=image;p.fallback=translation;
                    p.kind=7;p.flags=16|(b.reliefMode==ActorReliefMode::Grid?result.reliefDebugFlags:0U);p.light=b.light;
                }
            }
            if(WorldProbeOutside(clip))return;
            if(modelSpaceRelief&&textured) {
                for(size_t i=0;i<clip.size();++i) {
                    const auto &v=triangle[i];
                    auto &p=clip[i];
                    p.x=float(v.position.x);p.y=float(v.position.y);p.z=float(v.height);p.w=1;
                    p.flags|=ModelSpaceTerrain;
                }
            }
            result.vertices.insert(result.vertices.end(),clip.begin(),clip.end());
        },b.reliefMode,b.actorWarp?&*b.actorWarp:nullptr);
        const auto emitted=(result.vertices.size()-reliefStart)/3;
        if(emitted){++result.reliefEvidence.submitted;result.reliefEvidence.triangles+=emitted;
            if(b.actorWarp)++result.reliefEvidence.warpSubmitted;}
        else ++result.reliefEvidence.culled;
        ++result.sprites;
        return;
    }
    if(b.actorRelief)++result.reliefEvidence.gpuBudget;
    const Vec2 half=right*(b.worldWidth*.5);
    const double bottom=b.elevation-b.basePadding,top=bottom+b.worldHeight;
    const Vec2 leftEdge=b.position-half,rightEdge=b.position+half;
    const std::array<MeshVertex,4> quad{{{leftEdge,top,0,0},{rightEdge,top,1,0},
        {rightEdge,bottom,1,1},{leftEdge,bottom,0,1}}};
    std::array<WorldProbeVertex,4> clip;
    for(size_t i=0;i<quad.size();++i) {
        clip[i]=WorldProbeProject(view,quad[i],7,forward,right);
        const auto &p=clip[i];
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(p.w))
            throw std::runtime_error("Invalid billboard vertex");
    }
    if(WorldProbeOutside(clip)){++result.culled;return;}
    if(result.vertices.size()>999999-6)throw std::runtime_error("World vertex budget");
    if(textured) {
        const auto image = result.material.Add(scene,b.image,images);
        MaterialId translation = NoMaterial;
        if(b.translation!=NoMaterial) {
            const auto &trn=scene.materials.Get(b.translation);
            if(trn.width!=256||trn.height!=1)
                throw std::runtime_error("Invalid sprite translation");
            translation = result.material.Add(scene,b.translation,images);
            ++result.translatedSprites;
        }
        for(size_t i=0;i<clip.size();++i) {
            auto &p=clip[i];p.u=float(quad[i].u);p.v=float(quad[i].v);
            // Sprite flag: fallback slot instead contains an optional native TRN.
            p.image=image;p.fallback=translation;p.kind=7;p.flags=16|(b.energyField?1024U:0U);p.light=b.light;
        }
    }
    for(unsigned i:{0U,1U,2U,0U,2U,3U})result.vertices.push_back(clip[i]);
    ++result.sprites;
}

inline WorldProbeGeometry BuildWorldProbeGeometry(const SceneFrame &scene,bool textured=false,bool live=false,
    WorldTerrainCache *terrain=nullptr, PackedImageCache *images=nullptr, bool gpuTerrain=false,
    ResidentWorldMaterials *atlas=nullptr, ResidentTerrain *chunks=nullptr, ResidentBillboards *entities=nullptr, ResidentMeshes *meshes=nullptr, GpuBillboardSlots *billboardSlots=nullptr, const VisualReplacementLayer *replacements=nullptr)
{
    const auto &view=scene.view;
    if(!scene.Complete() || view.width<=0 || view.height<=0 || view.farPlane<=.04 ||
        !std::isfinite(view.farPlane)||!std::isfinite(view.focal)||view.focal<=0||
        !std::isfinite(view.horizon)||!std::isfinite(view.roomHeight)||view.roomHeight<=0||
        !std::isfinite(view.yaw)||!std::isfinite(view.pitch)||!std::isfinite(view.eyeHeight)||
        !std::isfinite(view.camera.x)||!std::isfinite(view.camera.y)||
        scene.x1<scene.x0||scene.y1<scene.y0||
        uint64_t(int64_t(scene.x1)-scene.x0)*uint64_t(int64_t(scene.y1)-scene.y0)!=scene.cells.size())
        throw std::runtime_error("Incomplete or invalid world snapshot");
    WorldProbeGeometry result;
    result.reliefEvidence=scene.reliefEvidence;
    const Vec2 forward = Forward(view.yaw), right { -forward.y, forward.x };
    const double scale=live?std::min({1.0,1280.0/view.width,720.0/view.height}):std::min(384.0/view.width,256.0/view.height);
    result.width=unsigned(std::max(1.0,std::round(view.width*scale)));
    result.height=unsigned(std::max(1.0,std::round(view.height*scale)));
    if(textured)result.material.Init(scene, atlas);
    // Town sky uses the actual palette, only above the captured horizon.
    if(textured&&scene.skyImage!=NoMaterial&&!view.isometric) {
        const auto image=result.material.Add(scene,scene.skyImage,images);
        constexpr int cols=32,rows=24;
        const auto vertex=[&](int x,int y) {
            const auto uv=KayoPanoramaUv(view,view.width*double(x)/cols,view.height*double(y)/rows);
            WorldProbeVertex v{float(2.*x/cols-1),float(2.*y/rows-1),1,1,0,0,0};
            v.u=float(uv.x);v.v=float(uv.y);v.flags=4;v.image=image;v.light=0;return v;
        };
        for(int y=0;y<rows;++y)for(int x=0;x<cols;++x) {
            auto a=vertex(x,y),b=vertex(x+1,y),c=vertex(x+1,y+1),d=vertex(x,y+1);
            // Keep the azimuth continuous across the panorama seam.
            for(auto* v:{&b,&c,&d})v->u=a.u+float(std::remainder(v->u-a.u,1.));
            result.vertices.insert(result.vertices.end(),{a,b,c,a,c,d});
        }
    } else if(textured&&scene.town&&!view.isometric) {
        const float h=float(std::clamp(2*view.horizon/view.height-1,-1.0,1.0));
        if(h>-1)for(const auto &xy:std::array<Vec2,6>{{{-1,-1},{1,-1},{1,h},{-1,-1},{1,h},{-1,h}}}) {
            WorldProbeVertex v{float(xy.x),float(xy.y),1,1,0,0,0};
            v.flags=8;v.image=scene.skyColor;result.vertices.push_back(v);
        }
    }
    result.skyVertices = result.vertices.size();
    if (chunks) {
        const auto revision = chunks->Revision();
        chunks->Refresh(scene, result.material);
        result.terrainReused = revision == chunks->Revision();
        result.residentTerrain = chunks;
        result.terrainDraws = chunks->Visible(view);
        for (const auto chunk : result.terrainDraws) result.terrain += chunk.count / 3;
    }
    if (meshes) {
        const auto start = result.vertices.size();
        meshes->Emit(scene, result.material, result.vertices, replacements);
        result.meshes = (result.vertices.size() - start) / 3;
    }
    EmitSceneWorld(scene,[&](const WorldSurfaceTriangle &tri) {
        const bool modelSpace = gpuTerrain && textured && tri.kind != WorldSurfaceKind::Mesh
            && tri.kind != WorldSurfaceKind::Panel;
        unsigned kind=tri.kind==WorldSurfaceKind::Floor?1+unsigned((tri.lightX+tri.lightY)&1):
            tri.kind==WorldSurfaceKind::Ceiling?3:tri.kind==WorldSurfaceKind::Wall?4:
            tri.kind==WorldSurfaceKind::Mesh?5:6;
        std::array<WorldProbeVertex,3> clip;
        for(size_t i=0;i<clip.size();++i) {
            const auto &v = tri.vertices[i];
            const auto p = modelSpace
                ? WorldProbeVertex { float(v.position.x), float(v.position.y), float(v.height), 1, 0, 0, 0 }
                : WorldProbeProject(view, v, kind, forward, right);
            if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||!std::isfinite(p.w))
                throw std::runtime_error("Invalid world vertex");
            clip[i]=p;
        }
        if(WorldProbeDegenerate(tri.vertices)){++result.degenerate;return;}
        if (!modelSpace && WorldProbeOutside(clip)) { ++result.culled; return; }
        if(result.vertices.size()>999999-3)throw std::runtime_error("World vertex budget");
        if(textured) {
            const auto image = result.material.Add(scene,tri.image,images);
            const auto fallback = tri.sourceRowSet==NoMaterial?result.material.Add(scene,tri.fallback,images):result.material.AddSourceRows(scene,tri.sourceRowSet);
            for(size_t i=0;i<clip.size();++i) {
                auto &p=clip[i];const auto &v=tri.vertices[i];
                double u=v.u, vv=v.v;
                if(!std::isfinite(u)||!std::isfinite(vv))throw std::runtime_error("Invalid material UV");
                if(tri.kind==WorldSurfaceKind::Panel) {
                    const auto &b=tri.sampleBounds;
                    // Inset a quarter texel, preventing side/top edge sampling
                    // from accidentally falling into the next transparent run.
                    u=std::clamp(u,b[0]+.25/64,b[1]-.25/64);
                    vv=std::clamp(vv,b[2]+.25/128,b[3]-.25/128);
                }
                p.u=float(u);p.v=float(vv);p.image=image;p.fallback=fallback;
                p.kind=kind;p.light=tri.light;
                if(tri.sourceLit){p.r=float(v.position.x);p.g=float(v.position.y);p.b=float(v.height);}
                p.flags=(tri.side?1U:0U)|(tri.kind==WorldSurfaceKind::Ceiling?2U:0U)|
                    (tri.kind==WorldSurfaceKind::Mesh?4U:0U) | (modelSpace ? ModelSpaceTerrain : 0U)
                    | ((tri.kayoFiltered || (tri.kind!=WorldSurfaceKind::Mesh&&scene.IsKayoFiltered(tri.image))) ? KayoFilteredFlag : 0U)
                    | (tri.sourceLit?SourceLightFlag:0U)|(tri.sourceLiquid?SourceLiquidFlag:0U)|(tri.sourceShore?SourceShoreFlag:0U)
                    | (tri.sourceRowSet!=NoMaterial?SourceRowsFlag:0U);
            }
        }
        result.vertices.insert(result.vertices.end(),clip.begin(),clip.end());
        if(kind==5)++result.meshes;
        else if(kind==6)++result.panels;
        else ++result.terrain;
    },[&](const ScenePanel &p) {
        // Conservative full tile bound before expanding the panel mask.
        std::array<WorldProbeVertex,8> corners;
        size_t i=0;
        for(double x:{double(p.x),double(p.x)+1})
            for(double y:{double(p.y),double(p.y)+1})
                for(double z:{0.0,view.roomHeight})
                    corners[i++]=WorldProbeProject(view,{{x,y},z,0,0},6,forward,right);
        return !WorldProbeOutside(corners);
    }, terrain, chunks == nullptr, meshes == nullptr);
    // The collector already selects native animation frames and emits billboards
    // in CPU draw order. GPU depth, not CPU pixel visibility, resolves occlusion.
    if (entities) {
        entities->Begin();
        result.billboardFirstVertex = result.vertices.size();
        const bool useSlots = billboardSlots != nullptr && scene.billboards.size() <= GpuBillboardSlots::Capacity;
        bool compact = useSlots;
        if (compact) {
            billboardSlots->Begin();
            result.billboardOrder.reserve(scene.billboards.size());
        }
        for (const auto &billboard : scene.billboards) {
            if (billboard.entity.kind == SceneEntityKind::Scenery && replacements && replacements->Contains(billboard.visualKey))
                continue;
            if (!std::isfinite(billboard.position.x) || !std::isfinite(billboard.position.y)
                    || !std::isfinite(billboard.elevation) || !std::isfinite(billboard.basePadding)
                    || !std::isfinite(billboard.worldWidth) || !std::isfinite(billboard.worldHeight)
                    || billboard.worldWidth <= 0 || billboard.worldHeight <= 0 || billboard.basePadding < 0
                    || billboard.image == NoMaterial || result.vertices.size() > 999999 - 6)
                throw std::runtime_error("Invalid resident billboard");
            if (billboard.actorRelief || billboard.energyField) {
                // Special vertices coexist with regular persistent GPU slots.
                EmitWorldProbeBillboard(scene,billboard,result,textured,forward,right,images,true);
                continue;
            }
            if (billboard.translation != NoMaterial) {
                const auto &trn = scene.materials.Get(billboard.translation);
                if (trn.width != 256 || trn.height != 1)
                    throw std::runtime_error("Invalid sprite translation");
                ++result.translatedSprites;
            }
            const auto image = result.material.Add(scene, billboard.image, images);
            const auto translation = result.material.Add(scene, billboard.translation, images);
            if (compact) {
                const auto slot = billboardSlots->Add(billboard, image, translation, unsigned(result.sprites));
                if (slot != UINT32_MAX) result.billboardOrder.push_back(uint32_t(ResidentWorldMaterials::BillboardBase + slot * ResidentWorldMaterials::BillboardStride));
                else compact = false;
            } else if (!useSlots) {
                entities->Emit(billboard, image, translation, result.vertices);
            }
            ++result.sprites;
        }
        if (billboardSlots != nullptr) {
            billboardSlots->End();
            if (compact) {
                result.billboards = billboardSlots;
            } else if (useSlots) {
                result.billboardOrder.clear();
                for (const auto &billboard : scene.billboards) {
                    if (billboard.entity.kind == SceneEntityKind::Scenery && replacements && replacements->Contains(billboard.visualKey))
                continue;
                    if (billboard.actorRelief || billboard.energyField) continue; // already emitted above
                    entities->Emit(billboard, result.material.Add(scene, billboard.image, images),
                        result.material.Add(scene, billboard.translation, images), result.vertices);
                }
            }
        }
        entities->End();
    } else {
        for (const auto &billboard : scene.billboards)
            EmitWorldProbeBillboard(scene,billboard,result,textured,forward,right,images);
    }
    result.material.FinishResident();
    if (atlas) result.atlasBytes = atlas->texels.size() * sizeof(uint32_t);
    return result;
}

// Known overlapping triangles. Draw the near green triangle FIRST and the
// identical far wall-colored triangle SECOND. Correct depth must keep green.
inline WorldProbeGeometry BuildWorldDepthWitness()
{
    WorldProbeGeometry result;
    for(const auto &pair:{std::pair<float,unsigned>{.2f,5},std::pair<float,unsigned>{.8f,4}}) {
        const auto &color=WorldColors[pair.second];
        for(const Vec2 xy:{Vec2{-.75,-.75},Vec2{.75,-.75},Vec2{0,.75}})
            result.vertices.push_back({float(xy.x),float(xy.y),pair.first,1,
                color[0]/255.0f,color[1]/255.0f,color[2]/255.0f});
    }
    return result;
}
// Known material/lighting/alpha/depth witness, independent of game art.
inline WorldProbeGeometry BuildIndexedMaterialWitness()
{
    SceneFrame scene;
    scene.lighting.resize(2);
    for(unsigned i=0;i<256;++i) {
        scene.palette[i]={uint8_t(i),uint8_t(255-i),uint8_t(i*17)};
        scene.lighting[0][i]=uint8_t(i);scene.lighting[1][i]=uint8_t(i+17);
    }
    const uint8_t nearPixels[]{0,5},fallbackPixels[]{9,9},farPixel=7;
    const auto nearMaterial=scene.materials.Intern(nearPixels,2,1);
    const auto fallback=scene.materials.Intern(fallbackPixels,2,1);
    const auto farMaterial=scene.materials.Intern(&farPixel,1,1);
    WorldProbeGeometry result;
    result.material.Init(scene);
    for(auto id:{nearMaterial,fallback,farMaterial})result.material.Add(scene,id);
    const auto quad=[&](float x0,float x1,float depth,MaterialId image,MaterialId back,uint32_t kind,int light,uint32_t flags) {
        for(const auto &uv:std::array<Vec2,6>{{{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}}}) {
            WorldProbeVertex v{float(x0+(x1-x0)*uv.x),float(uv.y*2-1),depth,1,0,0,0};
            v.u=float(uv.x);v.v=float(uv.y);v.image=image;v.fallback=back;
            v.kind=kind;v.light=light;v.flags=flags;
            result.vertices.push_back(v);
        }
    };
    quad(-1,0,.2f,nearMaterial,NoMaterial,5,1,4);
    quad(0,1,.2f,nearMaterial,fallback,1,0,0);
    quad(-1,1,.8f,farMaterial,NoMaterial,5,0,4); // far drawn last
    return result;
}
// Hardware witness: transparent source texel, translated nonzero, translated
// zero (still opaque), and nearer world geometry over a sprite.
inline WorldProbeGeometry BuildSpriteMaterialWitness()
{
    SceneFrame scene;
    scene.lighting.resize(2);
    std::array<uint8_t,256> trn{};
    for(unsigned i=0;i<256;++i) {
        scene.palette[i]={uint8_t(i),uint8_t(255-i),uint8_t(i*17)};
        scene.lighting[0][i]=uint8_t(i);scene.lighting[1][i]=uint8_t(i+17);
        trn[i]=uint8_t(i);
    }
    trn[5]=33;trn[6]=0;
    const uint8_t spritePixels[]{0,5,6,7},farPixel=7,wallPixel=9;
    const auto sprite=scene.materials.Intern(spritePixels,4,1);
    const auto translation=scene.materials.Intern(trn.data(),256,1);
    const auto farMaterial=scene.materials.Intern(&farPixel,1,1);
    const auto wall=scene.materials.Intern(&wallPixel,1,1);
    WorldProbeGeometry result;
    result.material.Init(scene);
    for(auto id:{sprite,translation,farMaterial,wall})result.material.Add(scene,id);
    const auto quad=[&](float x0,float x1,float depth,MaterialId image,MaterialId aux,uint32_t kind,int light,uint32_t flags) {
        for(const auto &uv:std::array<Vec2,6>{{{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}}}) {
            WorldProbeVertex v{float(x0+(x1-x0)*uv.x),float(uv.y*2-1),depth,1,0,0,0};
            v.u=float(uv.x);v.v=float(uv.y);v.image=image;v.fallback=aux;
            v.kind=kind;v.light=light;v.flags=flags;result.vertices.push_back(v);
        }
    };
    quad(-1,1,.4f,sprite,translation,7,1,16);
    quad(-1,1,.8f,farMaterial,NoMaterial,7,0,16); // farther sprite fills only transparent pixels
    quad(.5f,1,.2f,wall,NoMaterial,4,0,4); // closer world geometry wins
    return result;
}
} // namespace devilution::first_person
