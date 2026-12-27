#pragma once

// Original, game-independent numeric recipes. No level IDs, sprite extraction,
// external model loading, or assumptions about a particular scene.
#include "first_person_procedural_props.hpp"
#include <optional>

namespace devilution::first_person {

enum class RecipePrimitive : uint8_t { Box, Wedge, Ring, Cylinder, Extrusion, Heightfield, Billboard, Count };
inline constexpr std::array<const char *,7> GeometryRecipeNames{"BOX","WEDGE","RING","CYLINDER","EXTRUSION","HEIGHTFIELD","BILLBOARD"};
struct GeometryRecipe {
    RecipePrimitive kind=RecipePrimitive::Box;
    double width=2,depth=2,height=1;
    unsigned segments=24;
    double innerRatio=.65;
    // Convex vertical outline (normalized x,z) and grid height samples [0,1].
    std::vector<Vec2> profile{};
    unsigned columns=0,rows=0;
    std::vector<double> samples{};
};
inline bool RecipeFinite(Vec2 p) {return std::isfinite(p.x)&&std::isfinite(p.y);}
inline bool RecipeDimension(double v) {return std::isfinite(v)&&v>=.05&&v<=24;}
inline double RecipeCross(Vec2 a,Vec2 b) {return a.x*b.y-a.y*b.x;}

// The three screen anchors define a visible source plane. This affine map
// inverts an orthographic/dimetric projection only on that plane, not depth.
struct RecipePlaneProjection {
    Vec2 origin{},u{},v{};
    bool Valid() const {
        const auto det=RecipeCross(u,v);
        return RecipeFinite(origin)&&RecipeFinite(u)&&RecipeFinite(v)&&std::isfinite(det)&&std::abs(det)>1e-8;
    }
    Vec2 Project(Vec2 uv) const {return origin+u*uv.x+v*uv.y;}
    std::optional<Vec2> Unproject(Vec2 screen) const {
        if(!Valid()||!RecipeFinite(screen))return {};
        const auto d=screen-origin;const auto det=RecipeCross(u,v);
        const Vec2 uv{RecipeCross(d,v)/det,RecipeCross(u,d)/det};
        return RecipeFinite(uv)?std::optional<Vec2>{uv}:std::nullopt;
    }
};
struct RecipeRectifiedPatch {
    unsigned width=0,height=0;
    std::vector<uint8_t> pixels{},known{};
};
// Nearest indexed sampling preserves source pixels. The coverage mask
// distinguishes transparent/unknown from valid palette index zero.
// For unseen faces use a separate explicit fallback material, never invent
// source data. Input must be a caller-authorized, calibrated image.
inline RecipeRectifiedPatch RectifyRecipePlane(const RecipePlaneProjection &p,
    const std::vector<uint8_t>& pixels,const std::vector<uint8_t>& visible,
    unsigned width,unsigned height,unsigned outWidth,unsigned outHeight)
{
    if(!p.Valid()||!width||!height||width>2048||height>2048||!outWidth||!outHeight||outWidth>512||outHeight>512
        ||pixels.size()!=size_t(width)*height||visible.size()!=pixels.size())return {};
    RecipeRectifiedPatch out{outWidth,outHeight,std::vector<uint8_t>(size_t(outWidth)*outHeight),std::vector<uint8_t>(size_t(outWidth)*outHeight)};
    for(unsigned y=0;y<outHeight;++y)for(unsigned x=0;x<outWidth;++x){
        const auto s=p.Project({(x+.5)/outWidth,(y+.5)/outHeight});
        if(!RecipeFinite(s)||s.x<0||s.y<0||s.x>=width||s.y>=height)continue;
        const auto src=size_t(s.y)*width+size_t(s.x),dst=size_t(y)*outWidth+x;
        if(visible[src]){out.pixels[dst]=pixels[src];out.known[dst]=1;}
    }
    return out;
}

// Synthetic calibration material for the DEV fixture only. Pixel colors are
// supplied by the host palette; no native scene art is read by this generator.
inline std::shared_ptr<const PropSharedMaterials> RecipeCalibrationMaterials(std::array<uint8_t,5> colors,uint8_t contrast)
{
    auto shared=std::make_shared<PropSharedMaterials>();
    const RecipePlaneProjection plane{{8,32},{48,-24},{48,24}};
    std::vector<uint8_t> image(112*64),visible(image.size());
    for(unsigned material=0;material<5;++material){
        std::fill(visible.begin(),visible.end(),0);
        for(unsigned y=0;y<64;++y)for(unsigned x=0;x<112;++x){
            const auto uv=plane.Unproject({x+.5,y+.5});
            if(!uv||uv->x<0||uv->x>=1||uv->y<0||uv->y>=1)continue;
            const size_t id=y*112+x;
            const unsigned u=unsigned(uv->x*8),v=unsigned(uv->y*8);
            image[id]=((u+v)%2)?colors[material]:contrast;visible[id]=1;
        }
        const auto patch=RectifyRecipePlane(plane,image,visible,112,64,128,128);
        for(size_t i=0;i<patch.pixels.size();++i)(*shared)[material][i]=patch.known[i]?patch.pixels[i]:colors[material];
    }
    return shared;
}

inline GeometryRecipe RecipePreset(RecipePrimitive kind) {
    GeometryRecipe r;r.kind=kind;
    switch(kind){
    case RecipePrimitive::Box:r.height=1.5;break;
    case RecipePrimitive::Wedge:r.height=1.2;break;
    case RecipePrimitive::Ring:r.width=r.depth=2.8;r.height=.75;break;
    case RecipePrimitive::Cylinder:r.width=r.depth=1.2;r.height=2;break;
    case RecipePrimitive::Extrusion:r.width=2.8;r.depth=.7;r.height=1.6;r.profile={{0,0},{1,0},{1,.6},{.7,1},{.2,1},{0,.5}};break;
    case RecipePrimitive::Heightfield:r.width=r.depth=3;r.height=.7;r.columns=r.rows=4;r.samples={0,0,.2,0,0,.4,.7,.2,.1,.7,1,.4,0,.2,.5,0};break;
    case RecipePrimitive::Billboard:r.width=1.5;r.height=2;break;
    default:break;
    }
    return r;
}
inline bool RecipeProfileValid(const std::vector<Vec2>& p) {
    if(p.size()<3||p.size()>32)return false;
    for(auto v:p)if(!RecipeFinite(v)||v.x<0||v.x>1||v.y<0||v.y>1)return false;
    double sign=0;
    for(size_t i=0;i<p.size();++i){
        const auto cross=RecipeCross(p[(i+1)%p.size()]-p[i],p[(i+2)%p.size()]-p[(i+1)%p.size()]);
        if(std::abs(cross)<1e-8)return false;
        if(sign&&cross*sign<0)return false;
        sign=cross;
    }
    for(size_t i=0;i<p.size();++i)for(size_t j=0;j<p.size();++j){
        if(j==i||j==(i+1)%p.size())continue;
        if(RecipeCross(p[(i+1)%p.size()]-p[i],p[j]-p[i])*sign<=0)return false;
    }
    return true;
}
inline PropVolume GenerateGeometryRecipe(const GeometryRecipe &r,Vec2 root,
    const std::shared_ptr<const PropSharedMaterials>& materials,double facing=0)
{
    PropVolume out;
    if(!RecipeFinite(root)||std::abs(root.x)>1024||std::abs(root.y)>1024||!materials||!RecipeDimension(r.width)
        ||!RecipeDimension(r.depth)||!RecipeDimension(r.height)||!std::isfinite(facing)
        ||r.kind>=RecipePrimitive::Count)return out;
    out.kind=PropPrimitive::Authored;out.center=root;out.sharedMaterials=materials;
    const auto point=[&](double x,double y,double z){return TownVolumePoint{root.x+x,root.y+y,z};};
    const auto tri=[&](TownVolumePoint a,TownVolumePoint b,TownVolumePoint c,TownVolumePoint normal,uint8_t material,bool nonSolid=false){
        const auto before=out.faces.size();EmitVolumeFace(out.faces,a,b,c,normal,nonSolid);
        if(out.faces.size()==before)return;
        auto& f=out.faces.back();f.shade=material;
        const auto n=VolumeCross(b-a,c-a);
        const bool horizontal=std::abs(n.z)>std::max(std::abs(n.x),std::abs(n.y));
        for(auto& v:f.vertices){
            const auto d=v.position-root;v.u=horizontal||std::abs(n.y)>=std::abs(n.x)?d.x:d.y;
            v.v=horizontal?d.y:-v.height;
        }
    };
    const auto quad=[&](TownVolumePoint a,TownVolumePoint b,TownVolumePoint c,TownVolumePoint d,TownVolumePoint n,uint8_t m,bool ns=false){tri(a,b,c,n,m,ns);tri(a,c,d,n,m,ns);};
    const double x=r.width*.5,y=r.depth*.5,h=r.height;
    if(r.kind==RecipePrimitive::Box||r.kind==RecipePrimitive::Wedge||r.kind==RecipePrimitive::Extrusion){
        std::vector<Vec2> profile=r.kind==RecipePrimitive::Box?std::vector<Vec2>{{0,0},{1,0},{1,1},{0,1}}:
            r.kind==RecipePrimitive::Wedge?std::vector<Vec2>{{0,0},{1,0},{.5,1}}:r.profile;
        if(!RecipeProfileValid(profile))return {};
        const auto at=[&](size_t i,double d){return point((profile[i].x-.5)*r.width,d,profile[i].y*h);};
        const bool ccw=RecipeCross(profile[1]-profile[0],profile[2]-profile[1])>0;
        for(size_t i=1;i+1<profile.size();++i){tri(at(0,-y),at(i,-y),at(i+1,-y),{0,-1,0},0);tri(at(0,y),at(i,y),at(i+1,y),{0,1,0},0);}
        for(size_t i=0;i<profile.size();++i){const auto j=(i+1)%profile.size();const auto d=profile[j]-profile[i];const double s=ccw?1:-1;quad(at(i,-y),at(j,-y),at(j,y),at(i,y),{d.y*s,0,-d.x*s},1);}
    }else if(r.kind==RecipePrimitive::Ring||r.kind==RecipePrimitive::Cylinder){
        if(r.segments<6||r.segments>64||!std::isfinite(r.innerRatio)||r.innerRatio<=0||r.innerRatio>=.9)return {};
        const auto at=[&](unsigned i,double radius,double z){const double a=2*Pi*i/r.segments;return point(x*radius*std::cos(a),y*radius*std::sin(a),z);};
        for(unsigned i=0;i<r.segments;++i){
            const auto j=i+1;const double a=2*Pi*(i+.5)/r.segments;const TownVolumePoint n{std::cos(a)/x,std::sin(a)/y,0};
            quad(at(i,1,0),at(j,1,0),at(j,1,h),at(i,1,h),n,0);
            if(r.kind==RecipePrimitive::Ring){const auto k=r.innerRatio;quad(at(i,k,0),at(j,k,0),at(j,k,h),at(i,k,h),n*(-1),2);quad(at(i,k,h),at(i,1,h),at(j,1,h),at(j,k,h),{0,0,1},1);quad(at(i,k,0),at(i,1,0),at(j,1,0),at(j,k,0),{0,0,-1},1);}
            else{tri(point(0,0,h),at(i,1,h),at(j,1,h),{0,0,1},1);tri(point(0,0,0),at(i,1,0),at(j,1,0),{0,0,-1},1);}
        }
    }else if(r.kind==RecipePrimitive::Heightfield){
        if(r.columns<2||r.rows<2||r.columns>32||r.rows>32||r.samples.size()!=size_t(r.columns)*r.rows)return {};
        for(double s:r.samples)if(!std::isfinite(s)||s<0||s>1)return {};
        const auto at=[&](unsigned i,unsigned j){return point(-x+r.width*i/(r.columns-1),-y+r.depth*j/(r.rows-1),h*r.samples[size_t(j)*r.columns+i]);};
        for(unsigned j=0;j+1<r.rows;++j)for(unsigned i=0;i+1<r.columns;++i)quad(at(i,j),at(i+1,j),at(i+1,j+1),at(i,j+1),{0,0,1},3);
    }else if(r.kind==RecipePrimitive::Billboard){
        const auto right=Right(facing),q=right*x;quad(point(-q.x,-q.y,0),point(q.x,q.y,0),point(q.x,q.y,h),point(-q.x,-q.y,h),{std::cos(facing),std::sin(facing),0},4,true);
        for(auto& f:out.faces)for(auto& v:f.vertices){const auto d=v.position-root;v.u=.001+.998*((d.x*right.x+d.y*right.y)/r.width+.5);v.v=.001+.998*(1-v.height/h);}
    }
    for(const auto& f:out.faces)for(const auto& v:f.vertices)out.radius=std::max(out.radius,std::hypot(v.position.x-root.x,v.position.y-root.y));
    return out.faces.empty()?PropVolume{}:std::move(out);
}
// Generic runtime shell. Dimensions/position are supplied by the active
// ownership classifier; no stored level positions, models, or tile IDs.
inline PropVolume GenerateRuntimeBuildingRecipe(Vec2 center,double width,double depth,double height,
    const std::shared_ptr<const PropSharedMaterials>& materials)
{
    if(!RecipeDimension(width)||!RecipeDimension(depth)||!RecipeDimension(height)||height<.5)return {};
    const double roof=std::min(height*.36,std::min(width,depth)*.45), wall=height-roof;
    GeometryRecipe box;box.width=width;box.depth=depth;box.height=wall;
    auto mesh=GenerateGeometryRecipe(box,center,materials);
    if(mesh.faces.empty())return {};
    GeometryRecipe ridge;ridge.kind=RecipePrimitive::Wedge;ridge.width=std::min(width,depth);
    ridge.depth=std::max(width,depth);ridge.height=roof;
    auto top=GenerateGeometryRecipe(ridge,center,materials);
    if(top.faces.empty())return {};
    for(auto& f:top.faces) {
        f.shade=3;
        for(auto& v:f.vertices) {
            if(width>depth){const auto d=v.position-center;v.position=center+Vec2{-d.y,d.x};}
            v.height+=wall;
        }
        mesh.faces.push_back(f);
    }
    mesh.radius=std::hypot(width,depth)*.5;
    return mesh;
}
// Change the generic mathematical proxy, not the native source ownership.
// Keep vegetation and authored user models unchanged, and preserve footprint.
inline PropVolume GenerateRuntimePropRecipe(const PropVolume& old,
    const std::shared_ptr<const PropSharedMaterials>& materials)
{
    if(old.kind!=PropPrimitive::Linear&&old.kind!=PropPrimitive::Post&&
       old.kind!=PropPrimitive::Block&&old.kind!=PropPrimitive::Rock)return {};
    double x0=1e9,y0=1e9,x1=-1e9,y1=-1e9,z=0;
    for(const auto& f:old.faces)for(const auto& v:f.vertices) {
        x0=std::min(x0,v.position.x);x1=std::max(x1,v.position.x);
        y0=std::min(y0,v.position.y);y1=std::max(y1,v.position.y);z=std::max(z,v.height);
    }
    GeometryRecipe r;r.width=x1-x0;r.depth=y1-y0;r.height=z;
    r.kind=old.kind==PropPrimitive::Post||old.kind==PropPrimitive::Rock?RecipePrimitive::Cylinder:RecipePrimitive::Box;
    r.segments=old.kind==PropPrimitive::Rock?10:16;
    auto mesh=GenerateGeometryRecipe(r,{(x0+x1)*.5,(y0+y1)*.5},materials);
    if(mesh.faces.empty())return {};
    mesh.kind=old.kind;
    return mesh;
}

}
