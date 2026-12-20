#pragma once
#include "first_person_architecture_editor.hpp"
#include <vector>

namespace devilution::first_person {

// A transformed model's convex horizontal envelope. Used for ownership
// arbitration (including the open interior of a building), not wall collision.
// The latter still rasterizes actual faces within the actor height interval.
struct SceneFootprint {
    std::vector<Vec2> hull;
    double minZ=0,maxZ=0;
    bool Valid() const { return hull.size()>=3; }
};
inline double FootprintCross(Vec2 a,Vec2 b,Vec2 c)
{
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
inline SceneFootprint MeshFootprint(const PropVolume &mesh)
{
    SceneFootprint f;
    std::vector<Vec2> points;
    f.minZ=std::numeric_limits<double>::infinity();f.maxZ=-f.minZ;
    for(const auto &face:mesh.faces)for(const auto &v:face.vertices) {
        points.push_back(v.position);
        f.minZ=std::min(f.minZ,v.height);f.maxZ=std::max(f.maxZ,v.height);
    }
    std::sort(points.begin(),points.end(),[](Vec2 a,Vec2 b){return a.x<b.x||(a.x==b.x&&a.y<b.y);});
    points.erase(std::unique(points.begin(),points.end(),[](Vec2 a,Vec2 b){return a.x==b.x&&a.y==b.y;}),points.end());
    if(points.size()<3)return f;
    for(auto p:points) {
        while(f.hull.size()>=2&&FootprintCross(f.hull[f.hull.size()-2],f.hull.back(),p)<=1e-10)f.hull.pop_back();
        f.hull.push_back(p);
    }
    const size_t lower=f.hull.size();
    for(size_t i=points.size()-1;i>0;--i) {
        const auto p=points[i-1];
        while(f.hull.size()>lower&&FootprintCross(f.hull[f.hull.size()-2],f.hull.back(),p)<=1e-10)f.hull.pop_back();
        f.hull.push_back(p);
    }
    f.hull.pop_back();
    return f;
}
inline bool FootprintsOverlap(const SceneFootprint &a,const SceneFootprint &b)
{
    if(!a.Valid()||!b.Valid()||a.maxZ<b.minZ||b.maxZ<a.minZ)return false;
    const auto bounds=[](const auto &hull) {
        std::array<double,4> box{hull[0].x,hull[0].y,hull[0].x,hull[0].y};
        for(auto p:hull){box[0]=std::min(box[0],p.x);box[1]=std::min(box[1],p.y);box[2]=std::max(box[2],p.x);box[3]=std::max(box[3],p.y);}
        return box;
    };
    const auto x=bounds(a.hull),y=bounds(b.hull);
    if(x[2]<=y[0]||y[2]<=x[0]||x[3]<=y[1]||y[3]<=x[1])return false;
    const auto separated=[](const auto &one,const auto &other) {
        for(size_t i=0;i<one.size();++i) {
            const auto v=one[i],w=one[(i+1)%one.size()];
            const Vec2 axis{w.y-v.y,v.x-w.x};
            double lo=std::numeric_limits<double>::infinity(),hi=-lo;
            double lo2=lo,hi2=hi;
            for(auto p:one){const double x=p.x*axis.x+p.y*axis.y;lo=std::min(lo,x);hi=std::max(hi,x);}
            for(auto p:other){const double x=p.x*axis.x+p.y*axis.y;lo2=std::min(lo2,x);hi2=std::max(hi2,x);}
            if(hi<=lo2+1e-9||hi2<=lo+1e-9)return true;
        }
        return false;
    };
    return !separated(a.hull,b.hull)&&!separated(b.hull,a.hull);
}
inline bool FootprintOwnsTile(const SceneFootprint &f,int x,int y)
{
    // Actor-centered tile occupancy; avoid removing adjacent scenery merely
    // because the bounding box of a rotated model grazes an outer tile.
    constexpr double r=.22;
    const double cx=x+.5,cy=y+.5;
    const SceneFootprint tile{{{cx-r,cy-r},{cx+r,cy-r},{cx+r,cy+r},{cx-r,cy+r}},.06,1.1};
    return FootprintsOverlap(f,tile);
}

// Runtime navigation remains tile-based. Rasterize the transformed model's
// actor-height surface into the shared navigation grid, not its source tile map.
// Ordinary props use their existing center-radius approximation. Authored
// walls also supercover every tile touched by the clipped projected surface,
// so thin or shifted walls between tile centers cannot disappear.
// First vertical-navigation contract: only authored flat thresholds up to
// 0.30 world tiles above base terrain; no stacked floors or arbitrary climbs.
inline constexpr double ArchitectureMaxStepHeight = .30;
// Render-only easing. The authoritative foot support and body collision
// always use the exact geometry query, never this interpolated value.
inline constexpr double ArchitectureStepEaseMs = 130.;
class ArchitectureHeightPresentation {
public:
    void Reset(double height=0.) {
        value_=start_=target_=std::clamp(height,0.,ArchitectureMaxStepHeight);
        elapsed_=ArchitectureStepEaseMs;
    }
    double Advance(double height,double deltaMs) {
        height=std::clamp(height,0.,ArchitectureMaxStepHeight);
        if(std::abs(height-target_)>1e-8) {
            start_=value_;
            target_=height;
            elapsed_=0.;
        }
        elapsed_=std::min(ArchitectureStepEaseMs,elapsed_+std::max(0.,deltaMs));
        const double t=elapsed_/ArchitectureStepEaseMs;
        const double u=t*t*(3.-2.*t);
        value_=start_+(target_-start_)*u;
        return value_;
    }
private:
    double value_=0.,start_=0.,target_=0.,elapsed_=ArchitectureStepEaseMs;
};
enum class ArchitectureCollision : int8_t { Native = -1, Open = 0, Blocked = 1 };
class ArchitectureCollisionGrid {
public:
    void Reset(int width, int height) {
        width_ = width; height_ = height; extraWallCells_=0;
        data_.assign(size_t(width) * height, ArchitectureCollision::Native);
        base_=data_;center_.assign(data_.size(),false);buckets_.assign(data_.size(),{});polygons_.clear();edgeCache_.assign(data_.size(),{});edgeCacheUsed_=false;
        heightBuckets_.assign(data_.size(),{});heightFaces_.clear();
    }
    void Open(size_t cell) {
        if (cell < data_.size() && data_[cell] == ArchitectureCollision::Native)
            data_[cell] = ArchitectureCollision::Open;
        if(cell<base_.size()&&base_[cell]==ArchitectureCollision::Native)base_[cell]=ArchitectureCollision::Open;
    }
    ArchitectureCollision At(int x, int y) const {
        if (x < 0 || y < 0 || x >= width_ || y >= height_ || data_.empty())
            return ArchitectureCollision::Native;
        return data_[size_t(x) * height_ + y];
    }
    ArchitectureCollision GameplayAt(int x,int y,bool freeMotion) const {
        if(x<0||y<0||x>=width_||y>=height_||base_.empty())return ArchitectureCollision::Native;
        const auto i=size_t(x)*height_+y;
        return !freeMotion&&!Fits({x+.5,y+.5})?ArchitectureCollision::Blocked:base_[i];
    }
    double FootHeight(Vec2 p) const {
        const int x=Tile(p.x),y=Tile(p.y);
        if(x<0||y<0||x>=width_||y>=height_||heightBuckets_.empty())return 0.;
        double z=0.;
        for(auto id:heightBuckets_[size_t(x)*height_+y]) {
            const auto &face=heightFaces_[id];
            if(face.support>z&&Touches(face.points,p))z=face.support;
        }
        return z;
    }
    bool Fits(Vec2 p) const {
        const int x=Tile(p.x),y=Tile(p.y);
        if(x<0||y<0||x>=width_||y>=height_||buckets_.empty())return true;
        const auto i=size_t(x)*height_+y;
        const double feet=FootHeight(p);
        if(feet==0.) {
            for(auto id:buckets_[i])if(Touches(polygons_[id],p))return false;
        } else {
            // Re-test the full authored body interval at raised foot height.
            // A low riser is below the feet; walls and low ceilings remain solid.
            for(auto id:heightBuckets_[i]) {
                const auto &face=heightFaces_[id];
                if(face.maxZ<feet+.06||face.minZ>feet+1.1)continue;
                const auto clipped=ClipBody(face.points,feet+.06,feet+1.1);
                if(clipped.size()>=2&&Touches(clipped,p))return false;
            }
        }
        return true;
    }
    bool StepFits(Vec2 a,Vec2 b) const {
        const auto d=b-a;
        const int steps=std::max(1,int(std::ceil(std::hypot(d.x,d.y)/.04)));
        for(int i=1;i<=steps;++i)if(!Fits(a+d*(double(i)/steps)))return false;
        return true;
    }
    bool TileStepFits(int x,int y,int nx,int ny) const {
        if(x<0||y<0||x>=width_||y>=height_||nx<0||ny<0||nx>=width_||ny>=height_||edgeCache_.empty())return true;
        const int dx=nx-x,dy=ny-y;
        if(std::abs(dx)>1||std::abs(dy)>1)return false;
        if(!dx&&!dy)return true;
        auto &value=edgeCache_[size_t(x)*height_+y][(dx+1)*3+dy+1];
        if(!value) {
            edgeCacheUsed_=true;
            value=StepFits({x+.5,y+.5},{nx+.5,ny+.5})?1:2;
            edgeCache_[size_t(nx)*height_+ny][(1-dx)*3+1-dy]=value;
        }
        return value==1;
    }
    size_t Count(ArchitectureCollision state) const { return size_t(std::count(data_.begin(),data_.end(),state)); }
    size_t ExtraWallCells() const { return extraWallCells_; }
    void Add(const PropVolume &mesh, bool coverWalls = false) {
        if(edgeCacheUsed_){std::fill(edgeCache_.begin(),edgeCache_.end(),std::array<uint8_t,9>{});edgeCacheUsed_=false;}
        constexpr double radius = .22, bottom = .06, top = 1.1;
        for (const auto &face : mesh.faces) {
            if(face.foliage)continue; // canopy is not a ground-level solid
            // Clip the transformed face to the actor's vertical body interval.
            std::vector<TownVolumePoint> polygon;
            polygon.reserve(5);
            for (const auto &v : face.vertices)
                polygon.push_back({v.position.x, v.position.y, v.height});
            if(coverWalls)AddHeightFace(polygon);
            polygon=ClipBody(std::move(polygon),bottom,top);
            if (polygon.size() < 2) continue;
            double x0=polygon[0].x,x1=x0,y0=polygon[0].y,y1=y0;
            for (auto v:polygon) { x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y); }
            const auto touches = [&](Vec2 p) { return Touches(polygon,p); }; 
            size_t polygonId=0;
            if(coverWalls) { polygonId=polygons_.size();polygons_.push_back(polygon); }
            // Segment / tile intersection is independent of face winding and
            // handles the degenerate XY projection of a vertical triangle.
            // A tiny deterministic bias assigns an exact grid-line wall to
            // one side, instead of blocking both rows solely on contact.
            const auto crossesTile = [&](int x, int y) {
                constexpr double bias=1e-8;
                const double left=x-bias,right=x+1-bias,low=y-bias,high=y+1-bias;
                for(size_t i=0;i<polygon.size();++i) {
                    const auto a=polygon[i], b=polygon[(i+1)%polygon.size()];
                    double enter=0,exit=1;
                    const auto clip=[&](double origin,double delta,double lo,double hi) {
                        if(std::abs(delta)<1e-12)return origin>=lo&&origin<=hi;
                        double t0=(lo-origin)/delta,t1=(hi-origin)/delta;
                        if(t0>t1)std::swap(t0,t1);
                        enter=std::max(enter,t0);exit=std::min(exit,t1);
                        return enter<=exit;
                    };
                    if(clip(a.x,b.x-a.x,left,right)&&clip(a.y,b.y-a.y,low,high)
                        &&(exit-enter)*std::hypot(b.x-a.x,b.y-a.y)>1e-7)return true;
                }
                return false;
            };
            for(int x=std::max(0,Tile(x0-radius));x<=std::min(width_-1,Tile(x1+radius));++x)
                for(int y=std::max(0,Tile(y0-radius));y<=std::min(height_-1,Tile(y1+radius));++y)
                    {
                        const auto i=size_t(x)*height_+y;
                        const bool hit=touches({x+.5,y+.5});
                        if(coverWalls) {
                            buckets_[i].push_back(polygonId);
                            if(hit)center_[i]=true;
                        } else if(hit)base_[i]=ArchitectureCollision::Blocked;
                        auto &cell=data_[i];
                        if(hit)cell=ArchitectureCollision::Blocked;
                        else if(coverWalls&&cell!=ArchitectureCollision::Blocked&&crossesTile(x,y)) {
                            cell=ArchitectureCollision::Blocked;
                            ++extraWallCells_;
                        }
                    }
        }
    }
private:
    struct HeightFace {
        std::vector<TownVolumePoint> points;
        double minZ,maxZ,support;
    };
    void AddHeightFace(const std::vector<TownVolumePoint> &p) {
        double x0=p[0].x,x1=x0,y0=p[0].y,y1=y0,z0=p[0].z,z1=z0;
        for(auto v:p) {
            x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);
            z0=std::min(z0,v.z);z1=std::max(z1,v.z);
        }
        if(z1<=0.||z0>1.1+ArchitectureMaxStepHeight)return;
        // Flat non-degenerate triangles only. Winding is deliberately not
        // trusted; open/underside models still undergo full body clearance.
        const double area=(p[1].x-p[0].x)*(p[2].y-p[0].y)-(p[1].y-p[0].y)*(p[2].x-p[0].x);
        const double support=z1<=ArchitectureMaxStepHeight+1e-9&&z0>0.&&z1-z0<1e-6&&std::abs(area)>1e-10?z1:0.;
        const size_t id=heightFaces_.size();
        heightFaces_.push_back({p,z0,z1,support});
        for(int x=std::max(0,Tile(x0-.22));x<=std::min(width_-1,Tile(x1+.22));++x)
            for(int y=std::max(0,Tile(y0-.22));y<=std::min(height_-1,Tile(y1+.22));++y)
                heightBuckets_[size_t(x)*height_+y].push_back(id);
    }
    static std::vector<TownVolumePoint> ClipBody(std::vector<TownVolumePoint> polygon,double bottom,double top) {
        for(const auto &plane:{std::pair<double,bool>{bottom,true},{top,false}}) {
            if(polygon.empty())break;
            std::vector<TownVolumePoint> next;
            const auto inside=[&](const TownVolumePoint &p){return plane.second?p.z>=plane.first:p.z<=plane.first;};
            for(size_t i=0;i<polygon.size();++i) {
                const auto a=polygon[i],b=polygon[(i+1)%polygon.size()];
                const bool ai=inside(a),bi=inside(b);
                if(ai)next.push_back(a);
                if(ai!=bi) {
                    const double t=(plane.first-a.z)/(b.z-a.z);
                    next.push_back({a.x+t*(b.x-a.x),a.y+t*(b.y-a.y),plane.first});
                }
            }
            polygon=std::move(next);
        }
        return polygon;
    }
    static bool Touches(const std::vector<TownVolumePoint> &polygon,Vec2 p) {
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
                    if(diff.x*diff.x+diff.y*diff.y<=.22*.22)return true;
                }
                return std::abs(area)>1e-10&&!(pos&&neg);
    }
    mutable std::vector<std::array<uint8_t,9>> edgeCache_;
    mutable bool edgeCacheUsed_=false;
    std::vector<ArchitectureCollision> base_;
    std::vector<bool> center_;
    std::vector<std::vector<size_t>> buckets_;
    std::vector<std::vector<TownVolumePoint>> polygons_;
    std::vector<HeightFace> heightFaces_;
    std::vector<std::vector<size_t>> heightBuckets_;
    int width_=0,height_=0;
    size_t extraWallCells_=0;
    std::vector<ArchitectureCollision> data_;
};
} // namespace devilution::first_person
