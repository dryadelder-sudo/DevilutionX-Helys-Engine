#pragma once

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "first_person_visual_hull.hpp"
#include "../../../3rdParty/PicoSHA2/picosha2.h"

namespace devilution::first_person {

// Recipe v1 uses a fixed-point unit cube, independent of the output profile.
// AW1 remains the original calibration seed; AW2 binds to a validated input hash.
inline constexpr int WorkshopUnit = 65536;
inline constexpr size_t WorkshopMaxStrokes = 512;
inline constexpr size_t WorkshopMaxRecipeBytes = 65536;
inline constexpr size_t WorkshopMaxFaces = 65536;
inline constexpr std::array<int, 3> WorkshopRadius { WorkshopUnit / 64, 3 * WorkshopUnit / 64, 6 * WorkshopUnit / 64 };
inline constexpr std::array<int, 3> WorkshopStrength { 25, 50, 100 };
enum class WorkshopOp : uint8_t { Carve, Add, Smooth };
struct WorkshopStroke {
    WorkshopOp op = WorkshopOp::Carve;
    std::array<int, 3> center {};
    int radius = WorkshopRadius[1];
    int strength = 100;
    bool Valid() const
    {
        return unsigned(op) <= unsigned(WorkshopOp::Smooth)
            && std::all_of(center.begin(), center.end(), [](int p) { return p >= 0 && p <= WorkshopUnit; })
            && std::find(WorkshopRadius.begin(), WorkshopRadius.end(), radius) != WorkshopRadius.end()
            && std::find(WorkshopStrength.begin(), WorkshopStrength.end(), strength) != WorkshopStrength.end();
    }
};
using WorkshopRecipe = std::vector<WorkshopStroke>;

inline bool WorkshopResolutionValid(int n) { return n == 32 || n == 64 || n == 128; }

inline constexpr int WorkshopMaskSide=32;
inline constexpr size_t WorkshopMaskBytes=8*WorkshopMaskSide*WorkshopMaskSide;
inline constexpr size_t WorkshopInputMaxBytes=16384;
struct WorkshopSeed {
    std::string id="abstract-calibration-v1";
    std::vector<uint8_t> masks;
    bool Valid() const {
        if(masks.empty())return id=="abstract-calibration-v1";
        if(masks.size()!=WorkshopMaskBytes||id!=picosha2::hash256_hex_string(masks))return false;
        for(int d=0;d<8;++d) {
            const auto begin=masks.begin()+d*WorkshopMaskSide*WorkshopMaskSide;
            const auto end=begin+WorkshopMaskSide*WorkshopMaskSide;
            if(std::none_of(begin,end,[](uint8_t v){return v==1;})||
                std::any_of(begin,end,[](uint8_t v){return v>1;}))return false;
        }
        return true;
    }
};
inline int WorkshopMaskColumn(int x,int y,int n,int d)
{
    constexpr int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
    const int dot=(2*x+1-n)*dx[d]+(2*y+1-n)*dy[d];
    const int extent=n*(std::abs(dx[d])+std::abs(dy[d]));
    return std::clamp((dot+extent)*WorkshopMaskSide/(2*extent),0,WorkshopMaskSide-1);
}
inline std::optional<WorkshopSeed> DecodeWorkshopInput(std::string_view input)
{
    if(input.size()>WorkshopInputMaxBytes||input.substr(0,9)!="AWINPUT1\n")return std::nullopt;
    input.remove_prefix(9);
    WorkshopSeed seed;
    seed.masks.reserve(WorkshopMaskBytes);
    for(char c:input){
        if(c=='\n'||c=='\r'||c==' '||c=='\t')continue;
        if((c!='0'&&c!='1')||seed.masks.size()==WorkshopMaskBytes)return std::nullopt;
        seed.masks.push_back(uint8_t(c-'0'));
    }
    seed.id=picosha2::hash256_hex_string(seed.masks);
    if(!seed.Valid())return std::nullopt;
    return seed;
}
// Original geometric capsule-like fixture, generated from independent lattice.
inline WorkshopSeed WorkshopTestSeed()
{
    WorkshopSeed seed;seed.masks.resize(WorkshopMaskBytes);
    constexpr int n=WorkshopMaskSide;
    for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x){
        const int a=2*x+1-n,b=2*y+1-n,c=2*z+1-n;
        if(a*a+b*b+std::max(0,std::abs(c)-12)*std::max(0,std::abs(c)-12)>15*15)continue;
        for(int d=0;d<8;++d)seed.masks[(d*n+z)*n+WorkshopMaskColumn(x,y,n,d)]=1;
    }
    seed.id=picosha2::hash256_hex_string(seed.masks);return seed;
}


class WorkshopVolume {
public:
    explicit WorkshopVolume(int resolution = 64,const WorkshopSeed &seed={})
        : n_(WorkshopResolutionValid(resolution) && seed.Valid() ? resolution : 0)
        , field_(size_t(n_) * n_ * n_)
    {
        if(!seed.masks.empty()){
            for(int z=0;z<n_;++z)for(int y=0;y<n_;++y)for(int x=0;x<n_;++x){
                const int row=(2*z+1)*WorkshopMaskSide/(2*n_);
                bool keep=true;
                for(int d=0;d<8;++d)if(!seed.masks[(d*WorkshopMaskSide+row)*WorkshopMaskSide+WorkshopMaskColumn(x,y,n_,d)]){
                    keep=false;break;
                }
                if(keep)field_[Index(x,y,z)]=255;
            }
            return;
        }
        // Integer equivalent of the original asymmetric calibration design.
        // No imported artwork and no platform trigonometry in the seed.
        const auto between = [this](int v, int lo, int hi) {
            const int p = 100 * (2 * v + 1);
            return p > lo * 2 * n_ && p < hi * 2 * n_;
        };
        for (int z = 0; z < n_; ++z)
            for (int y = 0; y < n_; ++y)
                for (int x = 0; x < n_; ++x)
                    if ((between(x, 29, 71) && between(y, 29, 71) && between(z, 0, 22))
                        || (between(x, 40, 60) && between(y, 40, 60) && between(z, 22, 82))
                        || (between(x, 23, 78) && between(y, 34, 66) && between(z, 65, 82))
                        || (between(x, 59, 84) && between(y, 40, 73) && between(z, 43, 61)))
                        field_[Index(x, y, z)] = 255;
    }

    int Resolution() const { return n_; }
    const std::vector<uint8_t> &Cells() const { return field_; }
    bool Inside(int x, int y, int z) const { return x >= 0 && y >= 0 && z >= 0 && x < n_ && y < n_ && z < n_; }
    uint8_t Value(int x, int y, int z) const { return Inside(x, y, z) ? field_[Index(x, y, z)] : 0; }
    bool Solid(int x, int y, int z) const { return Value(x, y, z) >= 128; }
    bool Apply(const WorkshopStroke &s)
    {
        if (n_ == 0 || !s.Valid()) return false;
        // A smooth stroke reads only the pre-stroke field, never scan-order edits.
        const auto prior = s.op == WorkshopOp::Smooth ? field_ : std::vector<uint8_t> {};
        std::array<int, 3> lo {}, hi {};
        for (int i = 0; i < 3; ++i) {
            lo[i] = std::clamp((s.center[i] - s.radius) * n_ / WorkshopUnit - 1, 0, n_ - 1);
            hi[i] = std::clamp((s.center[i] + s.radius) * n_ / WorkshopUnit + 1, 0, n_ - 1);
        }
        const int64_t radiusSquared = int64_t(s.radius) * s.radius;
        const int delta = (255 * s.strength + 50) / 100;
        for (int z = lo[2]; z <= hi[2]; ++z)
            for (int y = lo[1]; y <= hi[1]; ++y)
                for (int x = lo[0]; x <= hi[0]; ++x) {
                    const std::array<int, 3> cell { x, y, z };
                    int64_t distance = 0;
                    for (int i = 0; i < 3; ++i) {
                        const int64_t d = (2 * cell[i] + 1) * WorkshopUnit / (2 * n_) - s.center[i];
                        distance += d * d;
                    }
                    if (distance > radiusSquared) continue;
                    auto &v = field_[Index(x, y, z)];
                    if (s.op == WorkshopOp::Carve) v = uint8_t(std::max(0, int(v) - delta));
                    else if (s.op == WorkshopOp::Add) v = uint8_t(std::min(255, int(v) + delta));
                    else {
                        const auto read = [&](int a, int b, int c) -> int {
                            return Inside(a, b, c) ? prior[Index(a, b, c)] : 0;
                        };
                        const int mean = (read(x, y, z) + read(x-1, y, z) + read(x+1, y, z)
                            + read(x, y-1, z) + read(x, y+1, z) + read(x, y, z-1) + read(x, y, z+1) + 3) / 7;
                        v = uint8_t((v * (100 - s.strength) + mean * s.strength + 50) / 100);
                    }
                }
        return true;
    }

private:
    size_t Index(int x, int y, int z) const { return (size_t(z) * n_ + y) * n_ + x; }
    int n_;
    std::vector<uint8_t> field_;
};

inline std::optional<WorkshopVolume> ReplayWorkshop(const WorkshopRecipe &recipe, int n,const WorkshopSeed &seed={})
{
    if (!WorkshopResolutionValid(n) || !seed.Valid() || recipe.size() > WorkshopMaxStrokes) return std::nullopt;
    WorkshopVolume v(n,seed);
    for (const auto &s : recipe)
        if (!v.Apply(s)) return std::nullopt;
    return v;
}

class WorkshopHistory {
public:
    explicit WorkshopHistory(int n = 64,WorkshopSeed seed={}) : seed_(std::move(seed)),volume_(n,seed_) {}
    const WorkshopSeed &Seed() const { return seed_; }
    const WorkshopVolume &Volume() const { return volume_; }
    size_t Count() const { return active_; }
    size_t RedoCount() const { return strokes_.size() - active_; }
    WorkshopRecipe Recipe() const { return { strokes_.begin(), strokes_.begin() + active_ }; }
    bool Edit(const WorkshopStroke &s)
    {
        if (active_ >= WorkshopMaxStrokes || !volume_.Apply(s)) return false;
        strokes_.resize(active_);
        strokes_.push_back(s);
        ++active_;
        return true;
    }
    bool Undo()
    {
        if (!active_) return false;
        auto v = ReplayWorkshop(WorkshopRecipe(strokes_.begin(), strokes_.begin() + active_ - 1), volume_.Resolution(),seed_);
        if (!v) return false;
        volume_ = std::move(*v);
        --active_;
        return true;
    }
    bool Redo()
    {
        if (!RedoCount() || !volume_.Apply(strokes_[active_])) return false;
        ++active_;
        return true;
    }
    bool Load(const WorkshopRecipe &recipe)
    {
        auto v = ReplayWorkshop(recipe, volume_.Resolution(),seed_);
        if (!v) return false;
        volume_ = std::move(*v);
        strokes_ = recipe;
        active_ = strokes_.size();
        return true;
    }
private:
    WorkshopSeed seed_;
    WorkshopVolume volume_;
    WorkshopRecipe strokes_;
    size_t active_ = 0;
};

inline std::optional<std::string> EncodeWorkshopRecipe(const WorkshopRecipe &recipe,const WorkshopSeed &seed={})
{
    if (recipe.size() > WorkshopMaxStrokes||!seed.Valid()) return std::nullopt;
    std::string out = (seed.masks.empty()?"AW1 ":"AW2 ")+seed.id+" "+std::to_string(recipe.size())+"\n";
    for (const auto &s : recipe) {
        if (!s.Valid()) return std::nullopt;
        out += std::to_string(unsigned(s.op)) + " " + std::to_string(s.center[0]) + " "
            + std::to_string(s.center[1]) + " " + std::to_string(s.center[2]) + " "
            + std::to_string(s.radius) + " " + std::to_string(s.strength) + "\n";
    }
    return out;
}

inline std::optional<WorkshopRecipe> DecodeWorkshopRecipe(std::string_view input,const WorkshopSeed &seed={})
{
    if (input.size() > WorkshopMaxRecipeBytes||!seed.Valid()) return std::nullopt;
    const auto whitespace = [](char ch) { return ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t'; };
    const auto token = [&]() {
        while (!input.empty() && whitespace(input.front())) input.remove_prefix(1);
        size_t end = 0;
        while (end < input.size() && !whitespace(input[end])) ++end;
        const auto t = input.substr(0, end);
        input.remove_prefix(end);
        return t;
    };
    const auto number = [&](int &out) {
        const auto t = token();
        if (t.empty() || t.size() > 10) return false;
        const auto result = std::from_chars(t.data(), t.data() + t.size(), out);
        return result.ec == std::errc {} && result.ptr == t.data() + t.size();
    };
    int count = 0;
    if (token() != (seed.masks.empty()?"AW1":"AW2") || token() != seed.id || !number(count)
        || count < 0 || size_t(count) > WorkshopMaxStrokes) return std::nullopt;
    WorkshopRecipe recipe;
    recipe.reserve(size_t(count));
    for (int i = 0; i < count; ++i) {
        WorkshopStroke s;
        int op = 0;
        if (!number(op) || op < 0 || op > 2 || !number(s.center[0]) || !number(s.center[1])
            || !number(s.center[2]) || !number(s.radius) || !number(s.strength)) return std::nullopt;
        s.op = static_cast<WorkshopOp>(op);
        if (!s.Valid()) return std::nullopt;
        recipe.push_back(s);
    }
    if (!token().empty()) return std::nullopt;
    return recipe;
}

// Greedy merge coplanar surface faces; result is bounded, including hostile
// recipes. Empty output is valid, an over-budget extraction is not.
inline std::optional<VisualHull> WorkshopMesh(const WorkshopVolume &volume)
{
    const int n = volume.Resolution();
    if (!WorkshopResolutionValid(n)) return std::nullopt;
    VisualHull mesh;
    mesh.resolution = n;
    mesh.cells = std::count_if(volume.Cells().begin(), volume.Cells().end(), [](uint8_t v) { return v >= 128; });
    constexpr int corners[6][4][3] = {
        {{0,0,0},{0,0,1},{0,1,1},{0,1,0}}, {{1,0,0},{1,1,0},{1,1,1},{1,0,1}},
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}}, {{0,1,0},{0,1,1},{1,1,1},{1,1,0}},
        {{0,0,0},{0,1,0},{1,1,0},{1,0,0}}, {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}
    };
    std::vector<uint8_t> mask(size_t(n) * n);
    for (int d = 0; d < 6; ++d) {
        const int axis = d / 2, u = (axis + 1) % 3, v = (axis + 2) % 3;
        const int sign = (d % 2) ? 1 : -1;
        for (int slice = 0; slice < n; ++slice) {
            for (int b = 0; b < n; ++b)
                for (int a = 0; a < n; ++a) {
                    std::array<int, 3> p {};
                    p[axis] = slice; p[u] = a; p[v] = b;
                    const bool solid = volume.Solid(p[0], p[1], p[2]);
                    p[axis] += sign;
                    mask[size_t(b) * n + a] = solid && !volume.Solid(p[0], p[1], p[2]);
                }
            for (int b = 0; b < n; ++b)
                for (int a = 0; a < n; ++a) {
                    if (!mask[size_t(b) * n + a]) continue;
                    int width = 1, height = 1;
                    while (a + width < n && mask[size_t(b) * n + a + width]) ++width;
                    while (b + height < n && std::all_of(mask.begin() + size_t(b+height)*n+a,
                        mask.begin() + size_t(b+height)*n+a+width, [](uint8_t m) { return m != 0; })) ++height;
                    for (int row = 0; row < height; ++row)
                        std::fill_n(mask.begin() + size_t(b+row)*n+a, width, uint8_t(0));
                    if (mesh.faces.size() == WorkshopMaxFaces) return std::nullopt;
                    HullFace f {};
                    f.direction = uint8_t(d);
                    std::array<int, 3> base {}, extent { 1, 1, 1 };
                    base[axis] = slice; base[u] = a; base[v] = b;
                    extent[u] = width; extent[v] = height;
                    for (int i = 0; i < 4; ++i)
                        for (int j = 0; j < 3; ++j)
                            f.vertices[i][j] = float(base[j] + corners[d][i][j]*extent[j]) / n - (j < 2 ? .5f : 0.f);
                    mesh.faces.push_back(f);
                }
        }
    }
    return mesh;
}

// Ray cast against voxel cells in unit-cube coordinates; camera direction is
// the same perspective slope as the center pixel. DDA traverses each cell.
inline std::optional<std::array<int, 3>> WorkshopPick(const WorkshopVolume &volume,
    const std::array<double, 3> &origin, const std::array<double, 3> &direction)
{
    const int n = volume.Resolution();
    if (!WorkshopResolutionValid(n)) return std::nullopt;
    const double inf = std::numeric_limits<double>::infinity();
    double enter = 0, leave = 100;
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(origin[i]) || !std::isfinite(direction[i])) return std::nullopt;
        if (std::abs(direction[i]) < 1e-12) {
            if (origin[i] < 0 || origin[i] >= 1) return std::nullopt;
            continue;
        }
        const double a = -origin[i] / direction[i], b = (1-origin[i]) / direction[i];
        enter = std::max(enter, std::min(a,b));
        leave = std::min(leave, std::max(a,b));
    }
    if (enter >= leave || std::all_of(direction.begin(), direction.end(), [](double d) { return std::abs(d) < 1e-12; })) return std::nullopt;
    const double start = std::min(enter + 1e-9, (enter + leave) * .5);
    std::array<int,3> cell {}, step {};
    std::array<double,3> next {}, delta {};
    for (int i = 0; i < 3; ++i) {
        const double at = std::clamp(origin[i] + direction[i]*start, 0., 1.);
        cell[i] = std::clamp(int(at*n),0,n-1);
        if (std::abs(direction[i]) < 1e-12) { next[i] = delta[i] = inf; continue; }
        step[i] = direction[i] > 0 ? 1 : -1;
        const double boundary = double(cell[i] + (step[i] > 0 ? 1 : 0))/n;
        next[i] = (boundary-origin[i])/direction[i];
        delta[i] = 1./(std::abs(direction[i])*n);
    }
    for (int iter = 0; iter < 3*n+3 && volume.Inside(cell[0],cell[1],cell[2]); ++iter) {
        if (volume.Solid(cell[0],cell[1],cell[2])) {
            std::array<int,3> center {};
            for (int i=0;i<3;++i) center[i]=(2*cell[i]+1)*WorkshopUnit/(2*n);
            return center;
        }
        const double t = *std::min_element(next.begin(),next.end());
        if (t >= leave) break;
        for (int i=0;i<3;++i) if (next[i] <= t + 1e-10) { cell[i]+=step[i]; next[i]+=delta[i]; }
    }
    return std::nullopt;
}

} // namespace devilution::first_person
