#pragma once

#include <cstddef>
#include <cstdint>

#include "engine/render/first_person_native_ui.hpp"
#include "engine/render/first_person_scene.hpp"

namespace devilution::first_person {

inline void PrepareIndexedDisplayScene(SceneFrame &scene, unsigned width, unsigned height)
{
    scene.view.width = static_cast<int>(width);
    scene.view.height = static_cast<int>(height);
    scene.view.horizon = height;
    scene.view.farPlane = 1;
    scene.view.focal = 1;
    scene.view.roomHeight = 1;
    scene.town = true;
    scene.lighting.resize(1);
    for (unsigned index = 0; index < 256; ++index)
        scene.lighting.front()[index] = static_cast<uint8_t>(index);

}

// Smacker supplies contiguous palette indices. Preserve the source size and
// make every texel opaque, including palette index zero.
inline bool PrepareIndexedVideoFrame(SceneFrame &scene, NativeUiFrame &commands,
    const uint8_t *indices, unsigned width, unsigned height)
{
    if (indices == nullptr || width == 0 || height == 0 || width > 1280 || height > 720)
        return false;

    PrepareIndexedDisplayScene(scene, width, height);
    commands.Reset(width, height);
    commands.Pixels({ 0, 0, static_cast<int>(width), static_cast<int>(height) },
        NativeUiOp::Pixels, -1, [&](int x, int y) {
            return uint16_t(0x100 | indices[static_cast<size_t>(y) * width + x]);
        });
    return !commands.failed;
}

} // namespace devilution::first_person
