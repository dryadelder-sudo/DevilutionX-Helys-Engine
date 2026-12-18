#pragma once

#include <cstddef>
#include <cstdint>

namespace devilution::first_person {

// Bounds-check the exact rows the legacy CEL texture decoder will consume.
// A trusted native re-encoded frame may contain additional bytes, but a
// truncated row, zero-length run or run crossing a row is never safe.
inline bool CaptureFrameReadable(const uint8_t *data, std::size_t size,
    std::size_t rawPrefix, int rleRows)
{
    if (data == nullptr || rawPrefix > size || rleRows < 0 || rleRows > 32)
        return false;
    std::size_t offset = rawPrefix;
    for (int row = 0; row < rleRows; ++row) {
        int x = 0;
        while (x < 32) {
            if (offset >= size) return false;
            const int run = data[offset] < 128 ? data[offset] : int(data[offset]) - 256;
            ++offset;
            if (run == 0) return false;
            const int width = run < 0 ? -run : run;
            if (width > 32 - x) return false;
            if (run > 0) {
                if (std::size_t(width) > size - offset) return false;
                offset += std::size_t(width);
            }
            x += width;
        }
    }
    return true;
}

} // namespace devilution::first_person
