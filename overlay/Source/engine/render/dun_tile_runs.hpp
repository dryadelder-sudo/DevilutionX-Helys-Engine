#pragma once

#include <algorithm>
#include <cstdint>

#include "levels/dun_tile.hpp"

namespace devilution {

// Emit the packed pixels of a re-encoded microtile, preserving the original
// bottom-origin row and horizontal offset. Transparent gaps have no run.
template <class Emit>
bool VisitDunTileRuns(TileType tile, const uint8_t *source, int height, Emit emit)
{
    const bool left = tile == TileType::LeftTriangle || tile == TileType::LeftTrapezoid;
    const bool triangle = tile == TileType::LeftTriangle || tile == TileType::RightTriangle;
    const bool trapezoid = tile == TileType::LeftTrapezoid || tile == TileType::RightTrapezoid;
    const bool rle = tile == TileType::TransparentSquare;
    if (source == nullptr || height <= 0 || height > DunFrameHeight
        || (triangle && height != DunFrameTriangleHeight)
        || (trapezoid && height != DunFrameHeight)
        || (!triangle && !trapezoid && !rle && tile != TileType::Square))
        return false;

    for (int row = 0; row < height; ++row) {
        if (rle) {
            for (int x = 0; x < DunFrameWidth;) {
                const int code = static_cast<int8_t>(*source++);
                const int length = code < 0 ? -code : code;
                if (length == 0 || length > DunFrameWidth - x)
                    return false;
                if (code > 0) {
                    emit(row, x, source, length);
                    source += length;
                }
                x += length;
            }
            continue;
        }

        int width = DunFrameWidth;
        if (triangle)
            width = 2 * std::min(row + 1, height - row);
        else if (trapezoid && row < DunFrameHeight / 2)
            width = 2 * (row + 1);
        emit(row, left ? DunFrameWidth - width : 0, source, width);
        source += width;
    }
    return true;
}

} // namespace devilution
