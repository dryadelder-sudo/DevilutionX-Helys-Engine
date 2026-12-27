#pragma once
// Camera-space view models, independent of world collision, actor art and renderer.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <utility>

namespace devilution::first_person {
struct WeaponPoint { double x=0,y=0,z=0; };
struct WeaponFace { std::array<WeaponPoint,3> points{}; uint8_t role=0; };
struct WeaponModel { WeaponPoint pivot{}; std::vector<WeaponFace> faces; };
inline bool ParseWeaponModel(const uint8_t *bytes,size_t size,WeaponModel &out)
{
    if(!bytes||size<12||bytes[0]!='H'||bytes[1]!='W'||bytes[2]!='M'||bytes[3]!='1')return false;
    const auto u16=[](const uint8_t *p){return unsigned(p[0])|(unsigned(p[1])<<8);};
    const auto field=[&](const uint8_t *p){const int v=int(u16(p));return (v>=32768?v-65536:v)/16384.0;};
    const auto point=[&](const uint8_t *p){return WeaponPoint{field(p),field(p+2),field(p+4)};};
    const auto valid=[](WeaponPoint p){return std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})<=1.5;};
    const unsigned n=u16(bytes+4);
    if(!n||n>2500||size!=12+size_t(n)*19)return false;
    WeaponModel candidate;
    candidate.pivot=point(bytes+6);
    if(!valid(candidate.pivot))return false;
    candidate.faces.reserve(n);
    for(unsigned i=0;i<n;++i){
        const auto *p=bytes+12+i*19;
        if(*p>2)return false;
        WeaponFace f{{point(p+1),point(p+7),point(p+13)},*p};
        for(auto v:f.points)if(!valid(v))return false;
        candidate.faces.push_back(f);
    }
    out=std::move(candidate);return true;
}
struct WeaponScreenFace {
    std::array<std::array<float,2>,3> points{};
    double depth=0;
    uint8_t role=0,shade=0;
};
// Right-handed source: +Y muzzle-forward, +Z up. Camera projection is fixed
// independent of world FOV. Rotor turns about its authored Y-axis pivot.
inline WeaponPoint SpinWeaponPoint(WeaponPoint p,WeaponPoint pivot,double angle)
{
    const double x=p.x-pivot.x,z=p.z-pivot.z;
    const double c=std::cos(angle),s=std::sin(angle);
    return {pivot.x+x*c+z*s,p.y,pivot.z+z*c-x*s};
}
inline std::vector<WeaponScreenFace> ProjectWeaponModel(const WeaponModel &model,unsigned family,
    int width,int height,double bob,double spin,bool zoom,double recoil=0,bool mirror=false)
{
    std::vector<WeaponScreenFace> result;
    if(family>2||width<=0||height<=0)return result;
    const double scale=std::array<double,3>{0.55,0.93,0.86}[family];
    const double focal=height*1.05,offsetX=zoom?0.0:0.29;
    const double offsetZ=zoom?-0.25:-0.31,offsetY=0.82;
    const double yaw=zoom?0.0:-0.12;
    const double c=std::cos(yaw),s=std::sin(yaw);
    result.reserve(model.faces.size());
    for(const auto &face:model.faces){
        std::array<WeaponPoint,3> p{};
        WeaponScreenFace f;f.role=face.role;
        bool valid=true;
        for(unsigned i=0;i<3;++i){
            auto v=face.points[i];
            if(face.role==1)v=SpinWeaponPoint(v,model.pivot,spin);
            if(family==0){const double c=std::cos(recoil),s=std::sin(recoil);v={v.x,v.y*c-v.z*s,v.y*s+v.z*c};}
            p[i]={offsetX+scale*(v.x*c+v.y*s),offsetY+scale*(v.y*c-v.x*s),offsetZ+scale*v.z};
            if(mirror)p[i].x=-p[i].x;
            if(p[i].y<=0.12){valid=false;break;}
            f.points[i]={float(width*.5+focal*p[i].x/p[i].y),float(height*.5-focal*p[i].z/p[i].y+bob)};
            f.depth+=p[i].y/3;
        }
        if(!valid)continue;
        const WeaponPoint a{p[1].x-p[0].x,p[1].y-p[0].y,p[1].z-p[0].z};
        const WeaponPoint b{p[2].x-p[0].x,p[2].y-p[0].y,p[2].z-p[0].z};
        const WeaponPoint n{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
        const double len=std::sqrt(n.x*n.x+n.y*n.y+n.z*n.z);
        if(len<1e-10)continue;
        // Two-sided preview materials support the supplied art's disconnected
        // components; depth ordering is a provisional painter pass.
        f.shade=uint8_t(std::clamp(int(7*std::abs((n.x*.35-n.y*.5+n.z*.79)/len)),0,7));
        const auto &v=f.points;
        if(std::max({v[0][0],v[1][0],v[2][0]})<0||std::min({v[0][0],v[1][0],v[2][0]})>=width||
            std::max({v[0][1],v[1][1],v[2][1]})<0||std::min({v[0][1],v[1][1],v[2][1]})>=height)continue;
        result.push_back(f);
    }
    std::stable_sort(result.begin(),result.end(),[](const auto &a,const auto &b){return a.depth>b.depth;});
    return result;
}
template<class Surface>
inline void RasterWeaponFace(const Surface &out,const WeaponScreenFace &face,uint8_t color)
{
    const auto &p=face.points;
    const auto edge=[](const auto &a,const auto &b,double x,double y){return (b[0]-a[0])*(y-a[1])-(b[1]-a[1])*(x-a[0]);};
    const double area=edge(p[0],p[1],p[2][0],p[2][1]);
    if(std::abs(area)<1e-5)return;
    const int left=std::max(0,int(std::floor(std::min({p[0][0],p[1][0],p[2][0]}))));
    const int right=std::min(out.w()-1,int(std::ceil(std::max({p[0][0],p[1][0],p[2][0]}))));
    const int top=std::max(0,int(std::floor(std::min({p[0][1],p[1][1],p[2][1]}))));
    const int bottom=std::min(out.h()-1,int(std::ceil(std::max({p[0][1],p[1][1],p[2][1]}))));
    for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x)
        if(edge(p[0],p[1],x+.5,y+.5)*area>=0&&edge(p[1],p[2],x+.5,y+.5)*area>=0&&edge(p[2],p[0],x+.5,y+.5)*area>=0)
            out[{x,y}]=color;
}
} // namespace devilution::first_person
