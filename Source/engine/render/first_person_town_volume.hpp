#pragma once

// Generic transported-frame tapered tube algorithm adapted from Douglas Pan's
// diablo-3d, Source/engine/render/town_volume.cpp (Tube), revision
// 1e0fcf3855a566a32b15391402fc0b4f3652eb60, Sustainable Use License 1.0.
// Modified for this engine's coordinate system, material contract and original
// procedural shapes. No source game model, sprite stencil or texture imported.
#include "first_person_geometry.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace devilution::first_person {

struct TownVolumePoint {
    double x,y,z;
    TownVolumePoint operator+(TownVolumePoint b) const { return {x+b.x,y+b.y,z+b.z}; }
    TownVolumePoint operator-(TownVolumePoint b) const { return {x-b.x,y-b.y,z-b.z}; }
    TownVolumePoint operator*(double s) const { return {x*s,y*s,z*s}; }
};
inline double VolumeDot(TownVolumePoint a,TownVolumePoint b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline TownVolumePoint VolumeCross(TownVolumePoint a,TownVolumePoint b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
inline TownVolumePoint VolumeUnit(TownVolumePoint p) {
    const double n=std::sqrt(VolumeDot(p,p));
    return n>1e-10?p*(1/n):TownVolumePoint{0,0,1};
}
struct TownVolumeFace {
    std::array<MeshVertex,3> vertices;
    uint8_t shade;
    bool foliage;
    uint16_t texture=0xffff; // optional local indexed material, independent of shade
    int8_t lightBias=0; // direct scene producer optional additional darkness
    uint8_t bakedLightRows=0; // consecutive already-lit upstream textures
    bool kayoFiltered=false;
    bool sourceLiquid=false,sourceShore=false;
};
using TownVolumePalette=std::array<std::array<uint8_t,3>,256>;
enum class TownVolumeKind { None, Bare, Leafy };

// Deliberately conservative: require a rooted silhouette, a narrow lower
// stem, and evidence of botanical colors. Unknown props retain native art.
// Color statistics are not a stencil and do not determine the new mesh shape.
inline TownVolumeKind ClassifyTownVolume(const uint8_t *pixels,int w,int h,const TownVolumePalette &palette) {
    if(!pixels || w<16 || h<64 || h<w/2 || w>1024 || h>1024)return TownVolumeKind::None;
    int crown=0,stem=0,upper=0,lower=0,green=0,upperWood=0,lowerWood=0;
    for(int y=0;y<h;++y) {
        int lo=w,hi=-1;
        for(int x=0;x<w;++x) {
            const uint8_t c=pixels[y*w+x];
            if(!c)continue;
            lo=std::min(lo,x);hi=std::max(hi,x);
            const auto &rgb=palette[c];
            const int r=rgb[0],g=rgb[1],b=rgb[2];
            const bool wood=r>=g+5 && g>=b+4 && r>=30 && r<195;
            if(y<h*3/4) {
                ++upper;
                green+=g>=r+3 && g>=b+8 && g>=30;
                upperWood+=wood;
            }
            if(y>=h*7/8) { ++lower;lowerWood+=wood; }
        }
        const int span=hi>=lo?hi-lo+1:0;
        if(y<h*3/4)crown=std::max(crown,span);
        if(y>=h*7/8)stem=std::max(stem,span);
    }
    if(!upper||!lower||crown<16||!stem||stem*2>crown||lowerWood*4<lower)return TownVolumeKind::None;
    if(green*7>=upper)return TownVolumeKind::Leafy;
    if(lowerWood*2>=lower&&upperWood*2>=upper)return TownVolumeKind::Bare;
    return TownVolumeKind::None;
}

inline void EmitVolumeFace(std::vector<TownVolumeFace>& faces,TownVolumePoint a,TownVolumePoint b,
    TownVolumePoint c,TownVolumePoint outward,bool foliage) {
    auto n=VolumeCross(b-a,c-a);
    if(VolumeDot(n,n)<1e-14)return;
    if(VolumeDot(n,outward)<0) { std::swap(b,c);n=n*(-1); }
    // A fixed diffuse direction gives readable facets even with town's
    // identity lighting table; palette selection is performed only at load.
    const double diffuse=VolumeDot(VolumeUnit(n),VolumeUnit({-.65,-.4,.85}));
    const auto shade=uint8_t(std::clamp(int((diffuse+1)*1.99),0,3));
    const auto v=[](TownVolumePoint p){return MeshVertex{{p.x,p.y},p.z,0,0};};
    faces.push_back({{v(a),v(b),v(c)},shade,foliage});
}

// Adaptation of Douglas Pan's generic Tube: transport the previous radial
// frame along a polyline, build successive rings, stitch and cap them.
inline void AppendTownTube(std::vector<TownVolumeFace>& faces,const std::vector<TownVolumePoint>& points,
    const std::vector<double>& radii,int sides) {
    if(points.size()<2||points.size()!=radii.size()||sides<3||sides>8)return;
    std::vector<TownVolumePoint> rings(points.size()*size_t(sides));
    TownVolumePoint previousRight{0,0,0};
    for(size_t i=0;i<points.size();++i) {
        const auto tangent=VolumeUnit(points[std::min(i+1,points.size()-1)]-points[i==0?0:i-1]);
        const auto reference=std::abs(tangent.z)<.9?TownVolumePoint{0,0,1}:TownVolumePoint{1,0,0};
        const auto transported=previousRight-tangent*VolumeDot(previousRight,tangent);
        const auto right=i!=0&&VolumeDot(transported,transported)>1e-6
            ?VolumeUnit(transported):VolumeUnit(VolumeCross(tangent,reference));
        previousRight=right;
        const auto up=VolumeCross(right,tangent);
        for(int side=0;side<sides;++side) {
            const double angle=2*Pi*side/sides;
            rings[i*sides+side]=points[i]+right*(std::cos(angle)*radii[i])+up*(std::sin(angle)*radii[i]);
        }
    }
    for(size_t i=1;i<points.size();++i)for(int side=0;side<sides;++side) {
        const int next=(side+1)%sides;
        const auto a=rings[(i-1)*sides+side],b=rings[(i-1)*sides+next];
        const auto c=rings[i*sides+next],d=rings[i*sides+side];
        const auto outward=(a+b+c+d)*.25-(points[i-1]+points[i])*.5;
        EmitVolumeFace(faces,a,b,c,outward,false);EmitVolumeFace(faces,a,c,d,outward,false);
    }
    for(int side=0;side<sides;++side) {
        const int next=(side+1)%sides;
        EmitVolumeFace(faces,points.front(),rings[side],rings[next],points.front()-points[1],false);
        const size_t last=(points.size()-1)*sides;
        EmitVolumeFace(faces,points.back(),rings[last+side],rings[last+next],points.back()-points[points.size()-2],false);
    }
}

// Original six-point angular canopy; not a copied asset or sprite silhouette.
inline void AppendTownCanopy(std::vector<TownVolumeFace>& faces,TownVolumePoint center,double rx,double rz) {
    const TownVolumePoint top=center+TownVolumePoint{0,0,rz},bottom=center-TownVolumePoint{0,0,rz};
    const std::array<TownVolumePoint,4> ring{{center+TownVolumePoint{rx,0,0},center+TownVolumePoint{0,rx,0},
        center+TownVolumePoint{-rx,0,0},center+TownVolumePoint{0,-rx,0}}};
    for(size_t i=0;i<ring.size();++i) {
        const auto a=ring[i],b=ring[(i+1)%ring.size()];
        EmitVolumeFace(faces,top,a,b,(top+a+b)*(1.0/3)-center,true);
        EmitVolumeFace(faces,bottom,b,a,(bottom+a+b)*(1.0/3)-center,true);
    }
}

inline std::vector<TownVolumeFace> BuildTownVolume(Vec2 anchor,TownVolumeKind kind,double height,double radius,uint32_t seed) {
    std::vector<TownVolumeFace> faces;
    if(kind==TownVolumeKind::None||!std::isfinite(height)||!std::isfinite(radius)
        ||!std::isfinite(anchor.x)||!std::isfinite(anchor.y))return faces;
    height=std::clamp(height,1.8,6.0);radius=std::clamp(radius,.45,1.6);
    faces.reserve(288);
    const double rotation=(seed%360)*Pi/180;
    const auto at=[&](double angle,double distance,double z) {
        return TownVolumePoint{anchor.x+std::cos(angle)*distance,anchor.y+std::sin(angle)*distance,z*height};
    };
    const double trunk=std::min(.2,radius*.23);
    AppendTownTube(faces,{at(rotation,0,0),at(rotation,trunk*.15,.35),
        at(rotation,trunk*.5,.68),at(rotation,trunk,.96)},
        {trunk,trunk*.78,trunk*.5,trunk*.08},6);
    for(int i=0;i<4;++i) {
        const double a=rotation+i*Pi*.5+(i%2?.13:-.13);
        const auto start=at(rotation,trunk*.25,.32+i*.105);
        const auto bend=at(a,radius*.39,.51+i*.10);
        const double ext=kind==TownVolumeKind::Leafy?.55:.83;
        const auto end=at(a,radius*ext,.69+i*.075);
        AppendTownTube(faces,{start,bend,end},{trunk*.54,trunk*.28,trunk*.065},4);
        // Original asymmetric branch forks. No sprite silhouette determines
        // their shape; the same seeded mesh is used from every angle.
        const double turn=(i%2?.54:-.61)+double((seed>>(i*4))&3U)*.08;
        const auto fork=at(a+turn,radius*(kind==TownVolumeKind::Leafy?.58:.76),.67+i*.074);
        const auto tip=at(a+turn*.75,radius*(kind==TownVolumeKind::Leafy?.72:.90),.76+i*.07);
        AppendTownTube(faces,{bend,fork,tip},{trunk*.22,trunk*.13,trunk*.035},3);
        if(kind==TownVolumeKind::Leafy) {
            AppendTownCanopy(faces,end,radius*.36,height*.09);
            AppendTownCanopy(faces,fork,radius*.22,height*.07);
        }
    }
    return faces;
}
inline uint8_t TownVolumeColor(const TownVolumePalette& palette,bool foliage,uint8_t shade) {
    constexpr std::array<std::array<int,3>,4> wood{{{43,31,23},{70,51,36},{99,75,52},{132,104,75}}};
    constexpr std::array<std::array<int,3>,4> leaf{{{25,36,23},{40,53,30},{61,75,39},{90,101,56}}};
    const auto &target=(foliage?leaf:wood)[std::min<unsigned>(shade,3)];
    int best=std::numeric_limits<int>::max();uint8_t index=32;
    // Index zero is transparent; 1..31 can be cycled in town.
    for(unsigned i=32;i<palette.size();++i) {
        const auto &c=palette[i];
        const int dr=int(c[0])-target[0],dg=int(c[1])-target[1],db=int(c[2])-target[2];
        const int error=dr*dr+dg*dg+db*db;
        if(error<best){best=error;index=uint8_t(i);}
    }
    return index;
}

} // namespace devilution::first_person
