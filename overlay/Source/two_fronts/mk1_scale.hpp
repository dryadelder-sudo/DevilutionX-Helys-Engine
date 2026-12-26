#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace devilution::two_fronts {
// Decode CLX's bottom-up pixel stream, keeping transparency separate from
// all 256 palette indices. Re-encode nearest-neighbor pixels losslessly.
inline bool ScaleClxPixels(const uint8_t *data, size_t size, unsigned w, unsigned h,
    unsigned scale, std::vector<uint8_t> &out)
{
    if (!w || !h || !scale || w > 256 || h > 256 || scale > 4)
        return false;
    std::vector<int> pixels;
    pixels.reserve(w * h);
    for (size_t i = 0; i < size;) {
        const unsigned c = data[i++];
        const unsigned n = c < 128 ? c : c < 191 ? 191 - c : 256 - c;
        if (n == 0 || pixels.size() + n > w * h)
            return false;
        if (c < 128) {
            pixels.insert(pixels.end(), n, -1);
        } else if (c < 191) {
            if (i == size) return false;
            pixels.insert(pixels.end(), n, data[i++]);
        } else {
            if (n > size - i) return false;
            for (unsigned j = 0; j < n; ++j) pixels.push_back(data[i++]);
        }
    }
    if (pixels.size() != w * h) return false;
    const unsigned sw = w * scale, sh = h * scale;
    for (unsigned y = 0; y < sh; ++y) {
        for (unsigned x = 0; x < sw;) {
            const int color = pixels[(y / scale) * w + x / scale];
            unsigned count = 1;
            const unsigned cap = color < 0 ? 127 : 63;
            while (count < cap && x + count < sw &&
                pixels[(y / scale) * w + (x + count) / scale] == color)
                ++count;
            if (color < 0) out.push_back(static_cast<uint8_t>(count));
            else {
                out.push_back(static_cast<uint8_t>(191 - count));
                out.push_back(static_cast<uint8_t>(color));
            }
            x += count;
        }
    }
    return true;
}
} // namespace devilution::two_fronts
