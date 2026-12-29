#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <cmath>

#include "engine/render/first_person_geometry.hpp"

namespace devilution::first_person {

// All coordinates are world-space: position.x/y in native Diablo tile
// units, height above floor, texture coordinates repeat in unit space.
// Color zero is transparent; the palette and light tables are separate.
// Material views borrow immutable pixels for the duration of a submission.
// The cached town groups refer to level-lifetime material arrays. A future
// deferred/GPU backend must upload or own pixels before that lifetime ends.
// The fragment light grid is independent of geometry and current each frame.
inline constexpr uint32_t SourceLightFlag=65536U, SourceRowsFlag=131072U, SourceLiquidFlag=262144U, SourceShoreFlag=524288U;
inline constexpr size_t SourceLightSide=128, SourceLightGridWords=SourceLightSide*SourceLightSide;
inline constexpr size_t SourceLampAzimuth=24,SourceLampElevation=5;
inline constexpr size_t SourceLampSamples=SourceLampAzimuth*SourceLampElevation;
inline constexpr size_t SourceLampLimit=24, SourceLampStride=8+SourceLampSamples, SourceLightHeader=6;
inline constexpr size_t SourceLightWords=SourceLightHeader+SourceLightGridWords+SourceLampLimit*SourceLampStride+4*256;
struct SourceLamp {
    float x=0,y=0,z=0,power=0,reach=1;
    float normalX=0,normalY=0; // outward for aperture spills, zero for room lamps
    bool visibilityReady=false;
    std::array<float,SourceLampSamples> visibility{};
    double Transmission(double dx,double dy,double dz) const {
        const double horizontal=std::hypot(dx,dy),distance=std::hypot(horizontal,dz);
        const double cone=(normalX==0&&normalY==0)||horizontal<1e-6?1.:
            std::clamp(.20+1.05*(normalX*dx+normalY*dy)/horizontal,0.,1.);
        if(!visibilityReady||distance<1e-6)return cone;
        double az=std::atan2(dy,dx)*(SourceLampAzimuth/(2.*Pi));
        if(az<0)az+=SourceLampAzimuth;
        const double el=std::clamp((std::atan2(dz,horizontal)/Pi+.5)*(SourceLampElevation-1),0.,double(SourceLampElevation-1));
        const int ax=int(std::floor(az)),ey=int(std::floor(el));
        const auto pass=[&](int a,int e) {
            const float hit=visibility[size_t(std::min(e,int(SourceLampElevation)-1))*SourceLampAzimuth+size_t(a%int(SourceLampAzimuth))];
            return std::clamp((hit-distance+.08)/.12,0.,1.);
        };
        const double u=az-ax,v=el-ey;
        return cone*((pass(ax,ey)*(1-u)+pass(ax+1,ey)*u)*(1-v)
            +(pass(ax,ey+1)*(1-u)+pass(ax+1,ey+1)*u)*v);
    }
};
struct SourceLightField {
    int width=0,height=0, levels=16;
    bool town=false;
    float phase=0;
    std::vector<uint32_t> grid; // dungeon darkness or town per-tile lamp bitmask
    std::vector<SourceLamp> lamps;
    std::array<std::array<uint8_t,256>,4> warm{};
    bool warmReady=false;
    bool Valid() const {
        return levels>0&&levels<=256&&width>0&&height>0
            &&width<=int(SourceLightSide)&&height<=int(SourceLightSide)
            &&grid.size()==size_t(width)*height&&lamps.size()<=SourceLampLimit;
    }
    uint8_t Warm(uint8_t index,double darkness) const {
        if(!town||!warmReady)return index;
        const int row=std::clamp(int(std::lround(3.-darkness)),0,3);
        return warm[row][index];
    }
    void IndexTownLamps() {
        if(!town||!Valid())return;
        std::fill(grid.begin(),grid.end(),0);
        for(size_t i=0;i<lamps.size();++i) {
            const auto& l=lamps[i];
            const int x0=std::max(0,int(std::floor(l.x-l.reach))),x1=std::min(width-1,int(std::floor(l.x+l.reach)));
            const int y0=std::max(0,int(std::floor(l.y-l.reach))),y1=std::min(height-1,int(std::floor(l.y+l.reach)));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)grid[size_t(y)*width+x]|=uint32_t(1)<<i;
        }
    }
    double Sample(double x,double y,double z) const {
        if(!Valid())return 0;
        if(town) {
            double light=3.0;
            const int cx=int(std::floor(x)),cy=int(std::floor(y));
            const uint32_t mask=cx<0||cy<0||cx>=width||cy>=height?0:grid[size_t(cy)*width+cx];
            for(size_t i=0;i<lamps.size();++i) {
                if((mask&(uint32_t(1)<<i))==0)continue;
                const auto& l=lamps[i];
                const double dx=x-l.x,dy=y-l.y,dz=z-l.z;
                const double d2=dx*dx+dy*dy+dz*dz, r2=l.reach*l.reach;
                if(d2>=r2||r2<=0)continue;
                const double t=1-d2/r2;
                light-=l.power*t*t*l.Transmission(dx,dy,dz);
            }
            return std::clamp(light,0.,double(levels-1));
        }
        const double fx=x-.5,fy=y-.5;
        const int ix=int(std::floor(fx)),iy=int(std::floor(fy));
        const auto at=[&](int a,int b)->double {
            return a<0||b<0||a>=width||b>=height?levels-1:grid[size_t(b)*width+a];
        };
        const double tx=fx-ix,ty=fy-iy;
        const double a=at(ix,iy)+(at(ix+1,iy)-at(ix,iy))*tx;
        const double b=at(ix,iy+1)+(at(ix+1,iy+1)-at(ix,iy+1))*tx;
        return a+(b-a)*ty;
    }
};
inline int SourceLightLevel(double light,int levels,int x,int y) {
    constexpr int bayer[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    return int(std::clamp(std::floor(light+(bayer[(y&3)*4+(x&3)]+.5)/16.),0.,double(std::max(0,levels-1))));
}
inline double SourceShoreDarkness(double x,double y,double z,float phase) {
    return z<-.065+.018*std::sin(7*x+5*y+phase)?2.:0.;
}
inline Vec2 SourceLiquidUv(Vec2 uv,Vec2 world,float phase) {
    return {uv.x+.045*std::sin(world.y*2.7+phase)+.025*std::cos(world.x*3.1-phase),
            uv.y+.045*std::cos(world.x*2.3-phase)+.025*std::sin(world.y*3.3+phase)};
}
struct IndexedMaterialView {
    const uint8_t *pixels;
    int width;
    int height;
    int light;
    bool kayoFiltered=false;
    const SourceLightField* sourceLight=nullptr;
    std::array<const uint8_t*,32> sourceRows{};
    uint8_t sourceRowCount=0;
    bool sourceLiquid=false,sourceShore=false;
};
struct WorldTriangle {
    std::array<MeshVertex, 3> vertices;
    IndexedMaterialView material;
};
struct WorldQuad {
    std::array<MeshVertex, 4> vertices;
    IndexedMaterialView material;
};
struct WorldMeshGroup {
    Vec2 center;
    double radius;
    std::vector<WorldQuad> faces;
};

// Preserve the original winding and quad split for software parity.
// A degenerate second triangle is intentional for the legacy town
// triangular faces; the CPU backend already rejects zero-area triangles.
template<class Submit>
inline void EmitWorldQuad(const WorldQuad &q, Submit &&submit)
{
    submit(WorldTriangle{{q.vertices[0], q.vertices[1], q.vertices[2]}, q.material});
    submit(WorldTriangle{{q.vertices[0], q.vertices[2], q.vertices[3]}, q.material});
}
} // namespace devilution::first_person
