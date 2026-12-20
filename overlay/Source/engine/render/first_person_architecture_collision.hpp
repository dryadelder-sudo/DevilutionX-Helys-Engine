#pragma once
#include "first_person_architecture_editor.hpp"
#include <vector>

namespace devilution::first_person {

// Runtime navigation remains tile-based. Rasterize the transformed model's
// actor-height surface into the shared navigation grid, not its source tile map.
// A short radius at each tile center accounts for the native actor footprint.
enum class ArchitectureCollision : int8_t { Native = -1, Open = 0, Blocked = 1 };
class ArchitectureCollisionGrid {
public:
    void Reset(int width, int height) {
        width_ = width; height_ = height;
        data_.assign(size_t(width) * height, ArchitectureCollision::Native);
    }
    void Open(size_t cell) {
        if (cell < data_.size() && data_[cell] == ArchitectureCollision::Native)
            data_[cell] = ArchitectureCollision::Open;
    }
    ArchitectureCollision At(int x, int y) const {
        if (x < 0 || y < 0 || x >= width_ || y >= height_ || data_.empty())
            return ArchitectureCollision::Native;
        return data_[size_t(x) * height_ + y];
    }
    void Add(const PropVolume &mesh) {
        constexpr double radius = .22, bottom = .06, top = 1.1;
        for (const auto &face : mesh.faces) {
            // Clip the transformed face to the actor's vertical body interval.
            std::vector<TownVolumePoint> polygon;
            polygon.reserve(5);
            for (const auto &v : face.vertices)
                polygon.push_back({v.position.x, v.position.y, v.height});
            for (const auto &plane : {std::pair<double,bool>{bottom,true}, {top,false}}) {
                if (polygon.empty()) break;
                std::vector<TownVolumePoint> next;
                const auto inside = [&](const TownVolumePoint &p) { return plane.second ? p.z >= plane.first : p.z <= plane.first; };
                for (size_t i = 0; i < polygon.size(); ++i) {
                    const auto a = polygon[i], b = polygon[(i + 1) % polygon.size()];
                    const bool ai = inside(a), bi = inside(b);
                    if (ai) next.push_back(a);
                    if (ai != bi) {
                        const double t = (plane.first - a.z) / (b.z - a.z);
                        next.push_back({a.x + t*(b.x-a.x), a.y + t*(b.y-a.y), plane.first});
                    }
                }
                polygon = std::move(next);
            }
            if (polygon.size() < 2) continue;
            double x0=polygon[0].x,x1=x0,y0=polygon[0].y,y1=y0;
            for (auto v:polygon) { x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y); }
            const auto touches = [&](Vec2 p) {
                bool pos=false, neg=false;
                double area=0;
                for(size_t i=0;i<polygon.size();++i) {
                    const auto a=polygon[i], b=polygon[(i+1)%polygon.size()];
                    const Vec2 d{b.x-a.x,b.y-a.y}, v{p.x-a.x,p.y-a.y};
                    const double cross=d.x*v.y-d.y*v.x;
                    pos|=cross>1e-10;neg|=cross< -1e-10;
                    area+=a.x*b.y-b.x*a.y;
                    const double len=d.x*d.x+d.y*d.y;
                    const double t=len>1e-14?std::clamp((v.x*d.x+v.y*d.y)/len,0.,1.):0.;
                    const Vec2 diff=v-d*t;
                    if(diff.x*diff.x+diff.y*diff.y<=radius*radius)return true;
                }
                return std::abs(area)>1e-10&&!(pos&&neg);
            };
            for(int x=std::max(0,Tile(x0-radius));x<=std::min(width_-1,Tile(x1+radius));++x)
                for(int y=std::max(0,Tile(y0-radius));y<=std::min(height_-1,Tile(y1+radius));++y)
                    if(touches({x+.5,y+.5}))data_[size_t(x)*height_+y]=ArchitectureCollision::Blocked;
        }
    }
private:
    int width_=0,height_=0;
    std::vector<ArchitectureCollision> data_;
};
} // namespace devilution::first_person
