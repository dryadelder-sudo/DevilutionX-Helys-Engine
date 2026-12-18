#pragma once
#include <array>
#include <cstdint>
namespace devilution::first_person {
using WallFacePixels = std::array<uint8_t, 64 * 128>;
// Reject fragments and mostly empty padding, not the native decorative detail.
inline bool IsCompleteWallFace(const WallFacePixels &pixels)
{
    int total = 0, supportedRows = 0, supportedColumns = 0;
    std::array<int, 64> columns {};
    for (int y = 12; y < 128; ++y) {
        int row = 0;
        for (int x = 0; x < 64; ++x) {
            if (pixels[y * 64 + x] == 0) continue;
            ++row;
            ++columns[x];
        }
        total += row;
        supportedRows += row >= 32;
    }
    for (int count : columns) supportedColumns += count >= 58;
    return total >= (116 * 64 * 60) / 100 && supportedRows >= 87 && supportedColumns >= 48;
}
inline uint8_t SampleSolidWall(const WallFacePixels &native, const WallFacePixels &fallback, bool useNative, int u, int v)
{
    const int index = v * 64 + u;
    const uint8_t color = useNative ? native[index] : 0;
    return color != 0 ? color : fallback[index];
}
} // namespace devilution::first_person
