#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace devilution::first_person {

// Eight calibrated orthographic views. Images are bottom-up, one byte per
// mask pixel. All eight views must have the same size and ground registration.
struct HullView {
    int width=0, height=0;
    std::vector<uint8_t> mask;
};
using HullViews=std::array<HullView,8>;
struct HullFace {
    std::array<std::array<float,3>,4> vertices;
    uint8_t direction;
};
struct VisualHull {
    int resolution=0;
    size_t cells=0;
    std::vector<HullFace> faces;
};
inline int HullColumn(int x,int y,int n,int direction,int width)
{
    constexpr double Pi=3.14159265358979323846;
    constexpr double Extent=1.4142135623730951;
    const double a=direction*Pi/4.;
    const double u=((2.*(x+.5)/n-1)*std::cos(a)+(2.*(y+.5)/n-1)*std::sin(a))/Extent;
    return std::clamp(int((u+1)*.5*width),0,width-1);
}
inline VisualHull BuildVisualHull(const HullViews &views,int n)
{
    VisualHull result;
    if(n<8||n>32)return result;
    const int w=views[0].width,h=views[0].height;
    if(w<8||h<8||w>256||h>256)return result;
    for(const auto &v:views)if(v.width!=w||v.height!=h||v.mask.size()!=size_t(w)*h||
        std::none_of(v.mask.begin(),v.mask.end(),[](uint8_t p){return p!=0;}))return result;
    result.resolution=n;
    std::vector<uint8_t> solid(size_t(n)*n*n);
    const auto index=[&](int x,int y,int z){return (size_t(z)*n+y)*n+x;};
    const auto occupied=[&](int x,int y,int z){
        return x>=0&&y>=0&&z>=0&&x<n&&y<n&&z<n&&solid[index(x,y,z)]!=0;
    };
    for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
        const int row=std::min(h-1,int((z+.5)*h/n));
        bool keep=true;
        for(int d=0;d<8;++d)if(!views[d].mask[size_t(row)*w+HullColumn(x,y,n,d,w)]){keep=false;break;}
        if(keep){solid[index(x,y,z)]=1;++result.cells;}
    }
    constexpr int offset[6][3]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
    constexpr int corners[6][4][3]={
        {{0,0,0},{0,0,1},{0,1,1},{0,1,0}},
        {{1,0,0},{1,1,0},{1,1,1},{1,0,1}},
        {{0,0,0},{1,0,0},{1,0,1},{0,0,1}},
        {{0,1,0},{0,1,1},{1,1,1},{1,1,0}},
        {{0,0,0},{0,1,0},{1,1,0},{1,0,0}},
        {{0,0,1},{1,0,1},{1,1,1},{0,1,1}}
    };
    for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(occupied(x,y,z)){
        for(int d=0;d<6;++d)if(!occupied(x+offset[d][0],y+offset[d][1],z+offset[d][2])){
            HullFace face{};face.direction=uint8_t(d);
            for(int i=0;i<4;++i)face.vertices[i]={
                float(x+corners[d][i][0])/n-.5f,
                float(y+corners[d][i][1])/n-.5f,
                float(z+corners[d][i][2])/n};
            result.faces.push_back(face);
        }
    }
    return result;
}
// Original abstract asymmetric calibration object, not game artwork.
// Produce the eight masks from an independent lattice occupancy predicate.
inline bool HullSampleCell(int x,int y,int z,int n)
{
    const double a=(x+.5)/n,b=(y+.5)/n,c=(z+.5)/n;
    return (a>.29&&a<.71&&b>.29&&b<.71&&c<.22)
        ||(a>.40&&a<.60&&b>.40&&b<.60&&c>=.22&&c<.82)
        ||(a>.23&&a<.78&&b>.34&&b<.66&&c>=.65&&c<.82)
        ||(a>.59&&a<.84&&b>.40&&b<.73&&c>=.43&&c<.61);
}
inline HullViews MakeHullSampleViews(int n)
{
    HullViews views{};
    if(n<8||n>32)return views;
    for(auto &v:views){v.width=n*2;v.height=n;v.mask.resize(size_t(v.width)*v.height);}
    for(int z=0;z<n;++z)for(int y=0;y<n;++y)for(int x=0;x<n;++x)if(HullSampleCell(x,y,z,n))
        for(int d=0;d<8;++d)views[d].mask[size_t(z)*views[d].width+HullColumn(x,y,n,d,views[d].width)]=1;
    return views;
}
} // namespace devilution::first_person
