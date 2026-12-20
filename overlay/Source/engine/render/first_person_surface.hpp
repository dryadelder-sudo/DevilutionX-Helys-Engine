#pragma once
#include <cstdint>
#include <cstddef>
#include <utility>
#include <istream>
#include <ostream>
#include <vector>
#include <algorithm>
#include <string>

namespace devilution::first_person {

// Explicit authoring metadata, deliberately independent of art IDs and pixels.
// A bridge deck is at ground elevation over recessed, non-walkable water.
// This first surface contract is tile-aligned and has no stacked navigation.
enum class SurfaceType : uint8_t { Native, Ground, Water, Bridge };
constexpr double WaterSurfaceHeight = -.30;
constexpr double SurfaceHeight(SurfaceType kind)
{
    return kind == SurfaceType::Water ? WaterSurfaceHeight : 0.;
}
constexpr const char *SurfaceName(SurfaceType kind)
{
    switch (kind) {
    case SurfaceType::Ground: return "GROUND";
    case SurfaceType::Water: return "WATER";
    case SurfaceType::Bridge: return "BRIDGE";
    default: return "NATIVE";
    }
}
enum class SurfaceBlockReason { Clear, NativeFallback, Protected, Mesh, Water, Invalid };
struct SurfaceDecision {
    int collision; // -1: native fallback, 0: open, 1: blocked
    SurfaceBlockReason reason;
};
inline SurfaceDecision ResolveSurfaceCollision(SurfaceType type, bool valid,
    bool protectedCell, int geometry, bool nativeSolid)
{
    if (!valid) return {1, SurfaceBlockReason::Invalid};
    if (protectedCell) return {-1, SurfaceBlockReason::Protected};
    if (geometry > 0) return {1, SurfaceBlockReason::Mesh};
    if (type == SurfaceType::Water) return {1, SurfaceBlockReason::Water};
    if (type == SurfaceType::Ground || type == SurfaceType::Bridge || geometry == 0)
        return {0, SurfaceBlockReason::Clear};
    return {-1, nativeSolid ? SurfaceBlockReason::NativeFallback : SurfaceBlockReason::Clear};
}
inline const char *SurfaceBlockName(SurfaceBlockReason reason)
{
    switch (reason) {
    case SurfaceBlockReason::NativeFallback: return "native-static-fallback";
    case SurfaceBlockReason::Protected: return "protected-native";
    case SurfaceBlockReason::Mesh: return "mesh";
    case SurfaceBlockReason::Water: return "water";
    case SurfaceBlockReason::Invalid: return "void-or-bounds";
    default: return "clear";
    }
}
class SurfaceGrid {
public:
    void Reset(int width, int height)
    {
        width_ = width; height_ = height;
        data_.assign(size_t(width) * height, SurfaceType::Native);
    }
    bool Valid(int x, int y) const { return x >= 0 && y >= 0 && x < width_ && y < height_; }
    SurfaceType At(int x, int y) const
    {
        return Valid(x,y) ? data_[size_t(x)*height_+y] : SurfaceType::Native;
    }
    bool Set(int x, int y, SurfaceType type)
    {
        if (!Valid(x,y) || unsigned(type) > unsigned(SurfaceType::Bridge)) return false;
        data_[size_t(x)*height_+y] = type; return true;
    }
    // Parse atomically, reject duplicate, extra, malformed or out-of-range data.
    bool Read(std::istream &in)
    {
        std::string magic; int w,h,n;
        if (!(in >> magic >> w >> h >> n) || magic != "SURFACES1" || w != width_ || h != height_
            || n < 0 || size_t(n) > data_.size()) return false;
        SurfaceGrid next; next.Reset(width_,height_);
        for (int i=0;i<n;++i) {
            int x,y,k;
            if (!(in >> x >> y >> k) || k < 1 || k > 3 || !next.Valid(x,y)
                || next.At(x,y) != SurfaceType::Native || !next.Set(x,y,SurfaceType(k))) return false;
        }
        in >> std::ws;
        if (!in.eof()) return false;
        data_ = std::move(next.data_); return true;
    }
    void Write(std::ostream &out) const
    {
        const auto count=std::count_if(data_.begin(),data_.end(),[](auto t){return t!=SurfaceType::Native;});
        out << "SURFACES1 " << width_ << ' ' << height_ << ' ' << count << '\n';
        for (int x=0;x<width_;++x) for(int y=0;y<height_;++y) {
            const auto t=At(x,y);
            if(t!=SurfaceType::Native) out << x << ' ' << y << ' ' << unsigned(t) << '\n';
        }
    }
private:
    int width_=0,height_=0;
    std::vector<SurfaceType> data_;
};
} // namespace devilution::first_person
