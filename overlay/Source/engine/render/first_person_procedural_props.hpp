#pragma once

// Generic scenery primitives. No location, game-piece ID, hand-authored
// building or map-specific stencil. Only the already-loaded native pixels
// and SOL footprint are examined. Unknown or mixed candidates remain native.
#include "first_person_world.hpp"
#include "first_person_douglas_kernels.hpp" // licensed generic geometry kernels
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <memory>

namespace devilution::first_person {

enum class PropPrimitive : uint8_t { Native, Tree, Rock, Linear, Post, Block, Authored, Count };

struct PropCandidate {
    const uint8_t *pixels;
    int width, height;
    unsigned solidMask; // bit dx*2+dy (town 2x2; dungeon 1x1)
    bool adjacentSolid; // do not replace portions of larger structures
    bool dynamicOrSpecial; // native interaction/animation owns this art
    bool town;
    double elevation;
    bool artAnchor = false; // isolated non-solid town contributor; trees only
};

struct PropPlan {
    PropPrimitive kind = PropPrimitive::Native;
    bool alongX = false;
    bool foliage = false;
};

inline int PropPopcount(unsigned mask)
{
    int n = 0;
    for (; mask; mask >>= 1) n += mask & 1;
    return n;
}

// Ownership is defined by the cells actually contributing above-ground art,
// never by the alignment of the native fallback renderer or by SOL alone.
// A structural/dynamic veto applies to the whole component; never split a
// large component into smaller candidates to evade the veto.
struct PropOwnershipCell {
    bool contributes = false;
    bool solid = false;
    bool special = false;
    bool structural = false;
    unsigned semantic=0,token=0; // read-only native identity, not geometry
};
struct PropOwnership {
    std::vector<size_t> cells;
    int minX=0,minY=0,maxX=0,maxY=0;
    bool special=false,structural=false;
    unsigned solidMask=0,semantic=0;
    bool Bounded() const { return maxX-minX<2 && maxY-minY<2 && cells.size()<=4; }
    bool ArtAnchor() const { return cells.size()==1 && solidMask==0; }
};
inline std::vector<PropOwnership> FindPropOwnership(const std::vector<PropOwnershipCell> &grid,int width,int height,bool identified=false)
{
    std::vector<PropOwnership> out;
    if(width<=0 || height<=0 || size_t(width)*size_t(height)!=grid.size()) return out;
    std::vector<uint8_t> seen(grid.size());
    const auto index=[height](int x,int y){return size_t(x)*height+y;};
    constexpr std::array<std::array<int,2>,4> offsets{{{{1,0}},{{-1,0}},{{0,1}},{{0,-1}}}};
    for(int x=0;x<width;++x) for(int y=0;y<height;++y) {
        const auto start=index(x,y);
        if(seen[start] || (identified?grid[start].semantic==0:!grid[start].contributes)) continue;
        PropOwnership comp;
        comp.minX=comp.maxX=x;comp.minY=comp.maxY=y;
        if(identified)comp.semantic=grid[start].semantic;
        comp.cells.push_back(start);seen[start]=1;
        for(size_t i=0;i<comp.cells.size();++i) {
            const auto idx=comp.cells[i];const auto &cell=grid[idx];
            const int cx=int(idx/height),cy=int(idx%height);
            comp.minX=std::min(comp.minX,cx);comp.maxX=std::max(comp.maxX,cx);
            comp.minY=std::min(comp.minY,cy);comp.maxY=std::max(comp.maxY,cy);
            comp.special|=cell.special;comp.structural|=cell.structural;
            for(const auto &d:offsets) {
                const int nx=cx+d[0],ny=cy+d[1];
                if(nx<0||ny<0||nx>=width||ny>=height)continue;
                const auto neighborIndex=index(nx,ny);
                // A verified structural neighbor remains a veto, but an
                // artless collision flag is not an art-ownership edge.
                if(!identified)comp.structural|=grid[neighborIndex].structural;
                const bool belongs=identified?grid[neighborIndex].semantic==comp.semantic:grid[neighborIndex].contributes;
                if(belongs&&!seen[neighborIndex]) {
                    seen[neighborIndex]=1;comp.cells.push_back(neighborIndex);
                }
            }
        }
        if(comp.Bounded()) for(auto idx:comp.cells) if(grid[idx].solid) {
            const int dx=int(idx/height)-comp.minX,dy=int(idx%height)-comp.minY;
            comp.solidMask|=1U<<(dx*2+dy);
        }
        out.push_back(std::move(comp));
    }
    return out;
}

// Keep structural ownership and oversized groups separate for diagnosis.
enum class PropOwnershipGate : uint8_t { Eligible, Special, Structural, Oversized, NoAnchor };
inline PropOwnershipGate EvaluatePropOwnership(const PropOwnership &component, bool town)
{
    if (component.special) return PropOwnershipGate::Special;
    if (component.structural) return PropOwnershipGate::Structural;
    if (!component.Bounded()) return PropOwnershipGate::Oversized;
    if (!component.solidMask && !(town && component.ArtAnchor())) return PropOwnershipGate::NoAnchor;
    return PropOwnershipGate::Eligible;
}

inline double PropAnchorElevation(Vec2 root,int minX,int minY,int bottomPixel)
{
    return (240+16*(root.x-minX-.5+root.y-minY-.5)-bottomPixel)/32.;
}

// First failing shape rule, intentionally independent of the mesh generator.
enum class PropShapeReason : uint8_t { Accepted, InputOrBounds, Grounding, Ownership, SparseOrUngrounded, UnsupportedProfile, Count };

inline PropPlan PlanProceduralProp(const PropCandidate &a, PropShapeReason *reason = nullptr)
{
    const auto reject = [reason](PropShapeReason why) -> PropPlan {
        if (reason) *reason = why;
        return {};
    };
    if (reason) *reason = PropShapeReason::Accepted;
    if (!a.pixels || a.width < 12 || a.height < 12 || a.width > 128 || a.height > 288)
        return reject(PropShapeReason::InputOrBounds);
    if (!std::isfinite(a.elevation) || a.elevation < -.75 || a.elevation > .75)
        return reject(PropShapeReason::Grounding);
    if (a.adjacentSolid || a.dynamicOrSpecial || a.solidMask > 15
        || (a.solidMask == 0 && (!a.town || !a.artAnchor)))
        return reject(PropShapeReason::Ownership);
    const int n = PropPopcount(a.solidMask);
    // Count support and opacity, not RGB: the native town palette is often
    // dark, and a guessed green/brown threshold rejected every real tree.
    int opaque = 0, upperOpaque = 0, lowerRows = 0, upperRows = 0;
    int crown = 0, stem = 0, denseRows = 0;
    for (int y = 0; y < a.height; ++y) {
        int lo = a.width, hi = -1, rowOpaque = 0;
        for (int x = 0; x < a.width; ++x) {
            if (a.pixels[y*a.width+x] == 0) continue;
            lo = std::min(lo, x); hi = std::max(hi, x);
            ++opaque; ++rowOpaque;
            if (y < a.height * 3 / 4) ++upperOpaque;
        }
        if (hi < lo) continue;
        const int span = hi-lo+1;
        // A broad, nearly filled row is evidence for a generic prism, not semantic identity.
        if (span*4>=a.width*3 && rowOpaque*5>=span*4) ++denseRows;
        if (y < a.height * 3 / 4) { crown=std::max(crown,span); ++upperRows; }
        if (y >= a.height * 7 / 8) { stem=std::max(stem,span); ++lowerRows; }
    }
    const double fill = double(opaque)/(a.width*a.height);
    if (!stem || lowerRows < 2 || upperRows < 3 || fill < .035) return reject(PropShapeReason::SparseOrUngrounded);
    const bool paired = a.solidMask==3 || a.solidMask==12 || a.solidMask==5 || a.solidMask==10;
    if (a.town && (n==1 || paired || (n==0 && a.artAnchor)) && a.height>=64 && a.height>=a.width/2
        && crown>=22 && stem*2<=crown && fill<.66) {
        // This is a general rooted-shape hypothesis, not a game asset ID.
        const bool leafy = double(upperOpaque)/(a.width * std::max(1,a.height*3/4)) > .24;
        return {PropPrimitive::Tree,false,leafy};
    }
    if (a.town && paired && a.height<=58 && a.width >= a.height*2 && fill>.18)
        return {PropPrimitive::Linear,a.solidMask==5 || a.solidMask==10,false};
    // A compact isolated solid obstacle can be represented by a rounded
    // angular hull. Native dynamic objects, graves with thin silhouettes,
    // doors and any neighboring walls are deliberately not eligible.
    if (n==1 && a.height<=48 && a.width>=18 && a.width<=a.height*3
        && a.width*2>=a.height && fill>.36 && stem*3>=crown)
        return {PropPrimitive::Rock,false,false};
    // Additional generic static primitives are strictly additive: previous
    // selections above keep their original family. No interactive entities,
    // structural groups, art-only roots, or multi-cell solids are eligible.
    const bool dense = n==1 && fill>=.72 && denseRows*5>=a.height*4
        && stem*4>=crown*3;
    if (dense && a.width>=12 && a.width<=30 && a.height>=49 && a.height<=100
        && a.height>=a.width*2)
        return {PropPrimitive::Post,false,false};
    if (dense && a.width>=26 && a.width<=64 && a.height>=49 && a.height<=78
        && a.width*3>=a.height*2 && a.width*2<=a.height*3)
        return {PropPrimitive::Block,false,false};
    return reject(PropShapeReason::UnsupportedProfile);
}

// Use a dense existing 8x8 native index patch as the material. The only
// filled holes use an observed opaque index from the same region; no new
// palette, synthetic paint or external artwork. If no stable patch exists
// the whole candidate remains on the original billboard path.
using PropNativePatch = std::array<uint8_t,64>;
inline bool SamplePropPatch(const PropCandidate &a,int y0,int y1,PropNativePatch &out)
{
    y0=std::clamp(y0,0,a.height); y1=std::clamp(y1,y0,a.height);
    if (a.width<8 || y1-y0<8) return false;
    int bx=0,by=y0,best=0;
    for (int y=y0; y+8<=y1; y+=3)
        for (int x=0; x+8<=a.width; x+=3) {
            int n=0;
            for(int j=0;j<8;++j) for(int i=0;i<8;++i) {
                const uint8_t p=a.pixels[(y+j)*a.width+x+i];
                n+=p>=32; // exclude transparent and cycling town indices
            }
            if(n>best) { best=n; bx=x; by=y; }
        }
    if (best<24) return false;
    std::array<unsigned,256> histogram{};
    for(int j=0;j<8;++j) for(int i=0;i<8;++i) {
        const auto p=a.pixels[(by+j)*a.width+bx+i];
        if(p>=32) ++histogram[p];
    }
    const auto index=uint8_t(std::max_element(histogram.begin()+32,histogram.end())-histogram.begin());
    for(int j=0;j<8;++j)for(int i=0;i<8;++i) {
        const auto p=a.pixels[(by+j)*a.width+bx+i];
        out[j*8+i]=p>=32?p:index;
    }
    return true;
}

// Full generated indexed material; empty means the prior small native patch
// still owns the surface. The shared scene renderer borrows immutable bytes.
struct PropMaterialAtlas {
    int width=0,height=0;
    std::vector<uint8_t> pixels;
    bool Valid() const { return width>0&&height>0&&pixels.size()==size_t(width)*height; }
};
using PropTextureTable=std::vector<PropMaterialAtlas>;
using PropSharedMaterials=std::array<std::array<uint8_t,128*128>,5>;
struct PropVolume {
    PropPrimitive kind = PropPrimitive::Native;
    Vec2 center {0,0};
    double radius=0;
    std::array<PropNativePatch,2> patches{};
    std::vector<TownVolumeFace> faces{};
    PropMaterialAtlas material{};
    std::shared_ptr<const PropSharedMaterials> sharedMaterials{};
    int architectureModel=-1;
    double architectureYaw=0,architectureZ=0;
    std::array<double,3> architectureScale{1,1,1};
    std::shared_ptr<const PropTextureTable> meshTextures{};
    bool directWorld=false;
    bool townLampAnchor=false;
    std::vector<SourceLamp> townLampProbes;
    IndexedMaterialView MaterialForFace(const TownVolumeFace &face,int light) const
    {
        if(meshTextures&&face.texture<meshTextures->size()) {
            const size_t slot=size_t(face.texture)+(face.bakedLightRows?size_t(std::clamp(light,0,int(face.bakedLightRows)-1)):0);
            if(slot<meshTextures->size()) {
                const auto &texture=(*meshTextures)[slot];
                if(texture.Valid())return {texture.pixels.data(),texture.width,texture.height,face.bakedLightRows?0:light,face.kayoFiltered};
            }
        }
        if(sharedMaterials && face.shade<sharedMaterials->size())return {(*sharedMaterials)[face.shade].data(),128,128,light};
        if(material.Valid())return {material.pixels.data(),material.width,material.height,light};
        return {patches[face.foliage?1:0].data(),8,8,light};
    }
    IndexedMaterialView LiveMaterialForFace(const TownVolumeFace &face,int fallback,const SourceLightField* field) const
    {
        if(!field||!field->Valid())return MaterialForFace(face,fallback);
        auto view=MaterialForFace(face,0);
        view.light=face.lightBias;
        view.sourceLight=field;
        view.sourceLiquid=face.sourceLiquid;view.sourceShore=face.sourceShore;
        if(meshTextures&&face.bakedLightRows&&face.bakedLightRows<=view.sourceRows.size()
            &&size_t(face.texture)+face.bakedLightRows<=meshTextures->size()) {
            bool valid=true;
            for(unsigned i=0;i<face.bakedLightRows;++i) {
                const auto& row=(*meshTextures)[size_t(face.texture)+i];
                if(!row.Valid()||row.width!=view.width||row.height!=view.height){valid=false;break;}
                view.sourceRows[i]=row.pixels.data();
            }
            if(valid)view.sourceRowCount=face.bakedLightRows;
        }
        return view;
    }
    bool Visible(Projection projection,double planeScale,double farClip) const
    {
        return !faces.empty() && projection.depth+radius>=.04 && projection.depth-radius<=farClip
            && std::abs(projection.lateral)<=std::max(0.0,projection.depth)*planeScale+radius*(1+planeScale);
    }
};

// A room probe and light spilling through actual geometric openings.
// This deliberately does not pretend that opaque textured panels are glass.
// A producer with explicit window/room metadata can replace these probes.
inline void BuildTownLampProbes(PropVolume& mesh)
{
    mesh.townLampProbes.clear();
    if(!mesh.townLampAnchor||mesh.faces.empty())return;
    TownVolumePoint lo{1e6,1e6,1e6},hi{-1e6,-1e6,-1e6};
    for(const auto& f:mesh.faces)for(const auto& v:f.vertices) {
        lo={std::min(lo.x,v.position.x),std::min(lo.y,v.position.y),std::min(lo.z,v.height)};
        hi={std::max(hi.x,v.position.x),std::max(hi.y,v.position.y),std::max(hi.z,v.height)};
    }
    const auto size=hi-lo;
    if(size.x<.5||size.y<.5||size.z<.5)return;
    const TownVolumePoint center{(lo.x+hi.x)*.5,(lo.y+hi.y)*.5,lo.z+std::min(1.45,size.z*.45)};
    // Geometry is immutable at admission; cache a coarse spherical distance
    // mask once per light. No per-fragment triangle traversal.
    const auto nearest=[&](TownVolumePoint from,TownVolumePoint ray,double limit) {
        double closest=limit;
        for(const auto& f:mesh.faces) {
            const auto v=[](const MeshVertex& p){return TownVolumePoint{p.position.x,p.position.y,p.height};};
            const auto a=v(f.vertices[0]),b=v(f.vertices[1]),c=v(f.vertices[2]);
            const auto e1=b-a,e2=c-a,h=VolumeCross(ray,e2);
            const double det=VolumeDot(e1,h);
            if(std::abs(det)<1e-10)continue;
            const auto d=from-a,q=VolumeCross(d,e1);
            const double u=VolumeDot(d,h)/det,w=VolumeDot(ray,q)/det,t=VolumeDot(e2,q)/det;
            if(u>=0&&w>=0&&u+w<=1&&t>.001&&t<closest)closest=t;
        }
        return closest;
    };
    const auto lamp=[&](TownVolumePoint p,float power,float reach,float nx=0,float ny=0) {
        SourceLamp source{float(p.x),float(p.y),float(p.z),power,reach};
        source.normalX=nx;source.normalY=ny;source.visibilityReady=true;
        for(size_t e=0;e<SourceLampElevation;++e) {
            const double z=-Pi*.5+Pi*e/(SourceLampElevation-1);
            for(size_t a=0;a<SourceLampAzimuth;++a) {
                const double angle=2*Pi*a/SourceLampAzimuth;
                const TownVolumePoint ray{std::cos(z)*std::cos(angle),std::cos(z)*std::sin(angle),std::sin(z)};
                source.visibility[e*SourceLampAzimuth+a]=float(nearest(p,ray,reach));
            }
        }
        mesh.townLampProbes.push_back(std::move(source));
    };
    lamp(center,3.8f,float(std::clamp(std::min(size.x,size.y)*.55,1.3,4.0)));
    const auto open=[&](TownVolumePoint from,TownVolumePoint to) {
        const auto delta=to-from;
        const double distance=std::sqrt(VolumeDot(delta,delta));
        if(distance<.001)return false;
        const TownVolumePoint ray{delta.x/distance,delta.y/distance,delta.z/distance};
        return nearest(from,ray,distance)>=distance-.005;
    };
    for(int axis:{0,1})for(int sign:{-1,1}) {
        // Find an actual unobstructed aperture at several plausible heights.
        // Leave opaque geometry opaque (no guessed emissive glass).
        bool found=false;
        for(double h:{.45,.32,.60}) {
            if(found)break;
            for(double offset:{0.,-.23,.23,-.38,.38}) {
                TownVolumePoint start=center,end=center;
                start.z=end.z=lo.z+std::min(2.4,size.z*h);
                if(axis==0) {start.y+=size.y*offset;end.y=start.y;end.x=sign<0?lo.x-.1:hi.x+.1;}
                else {start.x+=size.x*offset;end.x=start.x;end.y=sign<0?lo.y-.1:hi.y+.1;}
                if(open(start,end)){lamp(end,2.4f,2.8f,axis==0?float(sign):0.f,axis==1?float(sign):0.f);found=true;break;}
            }
        }
    }
}

inline uint32_t PropMix(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU;
    return x ^ (x >> 16);
}

// Adapt licensed generic kernels to existing original candidate families.
inline void PropRock(std::vector<TownVolumeFace> &faces, Vec2 root,double r,double h,uint32_t seed)
{
    AppendDouglasRock(faces,root,r,r*.86,h,seed);
}
inline void PropLinear(std::vector<TownVolumeFace> &faces, Vec2 root,bool alongX,double h)
{
    const double rx=alongX?.93:.22,ry=alongX?.22:.93;
    AppendDouglasRectUnion(faces,root,{{-rx,-ry,rx,ry}},h);
}
inline void PropPost(std::vector<TownVolumeFace> &faces, Vec2 root,double r,double h)
{
    const double bevel=std::min(h*.12,r*.28);
    AppendDouglasLathe(faces,root,{{0,r*.82},{bevel,r},{h-bevel,r},{h,r*.82}},8);
}
inline void PropBlock(std::vector<TownVolumeFace> &faces, Vec2 root,double r,double h)
{
    const double b=std::min(h*.12,r*.28);
    AppendDouglasExtrusion(faces,root,{{-r+b,0},{r-b,0},{r,b},{r,h-b},{r-b,h},{-r+b,h},{-r,h-b},{-r,b}},r);
}

// New original seeded branching pattern, solely using the existing licensed
// generic tube/canopy primitives. Dimensions are loose physical bounds, not
// a reconstruction of a particular native tree silhouette.
inline void PropTree(std::vector<TownVolumeFace> &faces, Vec2 root,double h,double r,bool foliage,uint32_t seed)
{
    const double a0=(PropMix(seed)%360)*Pi/180;
    const auto at=[&](double a,double d,double z){return TownVolumePoint{root.x+std::cos(a)*d,root.y+std::sin(a)*d,h*z};};
    const double t=std::min(.15,r*.2);
    AppendTownTube(faces,{at(a0,0,0),at(a0,t*.3,.31),at(a0,t*.55,.66),at(a0,t*.45,.94)},
        {t,t*.78,t*.48,t*.08},6);
    for(unsigned i=0;i<5;++i) {
        const double a=a0+i*2.399963+(PropMix(seed+i)%17)*.025;
        const double z=.30+i*.085;
        const auto start=at(a0,t*.3,z),bend=at(a,r*.42,z+.21);
        const auto tip=at(a,r*(.66+(PropMix(seed+i+13)%17)*.01),z+.34);
        AppendTownTube(faces,{start,bend,tip},{t*.5,t*.26,t*.035},4);
        const double fork=a+(i%2?.63:-.48);
        AppendTownTube(faces,{bend,at(fork,r*.72,z+.27),at(fork,r*.88,z+.39)},{t*.23,t*.11,t*.025},3);
        if(foliage) AppendDouglasEllipsoid(faces,tip,{r*.23,r*.23,h*.09},6,2,true);
    }
}

inline PropVolume GeneratePropVolume(const PropCandidate &a,Vec2 root,uint32_t seed)
{
    PropVolume out;
    const auto plan=PlanProceduralProp(a);
    if(plan.kind==PropPrimitive::Native || !std::isfinite(root.x) || !std::isfinite(root.y))return out;
    out.center=root;
    // Prefer separately observed trunk/leaf art; failure to acquire either
    // usable material leaves the native billboard unaltered.
    if (plan.kind==PropPrimitive::Tree) {
        if(!SamplePropPatch(a,a.height/2,a.height,out.patches[0])
            || !SamplePropPatch(a,0,a.height*3/4,out.patches[1]))return {};
        PropTree(out.faces,root,std::clamp(a.height/32.,2.,5.6),std::clamp(a.width/90.,.45,1.25),plan.foliage,seed);
    } else {
        if(!SamplePropPatch(a,0,a.height,out.patches[0]))return {};
        out.patches[1]=out.patches[0];
        if(plan.kind==PropPrimitive::Rock)
            PropRock(out.faces,root,std::clamp(a.width/90.,.22,.47),std::clamp(a.height/32.,.25,1.45),seed);
        else if(plan.kind==PropPrimitive::Linear)
            PropLinear(out.faces,root,plan.alongX,std::clamp(a.height/32.,.25,1.6));
        else if(plan.kind==PropPrimitive::Post)
            PropPost(out.faces,root,std::clamp(a.width/112.,.10,.23),std::clamp(a.height/32.,1.5,3.2));
        else if(plan.kind==PropPrimitive::Block)
            PropBlock(out.faces,root,std::clamp(a.width/124.,.20,.34),std::clamp(a.height/32.,1.5,2.5));
        else return {};
    }
    if(out.faces.empty()||out.faces.size()>448)return {};
    for(auto &face:out.faces) for(auto &p:face.vertices) {
        if(!std::isfinite(p.position.x)||!std::isfinite(p.position.y)||!std::isfinite(p.height)||p.height<-.1||p.height>6.5)
            return {};
        out.radius=std::max(out.radius,std::hypot(p.position.x-root.x,p.position.y-root.y));
        // Repeat the native patch over surfaces; no generated color pattern.
        p.u=(p.position.x-root.x+p.position.y-root.y)*1.5;
        p.v=p.height*1.5+(p.position.y-root.y)*.45;
    }
    if(out.radius>1.8)return {};
    out.kind=plan.kind;
    return out;
}

} // namespace devilution::first_person
