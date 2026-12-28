#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "engine/render/first_person_geometry.hpp"

namespace devilution::first_person {

// All coordinates are world-space: position.x/y in native Diablo tile
// units, height above floor, texture coordinates repeat in unit space.
// Color zero is transparent; the palette and light tables are separate.
// Material views borrow immutable pixels for the duration of a submission.
// The cached town groups refer to level-lifetime material arrays. A future
// deferred/GPU backend must upload or own pixels before that lifetime ends.
struct IndexedMaterialView {
    const uint8_t *pixels;
    int width;
    int height;
    int light;
    bool kayoFiltered=false;
};
struct WorldTriangle {
    std::array<MeshVertex, 3> vertices;
    IndexedMaterialView material;
};
struct WorldQuad {
    std::array<MeshVertex, 4> vertices;
    IndexedMaterialView material;
};
struct WorldMeshGroup {
    Vec2 center;
    double radius;
    std::vector<WorldQuad> faces;
};

// Preserve the original winding and quad split for software parity.
// A degenerate second triangle is intentional for the legacy town
// triangular faces; the CPU backend already rejects zero-area triangles.
template<class Submit>
inline void EmitWorldQuad(const WorldQuad &q, Submit &&submit)
{
    submit(WorldTriangle{{q.vertices[0], q.vertices[1], q.vertices[2]}, q.material});
    submit(WorldTriangle{{q.vertices[0], q.vertices[2], q.vertices[3]}, q.material});
}
} // namespace devilution::first_person
