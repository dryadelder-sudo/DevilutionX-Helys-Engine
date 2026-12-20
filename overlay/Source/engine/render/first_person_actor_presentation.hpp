#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <memory>

#include "engine/render/first_person_world.hpp"

namespace devilution::first_person {

// Visual selection only: never changes actor identity, simulation or occupancy.
// Callers must only mark a replacement available after validating the asset AND
// its renderer. The current runtime provides relief and billboard paths.
enum class ActorPresentation : uint8_t { Billboard, Relief, ReplacementMesh };
inline ActorPresentation ChooseActorPresentation(bool replacementRenderable, bool reliefEnabled, bool reliefAvailable)
{
    if (replacementRenderable) return ActorPresentation::ReplacementMesh;
    return reliefEnabled && reliefAvailable ? ActorPresentation::Relief : ActorPresentation::Billboard;
}

struct ActorDirectionBlend {
    unsigned first = 0, second = 1;
    double weight = 0;
};
inline ActorDirectionBlend ActorDirectionalNeighbors(double radians)
{
    if (!std::isfinite(radians)) return {};
    constexpr double turn = 6.2831853071795864769;
    double normalized = std::fmod(radians, turn);
    if (normalized < 0) normalized += turn;
    const double sector = normalized * 8 / turn;
    const auto base = unsigned(std::floor(sector));
    return { base % 8, (base + 1) % 8, sector - base };
}

// Bounded, camera-facing relief, not a reconstruction of a full 3D model.
// Palette index zero is transparent. Depth is estimated from the silhouette;
// UVs are untouched. No texture is duplicated or written to disk.
enum class ActorReliefMode : uint8_t { Off, Normal, Deep, Grid };
inline constexpr double ActorReliefStrength(ActorReliefMode mode)
{
    return mode == ActorReliefMode::Deep || mode == ActorReliefMode::Grid ? 3.0 : 1.0;
}
struct ActorReliefEvidence {
    bool captured = false, iso = false;
    ActorReliefMode mode = ActorReliefMode::Off;
    uint64_t eligible=0, accepted=0, invalid=0, budget=0, submitted=0, triangles=0, gpuBudget=0, culled=0;
};
struct ActorReliefGrid {
    static constexpr int Cells = 8;
    static constexpr int Side = Cells + 1;
    static constexpr size_t Vertices = Cells * Cells * 6;
    std::array<float, Side * Side> depth {};
};

inline std::shared_ptr<const ActorReliefGrid> BuildActorRelief(const uint8_t *pixels, int width, int height, size_t count)
{
    if (!pixels || width < 2 || height < 2 || width > 512 || height > 512
        || count != size_t(width) * size_t(height))
        return {};
    if (std::none_of(pixels, pixels + count, [](uint8_t value) { return value != 0; }))
        return {};
    auto grid = std::make_shared<ActorReliefGrid>();
    for (int gy = 1; gy < ActorReliefGrid::Cells; ++gy) {
        const int row = std::clamp(int(std::lround(double(gy) * (height - 1) / ActorReliefGrid::Cells)), 0, height - 1);
        int left = width, right = -1;
        for (int x = 0; x < width; ++x)
            if (pixels[size_t(row) * width + x]) { left = std::min(left, x); right = x; }
        if (right <= left) continue;
        const double center = (left + right) * .5;
        const double radius = (right - left) * .5;
        // Taper at the top and feet; preserve the native ground anchor.
        const double taper = std::sin(3.14159265358979323846 * gy / ActorReliefGrid::Cells);
        for (int gx = 1; gx < ActorReliefGrid::Cells; ++gx) {
            const double x = double(gx) * (width - 1) / ActorReliefGrid::Cells;
            const int sample = std::clamp(int(std::lround(x)), 0, width - 1);
            if (!pixels[size_t(row) * width + sample]) continue;
            const double q = (x - center) / radius;
            if (std::abs(q) < 1)
                grid->depth[size_t(gy) * ActorReliefGrid::Side + gx] =
                    float(std::sqrt(std::max(0., 1 - q * q)) * taper * std::min(1., (right - left + 1.) / width));
        }
    }
    // A very thin or sparse frame may not admit a useful coarse relief.
    if (std::none_of(grid->depth.begin(), grid->depth.end(), [](float v) { return v > 0; })) return {};
    return grid;
}

template <class Emit>
inline void EmitActorReliefTriangles(const ActorReliefGrid &grid, Vec2 position,
    double bottom, double width, double height, Vec2 forward, Vec2 right, Emit emit, ActorReliefMode mode=ActorReliefMode::Normal)
{
    const double thickness = std::min(.15, width * .16) * ActorReliefStrength(mode);
    const auto vertex = [&](int x, int y) {
        const double u = double(x) / ActorReliefGrid::Cells;
        const double v = double(y) / ActorReliefGrid::Cells;
        return MeshVertex { position + right * ((u - .5) * width)
            - forward * (thickness * grid.depth[size_t(y) * ActorReliefGrid::Side + x]),
            bottom + (1 - v) * height, u, v };
    };
    for (int y = 0; y < ActorReliefGrid::Cells; ++y)
        for (int x = 0; x < ActorReliefGrid::Cells; ++x) {
            const auto a = vertex(x, y), b = vertex(x + 1, y);
            const auto c = vertex(x + 1, y + 1), d = vertex(x, y + 1);
            emit(std::array<MeshVertex, 3> { a, b, c });
            emit(std::array<MeshVertex, 3> { a, c, d });
        }
}
} // namespace devilution::first_person
