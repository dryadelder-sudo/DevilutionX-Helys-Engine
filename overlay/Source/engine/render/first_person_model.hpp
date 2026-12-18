#pragma once

// Renderer-neutral model builder. Owns geometry, while material views refer to
// immutable level-lifetime storage. CPU and Vulkan consume the same triangles.
#include "first_person_world.hpp"
#include "first_person_town_volume.hpp"
#include "first_person_retro_material.hpp"

namespace devilution::first_person {

enum class TownPropLayout : uint8_t { Billboard, RootedCross, LinearX, LinearY, CompactCross };

// Classify the actual native 2x2 SOL footprint plus alpha silhouette.
// No assertion that a particular piece is a tree, fence or gravestone:
// unconfirmed and compound artwork stays on the native fallback.
inline TownPropLayout ChooseTownPropLayout(unsigned mask,int width,int height,int crown,int stem)
{
    if(width<8||height<8)return TownPropLayout::Billboard;
    if(mask&&height>=64&&crown>=16&&stem>0&&stem*2<=crown&&height>=width/2)
        return TownPropLayout::RootedCross;
    if(height>=12&&height<=64&&width>=height*2) {
        if(mask==3||mask==12)return TownPropLayout::LinearX;
        if(mask==5||mask==10)return TownPropLayout::LinearY;
    }
    if(mask&&(mask&(mask-1))==0&&height>=12&&height<=48&&width>=12&&width<=height*3)
        return TownPropLayout::CompactCross;
    return TownPropLayout::Billboard;
}

struct GeneratedModel {
    Vec2 center {0,0};
    double radius=0;
    std::vector<WorldTriangle> triangles {};
    bool AddTriangle(std::array<MeshVertex,3> v,IndexedMaterialView material) {
        if(!material.pixels||material.width<=0||material.height<=0||triangles.size()>=4096)return false;
        for(const auto &p:v)if(!std::isfinite(p.position.x)||!std::isfinite(p.position.y)
            ||!std::isfinite(p.height)||!std::isfinite(p.u)||!std::isfinite(p.v))return false;
        const auto p=[](MeshVertex a){return TownVolumePoint{a.position.x,a.position.y,a.height};};
        const auto n=VolumeCross(p(v[1])-p(v[0]),p(v[2])-p(v[0]));
        if(VolumeDot(n,n)<1e-14)return false;
        for(const auto &a:v)radius=std::max(radius,std::hypot(a.position.x-center.x,a.position.y-center.y));
        triangles.push_back({v,material});
        return true;
    }
    void AddQuad(const std::array<MeshVertex,4>& v,IndexedMaterialView material) {
        AddTriangle({v[0],v[1],v[2]},material);
        AddTriangle({v[0],v[2],v[3]},material);
    }
    bool Visible(Projection p,double planeScale,double farClip)const {
        return !triangles.empty()&&p.depth+radius>=.04&&p.depth-radius<=farClip
            &&std::abs(p.lateral)<=std::max(0.0,p.depth)*planeScale+radius*(1+planeScale);
    }
};

inline void AddModelBox(GeneratedModel &model,Vec2 lo,Vec2 hi,double bottom,double top,IndexedMaterialView material,
    double repeatX=1,double repeatY=1,bool bottomCap=true) {
    if(!(hi.x>lo.x&&hi.y>lo.y&&top>bottom&&repeatX>0&&repeatY>0))return;
    const std::array<Vec2,4> c{{lo,{hi.x,lo.y},hi,{lo.x,hi.y}}};
    for(size_t i=0;i<c.size();++i) {
        const auto a=c[i],b=c[(i+1)%c.size()];
        const double u=std::hypot(b.x-a.x,b.y-a.y)/repeatX,v=(top-bottom)/repeatY;
        model.AddQuad({MeshVertex{a,bottom,0,v},MeshVertex{b,bottom,u,v},
            MeshVertex{b,top,u,0},MeshVertex{a,top,0,0}},material);
    }
    const double u=(hi.x-lo.x)/repeatX,v=(hi.y-lo.y)/repeatY;
    model.AddQuad({MeshVertex{c[0],top,0,0},MeshVertex{c[1],top,u,0},
        MeshVertex{c[2],top,u,v},MeshVertex{c[3],top,0,v}},material);
    if(bottomCap)model.AddQuad({MeshVertex{c[3],bottom,0,v},MeshVertex{c[2],bottom,u,v},
        MeshVertex{c[1],bottom,u,0},MeshVertex{c[0],bottom,0,0}},material);
}

enum class ModelFinish : uint8_t { Stone, Timber, Straw, Slate, Trim, Door, Window, Glass, Count };
using ModelTexture=std::array<uint8_t,128*128>;
using ModelTextures=std::array<ModelTexture,size_t(ModelFinish::Count)>;

inline uint8_t ModelPaletteColor(const TownVolumePalette &palette,int r,int g,int b) {
    int best=std::numeric_limits<int>::max();uint8_t index=32;
    for(unsigned i=32;i<palette.size();++i) {
        const auto &c=palette[i];
        const int dr=int(c[0])-r,dg=int(c[1])-g,db=int(c[2])-b,d=dr*dr+dg*dg+db*db;
        if(d<best){best=d;index=uint8_t(i);}
    }
    return index;
}

// Independently authored repeatable textures: physical material categories,
// not atlas crops or reconstructed existing artwork. Quantize once at load.
inline ModelTextures MakeModelTextures(const TownVolumePalette &palette) {
    constexpr std::array<std::array<int,3>,size_t(ModelFinish::Count)> base{{
        {{89,85,78}},{{99,69,43}},{{120,99,53}},{{64,69,76}},
        {{75,49,32}},{{82,53,32}},{{68,67,61}},{{54,78,88}}
    }};
    constexpr std::array<double,6> shade{{.46,.65,.82,1.,1.16,1.35}};
    std::array<std::array<uint8_t,6>,base.size()> tones{};
    for(size_t k=0;k<base.size();++k)for(size_t l=0;l<shade.size();++l)
        tones[k][l]=ModelPaletteColor(palette,int(base[k][0]*shade[l]),int(base[k][1]*shade[l]),int(base[k][2]*shade[l]));
    const uint8_t iron=ModelPaletteColor(palette,56,57,55);
    const uint8_t glow=ModelPaletteColor(palette,110,101,64);
    ModelTextures result{};
    for(size_t k=0;k<result.size();++k)for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x) {
        const auto kind=ModelFinish(k);
        const auto grain=RetroMaterialHash(x/2,y/2,unsigned(k)+101);
        unsigned l=2+grain%3;
        uint8_t special=0;
        if(kind==ModelFinish::Stone||kind==ModelFinish::Slate) {
            const unsigned h=kind==ModelFinish::Stone?16:16,w=kind==ModelFinish::Stone?32:16;
            const unsigned row=y/h,sx=(x+(row%2)*w/2)%128,px=sx%w,py=y%h;
            const auto block=RetroMaterialHash(sx/w,row,unsigned(k)+42);
            l=2+(block%3);
            if(px==0||py==0)l=0;
            else if(px==1||py==1)l=5;
            else if(px==w-1||py==h-1)l=1;
            else if(grain%7==0)l=l>1?l-1:l;
        } else if(kind==ModelFinish::Timber||kind==ModelFinish::Trim||kind==ModelFinish::Door) {
            const unsigned w=kind==ModelFinish::Trim?32:16,px=x%w;
            const auto plank=RetroMaterialHash(x/w,0,unsigned(k)+17);
            l=2+plank%3;
            if(px==0)l=0;else if(px==1)l=5;else if(px==w-1)l=1;
            else if((RetroMaterialHash(x,y/8,9)&7U)==0)l=1;
            if(kind==ModelFinish::Door&&((y>=23&&y<29)||(y>=99&&y<105)))special=iron;
            if(kind==ModelFinish::Door&&(x>=102&&x<108)&&(y>=58&&y<66))special=glow;
        } else if(kind==ModelFinish::Straw) {
            const unsigned row=y/16,px=(x+(row%2)*5)%128,py=y%16;
            l=2+RetroMaterialHash(px/3,row,59)%3;
            if(py<2)l=1;else if((px%7==0)&&py>4)l=5;else if(grain%6==0)l=2;
        } else {
            // Original pane patterns; the surrounding frame is a separate
            // finish. No native icon or decorative glass layout is copied.
            const bool frame=x<10||x>=118||y<10||y>=118||std::abs(int(x)-64)<3||std::abs(int(y)-64)<3;
            if(frame)special=tones[size_t(ModelFinish::Trim)][1];
            else if(kind==ModelFinish::Glass)l=2+((x/16+y/16)%3);
            else { l=grain%5==0?3:1; if(x<24&&y<40)l=4; }
        }
        result[k][y*128+x]=special?special:tones[k][l];
    }
    return result;
}

enum class SceneryFinish { Unknown, Stone, Timber };
inline SceneryFinish ClassifySceneryFinish(const uint8_t *pixels,int w,int h,const TownVolumePalette& palette) {
    if(!pixels||w<8||h<8||w>1024||h>1024)return SceneryFinish::Unknown;
    int count=0,stone=0,wood=0;
    for(int i=0;i<w*h;++i)if(pixels[i]) {
        ++count;const auto &c=palette[pixels[i]];
        const int r=c[0],g=c[1],b=c[2];
        const int lo=std::min({r,g,b}),hi=std::max({r,g,b});
        stone+=lo>=28&&hi<=185&&hi-lo<=20;
        wood+=r>=g+5&&g>=b+4&&r>=30&&r<190;
    }
    if(!count)return SceneryFinish::Unknown;
    if(stone*5>=count*3)return SceneryFinish::Stone;
    if(wood*5>=count*3)return SceneryFinish::Timber;
    return SceneryFinish::Unknown;
}

// Generic angular rock: independent 8-sided volume with two irregular rings.
// The silhouette of any input image is not copied.
inline GeneratedModel BuildRockModel(Vec2 center,double width,double height,uint32_t seed,IndexedMaterialView mat) {
    GeneratedModel model{center};
    if(!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0)return model;
    const double rx=std::clamp(width*.5,.13,.8),rz=std::clamp(height,.18,1.15);
    const double a0=(seed%360)*Pi/180;
    std::array<MeshVertex,8> lower{},upper{};
    for(unsigned i=0;i<8;++i) {
        const double a=a0+i*Pi/4,jitter=.82+(RetroMaterialHash(i,seed,77)%17)*.01;
        const Vec2 axis{std::cos(a),std::sin(a)};
        lower[i]={center+axis*(rx*jitter),0,double(i)/4,1};
        upper[i]={center+axis*(rx*.68*jitter),rz*(.66+(i%3)*.07),double(i)/4,.24};
    }
    const MeshVertex top{center,rz,.5,.5},bottom{center,0,.5,.5};
    for(unsigned i=0;i<8;++i) {
        const unsigned n=(i+1)%8;
        auto b=lower[n],c=upper[n];b.u=c.u=double(i+1)/4;
        model.AddQuad({lower[i],b,c,upper[i]},mat);
        model.AddTriangle({upper[i],c,top},mat);
        model.AddTriangle({b,lower[i],bottom},mat);
    }
    return model;
}

inline GeneratedModel BuildLinearModel(Vec2 center,TownPropLayout layout,double width,double height,
        SceneryFinish finish,IndexedMaterialView mat) {
    GeneratedModel model{center};
    if((layout!=TownPropLayout::LinearX&&layout!=TownPropLayout::LinearY)
        ||finish==SceneryFinish::Unknown||!std::isfinite(width)||!std::isfinite(height)||width<=0||height<=0)return model;
    const double half=std::clamp(width*.5,.25,1.5),z=std::clamp(height,.20,1.4);
    const bool x=layout==TownPropLayout::LinearX;
    const auto box=[&](double l,double r,double thick,double low,double high) {
        const Vec2 a=x?Vec2{center.x+l,center.y-thick}:Vec2{center.x-thick,center.y+l};
        const Vec2 b=x?Vec2{center.x+r,center.y+thick}:Vec2{center.x+thick,center.y+r};
        AddModelBox(model,a,b,low,high,mat,1.0,1.0);
    };
    if(finish==SceneryFinish::Stone) {
        box(-half,half,.14,0,z*.86);
        box(-half,half,.18,z*.86,z);
    } else {
        const double t=std::min(.09,half*.15);
        for(double p:{-half+t,half-t})box(p-t,p+t,.10,0,z);
        box(-half+t,half-t,.048,z*.30,z*.44);
        box(-half+t,half-t,.048,z*.72,z*.86);
    }
    return model;
}

} // namespace devilution::first_person
