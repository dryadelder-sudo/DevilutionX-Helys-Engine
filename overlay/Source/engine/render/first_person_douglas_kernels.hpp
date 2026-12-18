#pragma once

// Generic geometric algorithms adapted from Douglas Pan, diablo-3d,
// Source/engine/render/town_volume.cpp and town_scene.cpp, revision
// 1e0fcf3855a566a32b15391402fc0b4f3652eb60, Sustainable Use License 1.0.
// MODIFIED: bounded parameter-only kernels, x/y ground coordinates, shared
// scene triangles, no upstream artwork, game-piece IDs, map layouts or stencils.
// See android-project/app/src/main/static-assets/town-volume-notices/LICENSE.md.
#include "first_person_town_volume.hpp"

namespace devilution::first_person {

inline void DouglasQuad(std::vector<TownVolumeFace>& faces, TownVolumePoint a, TownVolumePoint b,
    TownVolumePoint c, TownVolumePoint d, TownVolumePoint outward, bool foliage=false)
{
    EmitVolumeFace(faces,a,b,c,outward,foliage);
    EmitVolumeFace(faces,a,c,d,outward,foliage);
}
inline bool DouglasDimension(double v) { return std::isfinite(v) && v>0 && v<=8; }
inline bool DouglasRoot(Vec2 r) { return std::isfinite(r.x)&&std::isfinite(r.y); }
inline uint32_t DouglasMix(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x^(x>>16);
}

// SmallGroundedRock: generic three irregular elliptical rings, capped.
inline bool AppendDouglasRock(std::vector<TownVolumeFace>& out,Vec2 root,double rx,double ry,double h,uint32_t seed)
{
    if(!DouglasRoot(root)||!DouglasDimension(rx)||!DouglasDimension(ry)||!DouglasDimension(h))return false;
    constexpr size_t sides=10;
    constexpr std::array<double,3> radii{{.72,1.,.60}}, heights{{0,.32,.78}};
    std::array<std::array<TownVolumePoint,sides>,3> rings{};
    const double yaw=(DouglasMix(seed)&65535U)*(2*Pi/65536);
    for(size_t k=0;k<rings.size();++k)for(size_t i=0;i<sides;++i){
        const double a=2*Pi*i/sides,j=.92+(DouglasMix(seed+uint32_t(i))&255U)*(.16/255);
        const double x=std::cos(a)*rx*radii[k]*j,y=std::sin(a)*ry*radii[k]*j;
        rings[k][i]={root.x+x*std::cos(yaw)-y*std::sin(yaw),root.y+x*std::sin(yaw)+y*std::cos(yaw),h*heights[k]};
    }
    const TownVolumePoint base{root.x,root.y,0},top{root.x+rx*.08,root.y-ry*.06,h};
    for(size_t i=0;i<sides;++i){
        const size_t j=(i+1)%sides;
        EmitVolumeFace(out,base,rings[0][j],rings[0][i],{0,0,-1},false);
        for(size_t k=0;k+1<rings.size();++k){
            auto n=(rings[k][i]+rings[k][j])*.5-base;n.z=0;
            DouglasQuad(out,rings[k][i],rings[k][j],rings[k+1][j],rings[k+1][i],n);
        }
        EmitVolumeFace(out,rings[2][i],rings[2][j],top,{0,0,1},false);
    }
    return true;
}

// NativeWallUnion: subdivide rectilinear footprint, omit all internal faces.
// Explicit footprints only; no inference from map cells here.
struct DouglasRect { double left,back,right,front; };
inline bool AppendDouglasRectUnion(std::vector<TownVolumeFace>& out,Vec2 root,const std::vector<DouglasRect>& rects,double h)
{
    if(!DouglasRoot(root)||!DouglasDimension(h)||rects.empty()||rects.size()>16)return false;
    std::vector<double> xs,ys;
    for(const auto&r:rects){
        if(!std::isfinite(r.left)||!std::isfinite(r.right)||!std::isfinite(r.back)||!std::isfinite(r.front)
            ||r.left>=r.right||r.back>=r.front||std::max({std::abs(r.left),std::abs(r.right),std::abs(r.back),std::abs(r.front)})>8)return false;
        xs.insert(xs.end(),{r.left,r.right});ys.insert(ys.end(),{r.back,r.front});
    }
    for(auto *axis:{&xs,&ys}){std::sort(axis->begin(),axis->end());axis->erase(std::unique(axis->begin(),axis->end()),axis->end());}
    const int w=int(xs.size())-1,d=int(ys.size())-1;
    std::vector<uint8_t> occupied(size_t(w)*d);
    for(int y=0;y<d;++y)for(int x=0;x<w;++x){
        const double cx=(xs[x]+xs[x+1])*.5,cy=(ys[y]+ys[y+1])*.5;
        occupied[size_t(y)*w+x]=std::any_of(rects.begin(),rects.end(),[&](const auto&r){return cx>r.left&&cx<r.right&&cy>r.back&&cy<r.front;});
    }
    const auto has=[&](int x,int y){return x>=0&&x<w&&y>=0&&y<d&&occupied[size_t(y)*w+x];};
    // Reject corner-only touching volumes (four incident boundary faces).
    for(int y=0;y+1<d;++y)for(int x=0;x+1<w;++x)
        if((has(x,y)&&has(x+1,y+1)&&!has(x+1,y)&&!has(x,y+1))||
           (!has(x,y)&&!has(x+1,y+1)&&has(x+1,y)&&has(x,y+1)))return false;
    const auto v=[&](double x,double y,double z){return TownVolumePoint{root.x+x,root.y+y,z};};
    std::vector<TownVolumeFace> faces;
    for(int y=0;y<d;++y)for(int x=0;x<w;++x){
        if(!has(x,y))continue;
        const double l=xs[x],r=xs[x+1],b=ys[y],f=ys[y+1];
        DouglasQuad(faces,v(l,b,h),v(r,b,h),v(r,f,h),v(l,f,h),{0,0,1});
        DouglasQuad(faces,v(l,f,0),v(r,f,0),v(r,b,0),v(l,b,0),{0,0,-1});
        if(!has(x-1,y))DouglasQuad(faces,v(l,f,0),v(l,b,0),v(l,b,h),v(l,f,h),{-1,0,0});
        if(!has(x+1,y))DouglasQuad(faces,v(r,b,0),v(r,f,0),v(r,f,h),v(r,b,h),{1,0,0});
        if(!has(x,y-1))DouglasQuad(faces,v(l,b,0),v(r,b,0),v(r,b,h),v(l,b,h),{0,-1,0});
        if(!has(x,y+1))DouglasQuad(faces,v(r,f,0),v(l,f,0),v(l,f,h),v(r,f,h),{0,1,0});
    }
    if(faces.empty()||faces.size()>4096)return false;
    out.insert(out.end(),faces.begin(),faces.end());return true;
}

// ExtrudeGraveProfile's generic ear clipping, without any native profiles.
// Input polygon is simple, CCW, nondegenerate, expressed x/height.
struct DouglasProfilePoint { double x,height; };
inline double DouglasProfileCross(DouglasProfilePoint a,DouglasProfilePoint b,DouglasProfilePoint c)
{return (b.x-a.x)*(c.height-a.height)-(b.height-a.height)*(c.x-a.x);}
inline bool AppendDouglasExtrusion(std::vector<TownVolumeFace>& out,Vec2 root,const std::vector<DouglasProfilePoint>& p,double thickness)
{
    if(!DouglasRoot(root)||!DouglasDimension(thickness)||p.size()<3||p.size()>64)return false;
    double area=0;
    for(size_t i=0;i<p.size();++i){
        const auto a=p[i],b=p[(i+1)%p.size()];
        if(!std::isfinite(a.x)||!std::isfinite(a.height)||std::abs(a.x)>8||a.height<0||a.height>8||
            std::hypot(a.x-b.x,a.height-b.height)<1e-7)return false;
        area+=a.x*b.height-a.height*b.x;
    }
    if(area<=1e-7)return false;
    // Reject crossings or touching nonadjacent edges, including collinear intersections.
    const auto sign=[](double x){return x>1e-9?1:x<-1e-9?-1:0;};
    const auto inBox=[](DouglasProfilePoint a,DouglasProfilePoint b,DouglasProfilePoint q){
        return q.x>=std::min(a.x,b.x)-1e-9&&q.x<=std::max(a.x,b.x)+1e-9&&q.height>=std::min(a.height,b.height)-1e-9&&q.height<=std::max(a.height,b.height)+1e-9;
    };
    for(size_t i=0;i<p.size();++i)for(size_t j=i+1;j<p.size();++j){
        const size_t k=(i+1)%p.size(),l=(j+1)%p.size();if(k==j||l==i)continue;
        const auto a=p[i],b=p[k],c=p[j],d=p[l];
        const int x=sign(DouglasProfileCross(a,b,c)),y=sign(DouglasProfileCross(a,b,d)),
            z=sign(DouglasProfileCross(c,d,a)),w=sign(DouglasProfileCross(c,d,b));
        if((x*y<0&&z*w<0)||(!x&&inBox(a,b,c))||(!y&&inBox(a,b,d))||(!z&&inBox(c,d,a))||(!w&&inBox(c,d,b)))return false;
    }
    std::vector<size_t> remain(p.size());for(size_t i=0;i<p.size();++i)remain[i]=i;
    std::vector<std::array<size_t,3>> caps;
    while(remain.size()>3){
        bool clipped=false;
        for(size_t i=0;i<remain.size();++i){
            const auto a=remain[(i+remain.size()-1)%remain.size()],b=remain[i],c=remain[(i+1)%remain.size()];
            if(DouglasProfileCross(p[a],p[b],p[c])<=1e-7)continue;
            bool inside=false;
            for(auto q:remain)if(q!=a&&q!=b&&q!=c)
                inside|=DouglasProfileCross(p[a],p[b],p[q])>=-1e-7&&DouglasProfileCross(p[b],p[c],p[q])>=-1e-7&&DouglasProfileCross(p[c],p[a],p[q])>=-1e-7;
            if(inside)continue;
            caps.push_back({a,b,c});remain.erase(remain.begin()+static_cast<std::ptrdiff_t>(i));clipped=true;break;
        }
        if(!clipped)return false;
    }
    if(DouglasProfileCross(p[remain[0]],p[remain[1]],p[remain[2]])<=1e-7)return false;
    caps.push_back({remain[0],remain[1],remain[2]});
    const auto v=[&](size_t i,double y){return TownVolumePoint{root.x+p[i].x,root.y+y,p[i].height};};
    std::vector<TownVolumeFace> faces;
    for(const auto&t:caps){
        EmitVolumeFace(faces,v(t[0],thickness),v(t[1],thickness),v(t[2],thickness),{0,1,0},false);
        EmitVolumeFace(faces,v(t[0],-thickness),v(t[1],-thickness),v(t[2],-thickness),{0,-1,0},false);
    }
    for(size_t i=0;i<p.size();++i){
        const size_t j=(i+1)%p.size();
        DouglasQuad(faces,v(i,-thickness),v(j,-thickness),v(j,thickness),v(i,thickness),{p[j].height-p[i].height,0,p[i].x-p[j].x});
    }
    if(faces.size()!=4*p.size()-4)return false;
    out.insert(out.end(),faces.begin(),faces.end());return true;
}

// BuildCathedralLightStandVolume's general capped ring sweep, caller-defined
// dimensions only; no original lamp silhouette or native game data.
struct DouglasRing { double height,radius; };
inline bool AppendDouglasLathe(std::vector<TownVolumeFace>& out,Vec2 root,const std::vector<DouglasRing>& rings,int sides)
{
    if(!DouglasRoot(root)||rings.size()<2||rings.size()>32||sides<3||sides>24)return false;
    for(size_t i=0;i<rings.size();++i)
        if(!DouglasDimension(rings[i].radius)||!std::isfinite(rings[i].height)||rings[i].height<0||rings[i].height>8||
            (i&&rings[i].height<=rings[i-1].height))return false;
    const auto v=[&](size_t i,int s){const double a=2*Pi*s/sides;return TownVolumePoint{root.x+rings[i].radius*std::cos(a),root.y+rings[i].radius*std::sin(a),rings[i].height};};
    for(int s=0;s<sides;++s){
        const int j=(s+1)%sides;const double a=2*Pi*(s+.5)/sides;
        for(size_t i=1;i<rings.size();++i)
            DouglasQuad(out,v(i-1,s),v(i-1,j),v(i,j),v(i,s),{std::cos(a),std::sin(a),0});
        EmitVolumeFace(out,{root.x,root.y,rings.front().height},v(0,j),v(0,s),{0,0,-1},false);
        const auto last=rings.size()-1;
        EmitVolumeFace(out,{root.x,root.y,rings.back().height},v(last,s),v(last,j),{0,0,1},false);
    }
    return true;
}

// FoliageBall: latitude rings with pole caps, independent ellipsoid parameters.
inline bool AppendDouglasEllipsoid(std::vector<TownVolumeFace>& out,TownVolumePoint c,TownVolumePoint r,int sides,int rings,bool foliage)
{
    if(!DouglasRoot({c.x,c.y})||!std::isfinite(c.z)||!DouglasDimension(r.x)||!DouglasDimension(r.y)||!DouglasDimension(r.z)
        ||sides<3||sides>16||rings<1||rings>8)return false;
    const auto v=[&](int i,int s){
        const double lat=Pi*(i+1)/(rings+1),a=2*Pi*s/sides;
        return c+TownVolumePoint{r.x*std::sin(lat)*std::cos(a),r.y*std::sin(lat)*std::sin(a),r.z*std::cos(lat)};
    };
    for(int s=0;s<sides;++s){
        const int j=(s+1)%sides;
        EmitVolumeFace(out,c+TownVolumePoint{0,0,r.z},v(0,s),v(0,j),{0,0,1},foliage);
        EmitVolumeFace(out,c-TownVolumePoint{0,0,r.z},v(rings-1,j),v(rings-1,s),{0,0,-1},foliage);
        for(int i=1;i<rings;++i){
            const auto a=v(i-1,s),b=v(i-1,j),d=v(i,s),e=v(i,j);
            DouglasQuad(out,a,b,e,d,(a+b+d+e)*.25-c,foliage);
        }
    }
    return true;
}

// BuildSilhouetteVolume's occupancy/row-depth relief algorithm, generalized to
// caller-authored binary masks. No native sprite decoding, anatomy or artwork.
inline bool AppendDouglasRelief(std::vector<TownVolumeFace>& out,Vec2 root,
    std::vector<uint8_t> occupied,int columns,int rows,double width,double height,double maxDepth)
{
    if(!DouglasRoot(root)||columns<1||rows<1||columns>32||rows>32||
        occupied.size()!=size_t(columns)*rows||!DouglasDimension(width)||!DouglasDimension(height)||!DouglasDimension(maxDepth))return false;
    const auto index=[&](int x,int y){return size_t(y)*columns+x;};
    const auto has=[&](int x,int y){return x>=0&&y>=0&&x<columns&&y<rows&&occupied[index(x,y)]!=0;};
    if(std::none_of(occupied.begin(),occupied.end(),[](auto p){return p!=0;}))return false;
    // Fill one diagonal corner to avoid coincident four-face edges.
    bool changed;
    do{
        changed=false;
        for(int y=0;y+1<rows;++y)for(int x=0;x+1<columns;++x){
            if(has(x,y)&&has(x+1,y+1)&&!has(x+1,y)&&!has(x,y+1)){
                occupied[index(x+1,y)]=1;changed=true;
            }else if(!has(x,y)&&!has(x+1,y+1)&&has(x+1,y)&&has(x,y+1)){
                occupied[index(x,y)]=1;changed=true;
            }
        }
    }while(changed);
    std::vector<double> depths(occupied.size());
    for(int y=0;y<rows;++y)for(int x=0;x<columns;){
        if(!has(x,y)){++x;continue;}
        const int begin=x;while(x<columns&&has(x,y))++x;
        const double radius=std::min(maxDepth,.35*width*(x-begin)/columns);
        for(int k=begin;k<x;++k){
            const double lateral=2*(k-begin+.5)/(x-begin)-1;
            depths[index(k,y)]=radius*(.25+.75*std::sqrt(std::max(0.,1-lateral*lateral)));
        }
    }
    const auto corner=[&](int x,int y,bool front){
        double sum=0;int count=0;
        for(int dy=-1;dy<=0;++dy)for(int dx=-1;dx<=0;++dx)if(has(x+dx,y+dy)){sum+=depths[index(x+dx,y+dy)];++count;}
        return TownVolumePoint{root.x+width*(double(x)/columns-.5),root.y+(front?1:-1)*sum/std::max(1,count),height*(1-double(y)/rows)};
    };
    std::vector<TownVolumeFace> faces;
    for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
        if(!has(x,y))continue;
        const auto a=corner(x,y,true),b=corner(x+1,y,true),c=corner(x+1,y+1,true),d=corner(x,y+1,true);
        const auto ab=corner(x,y,false),bb=corner(x+1,y,false),cb=corner(x+1,y+1,false),db=corner(x,y+1,false);
        DouglasQuad(faces,a,b,c,d,{0,1,0});DouglasQuad(faces,ab,bb,cb,db,{0,-1,0});
        if(!has(x-1,y))DouglasQuad(faces,a,d,db,ab,{-1,0,0});
        if(!has(x+1,y))DouglasQuad(faces,b,c,cb,bb,{1,0,0});
        if(!has(x,y-1))DouglasQuad(faces,a,b,bb,ab,{0,0,1});
        if(!has(x,y+1))DouglasQuad(faces,d,c,cb,db,{0,0,-1});
    }
    if(faces.empty()||faces.size()>8192)return false;
    out.insert(out.end(),faces.begin(),faces.end());return true;
}

// General closed annular solid, for original rings or hollow containers.
// Adapted from the parameterized Ring builder in town_scene.cpp.
inline bool AppendDouglasAnnulus(std::vector<TownVolumeFace>& out,Vec2 root,double inner,double outer,double h,int sides)
{
    if(!DouglasRoot(root)||!DouglasDimension(inner)||!DouglasDimension(outer)||inner>=outer||
        !DouglasDimension(h)||sides<3||sides>32)return false;
    const auto v=[&](double r,int s,double z){const double a=2*Pi*s/sides;return TownVolumePoint{root.x+r*std::cos(a),root.y+r*std::sin(a),z};};
    for(int s=0;s<sides;++s){
        const int j=(s+1)%sides;const double a=2*Pi*(s+.5)/sides;
        const TownVolumePoint n{std::cos(a),std::sin(a),0};
        DouglasQuad(out,v(outer,s,0),v(outer,j,0),v(outer,j,h),v(outer,s,h),n);
        DouglasQuad(out,v(inner,j,0),v(inner,s,0),v(inner,s,h),v(inner,j,h),n*(-1));
        DouglasQuad(out,v(inner,s,h),v(outer,s,h),v(outer,j,h),v(inner,j,h),{0,0,1});
        DouglasQuad(out,v(inner,j,0),v(outer,j,0),v(outer,s,0),v(inner,s,0),{0,0,-1});
    }
    return true;
}

// Parameterized gable/hip roof topology from town_scene.cpp's builders.
// Original solid roof volumes: explicit dimensions, no named structures,
// textures, openings, map positions or exact building designs.
inline bool AppendDouglasRoof(std::vector<TownVolumeFace>& out,Vec2 root,double rx,double ry,
    double eave,double peak,double hipInset)
{
    if(!DouglasRoot(root)||!DouglasDimension(rx)||!DouglasDimension(ry)||!std::isfinite(eave)||!std::isfinite(peak)||
        eave<0||peak<=eave||peak>8||!std::isfinite(hipInset)||hipInset<0||hipInset>=ry)return false;
    const auto v=[&](double x,double y,double z){return TownVolumePoint{root.x+x,root.y+y,z};};
    const auto a=v(-rx,-ry,eave),b=v(rx,-ry,eave),c=v(rx,ry,eave),d=v(-rx,ry,eave);
    const auto e=v(0,-ry+hipInset,peak),f=v(0,ry-hipInset,peak);
    DouglasQuad(out,a,d,f,e,{-1,0,1});
    DouglasQuad(out,e,f,c,b,{1,0,1});
    EmitVolumeFace(out,b,a,e,{0,-1,1},false);
    EmitVolumeFace(out,d,c,f,{0,1,1},false);
    DouglasQuad(out,d,c,b,a,{0,0,-1});
    return true;
}

} // namespace devilution::first_person
