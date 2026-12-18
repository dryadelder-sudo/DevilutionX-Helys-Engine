#pragma once

// Generic runtime image-to-material synthesis. Inspired by the licensed
// native-input composition, independent coverage and local sampling approach
// in Douglas Pan's town_view.cpp / town_volume.cpp (SUL-1.0, pinned revision
// 1e0fcf3855a566a32b15391402fc0b4f3652eb60). Original bounded atlas and
// projection implementation; no source models, sprite shapes, layouts or
// textures are bundled. Accepts arbitrary caller-owned images and mesh.
#include "first_person_procedural_props.hpp"
#include <limits>

namespace devilution::first_person {

struct PropSourceLayer {
    int x=0,y=0,width=0,height=0;
    const uint8_t *pixels=nullptr,*coverage=nullptr;
    int stride=0;
};

struct PropSourceImage {
    int left=0,top=0,width=0,height=0; // coordinates relative to the runtime root
    std::vector<uint8_t> pixels,coverage;
    bool Valid() const {
        return width>0&&height>0&&width<=1024&&height<=1024
            &&pixels.size()==size_t(width)*height&&coverage.size()==pixels.size();
    }
};

// Compose in caller-provided paint order. The mask, not the palette index,
// identifies a written texel, including an opaque index zero. Empty space is
// independent of authored black. Crop without moving the world/root origin.
inline PropSourceImage ComposePropSource(const std::vector<PropSourceLayer> &layers)
{
    if(layers.empty()||layers.size()>256)return {};
    int left=2048,top=2048,right=-2048,bottom=-2048;
    for(const auto &l:layers) {
        if(!l.pixels||!l.coverage||l.width<=0||l.height<=0||l.width>1024||l.height>1024
            ||l.stride<l.width||l.stride>2048||l.x<-2048||l.y<-2048||l.x>2048||l.y>2048)return {};
        left=std::min(left,l.x);top=std::min(top,l.y);
        right=std::max(right,l.x+l.width);bottom=std::max(bottom,l.y+l.height);
    }
    const int w=right-left,h=bottom-top;
    if(w<=0||h<=0||w>1024||h>1024)return {};
    std::vector<uint8_t> pixels(size_t(w)*h),mask(pixels.size());
    int x0=w,y0=h,x1=-1,y1=-1;
    for(const auto &l:layers)for(int y=0;y<l.height;++y)for(int x=0;x<l.width;++x) {
        const auto src=size_t(y)*l.stride+x;
        if(!l.coverage[src])continue;
        const int ax=l.x-left+x,ay=l.y-top+y;
        const auto dst=size_t(ay)*w+ax;
        pixels[dst]=l.pixels[src];mask[dst]=1;
        x0=std::min(x0,ax);x1=std::max(x1,ax);y0=std::min(y0,ay);y1=std::max(y1,ay);
    }
    if(x1<x0||y1<y0)return {};
    PropSourceImage out{left+x0,top+y0,x1-x0+1,y1-y0+1,{},{}};
    out.pixels.resize(size_t(out.width)*out.height);out.coverage.resize(out.pixels.size());
    for(int y=0;y<out.height;++y) {
        const auto start=size_t(y+y0)*w+x0;
        std::copy_n(pixels.begin()+start,out.width,out.pixels.begin()+size_t(y)*out.width);
        std::copy_n(mask.begin()+start,out.width,out.coverage.begin()+size_t(y)*out.width);
    }
    return out;
}

struct PropMaterialRegion { int x,y,w,h; };

// Sample actual covered input texels in each output footprint, with nearest
// covered sample completion of missing texels. No generated transparency on
// closed 3D surfaces. Opaque zero is mapped by the caller to the nearest
// nonzero native palette entry because the shared renderer reserves zero.
inline bool PaintPropRegion(PropMaterialAtlas &atlas,PropMaterialRegion dst,
    const PropSourceImage &src,PropMaterialRegion area,uint8_t opaqueZero)
{
    if(!src.Valid()||!atlas.Valid()||!opaqueZero||dst.w<=0||dst.h<=0||area.w<=0||area.h<=0
        ||dst.x<0||dst.y<0||dst.x+dst.w>atlas.width||dst.y+dst.h>atlas.height
        ||area.x<0||area.y<0||area.x+area.w>src.width||area.y+area.h>src.height)return false;
    const size_t count=size_t(dst.w)*dst.h;
    std::vector<uint8_t> painted(count);
    std::vector<size_t> queue;
    queue.reserve(count);
    const auto write=[&](size_t i,uint8_t c) {
        atlas.pixels[size_t(dst.y+int(i/dst.w))*atlas.width+dst.x+int(i%dst.w)]=c;
    };
    const auto read=[&](size_t i) {
        return atlas.pixels[size_t(dst.y+int(i/dst.w))*atlas.width+dst.x+int(i%dst.w)];
    };
    for(int y=0;y<dst.h;++y)for(int x=0;x<dst.w;++x) {
        const int x0=area.x+x*area.w/dst.w,x1=area.x+std::max(x*area.w/dst.w+1,(x+1)*area.w/dst.w);
        const int y0=area.y+y*area.h/dst.h,y1=area.y+std::max(y*area.h/dst.h+1,(y+1)*area.h/dst.h);
        int selected=-1,nearest=std::numeric_limits<int>::max();
        const int cx=x0+x1-1,cy=y0+y1-1;
        for(int sy=y0;sy<y1;++sy)for(int sx=x0;sx<x1;++sx) {
            const size_t k=size_t(sy)*src.width+sx;
            if(!src.coverage[k])continue;
            const int dx=2*sx-cx,dy=2*sy-cy,d=dx*dx+dy*dy;
            if(d<nearest){nearest=d;selected=int(k);}
        }
        if(selected<0)continue;
        const auto i=size_t(y)*dst.w+x;
        const auto c=src.pixels[size_t(selected)];
        write(i,c?c:opaqueZero);painted[i]=1;queue.push_back(i);
    }
    if(queue.empty())return false;
    for(size_t j=0;j<queue.size();++j) {
        const size_t i=queue[j];
        const int x=int(i%dst.w),y=int(i/dst.w);
        const auto visit=[&](int nx,int ny) {
            if(nx<0||ny<0||nx>=dst.w||ny>=dst.h)return;
            const size_t n=size_t(ny)*dst.w+nx;
            if(painted[n])return;
            painted[n]=1;write(n,read(i));queue.push_back(n);
        };
        visit(x-1,y);visit(x+1,y);visit(x,y-1);visit(x,y+1);
    }
    return true;
}

// Select a dense local patch in a source region (e.g. bark vs foliage).
// Summed coverage avoids silhouette/color thresholds and quadratic searches.
inline PropMaterialRegion FindPropMaterialPatch(const PropSourceImage &src,int y0,int y1)
{
    if(!src.Valid())return {};
    y0=std::clamp(y0,0,src.height);y1=std::clamp(y1,y0,src.height);
    if(y0==y1){y0=0;y1=src.height;}
    const int pw=std::min(32,src.width),ph=std::min(32,y1-y0);
    const int stride=src.width+1;
    std::vector<unsigned> sum(size_t(stride)*(src.height+1));
    for(int y=0;y<src.height;++y) {
        unsigned row=0;
        for(int x=0;x<src.width;++x) {
            row+=src.coverage[size_t(y)*src.width+x]!=0;
            sum[size_t(y+1)*stride+x+1]=sum[size_t(y)*stride+x+1]+row;
        }
    }
    unsigned best=0;PropMaterialRegion out{0,y0,pw,ph};
    int bestDistance=std::numeric_limits<int>::max();
    for(int y=y0;y<=y1-ph;++y)for(int x=0;x<=src.width-pw;++x) {
        const unsigned n=sum[size_t(y+ph)*stride+x+pw]+sum[size_t(y)*stride+x]
            -sum[size_t(y+ph)*stride+x]-sum[size_t(y)*stride+x+pw];
        const int distance=std::abs(2*(src.left+x)+pw); // prefer the root's vicinity on ties
        if(n>best||(n==best&&distance<bestDistance)) {best=n;bestDistance=distance;out={x,y,pw,ph};}
    }
    if(!best)return {0,0,src.width,src.height};
    return out;
}

struct PropMaterialStats {
    unsigned projected=0,surface=0,colors=0;
    unsigned sourcePixels=0,coveredPixels=0;
    size_t bytes=0;
};

// One atlas per instance: a larger front projection and independent surface
// patches for the two generic material classes. This retains a single
// material binding per mesh and bounded resident memory. UVs are assigned
// to the actual original mesh, not to an imported source silhouette/model.
inline bool GeneratePropMaterial(PropVolume &mesh,const PropSourceImage &source,uint8_t opaqueZero,
    PropMaterialStats *stats=nullptr)
{
    if(!source.Valid()||mesh.kind==PropPrimitive::Native||mesh.faces.empty()||!opaqueZero)return false;
    const bool tree=mesh.kind==PropPrimitive::Tree;
    PropMaterialAtlas atlas;
    atlas.width=tree?96:64;atlas.height=tree?96:64;
    atlas.pixels.resize(size_t(atlas.width)*atlas.height);
    const int frontWidth=atlas.width-32,half=atlas.height/2;
    const PropMaterialRegion front{0,0,frontWidth,atlas.height};
    const PropMaterialRegion body{frontWidth,0,32,half},leaf{frontWidth,half,32,atlas.height-half};
    const PropMaterialRegion full{0,0,source.width,source.height};
    const auto bodySrc=FindPropMaterialPatch(source,tree?source.height/2:0,source.height);
    const auto leafSrc=FindPropMaterialPatch(source,0,tree?std::max(1,source.height*2/3):source.height);
    if(!PaintPropRegion(atlas,front,source,full,opaqueZero)
        ||!PaintPropRegion(atlas,body,source,bodySrc,opaqueZero)
        ||!PaintPropRegion(atlas,leaf,source,leafSrc,opaqueZero))return false;
    // The projected UV frame follows the mesh's visible extents, but keeps
    // the root's horizontal alignment with the input crop. The source view
    // axis is generic isometric (+x,+y); rear/top/side faces use local surface
    // patches rather than mirroring a painted object across its back.
    double lo=1e9,hi=-1e9,minY=1e9,maxY=-1e9,lowZ=1e9,highZ=-1e9;
    for(const auto &f:mesh.faces)for(const auto &v:f.vertices) {
        const double x=v.position.x-mesh.center.x,y=v.position.y-mesh.center.y;
        if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(v.height))return false;
        const double along=x-y,vertical=(x+y)*.5-v.height;
        lo=std::min(lo,along);hi=std::max(hi,along);
        minY=std::min(minY,vertical);maxY=std::max(maxY,vertical);
        lowZ=std::min(lowZ,v.height);highZ=std::max(highZ,v.height);
    }
    const double radius=std::max(.08,mesh.radius);
    const auto norm=[](double n,double a,double b){return std::clamp((n-a)/std::max(.001,b-a),0.,1.);};
    const double rootU=std::clamp(double(-source.left)/source.width,0.,1.);
    const auto frontU=[&](double x) {
        if(lo<0&&hi>0) return x<0?rootU*(1-norm(-x,0,-lo)):rootU+(1-rootU)*norm(x,0,hi);
        return norm(x,lo,hi);
    };
    const auto atlasUV=[&](MeshVertex &v,PropMaterialRegion region,double u,double vv){
        // Half-texel interior keeps the shared repeating sampler away from
        // adjacent atlas regions, even along interpolated triangle edges.
        v.u=(region.x+.5+std::clamp(u,0.,1.)*(region.w-1))/atlas.width;
        v.v=(region.y+.5+std::clamp(vv,0.,1.)*(region.h-1))/atlas.height;
    };
    PropMaterialStats local{};
    local.sourcePixels=unsigned(source.pixels.size());
    local.coveredPixels=unsigned(std::count_if(source.coverage.begin(),source.coverage.end(),[](uint8_t v){return v!=0;}));
    for(auto &face:mesh.faces) {
        const auto point=[](const MeshVertex& p){return TownVolumePoint{p.position.x,p.position.y,p.height};};
        const auto a=point(face.vertices[0]),b=point(face.vertices[1]),c=point(face.vertices[2]);
        const auto n=VolumeUnit(VolumeCross(b-a,c-a));
        const bool projected=(n.x+n.y)>.48&&std::abs(n.z)<.86;
        if(projected)++local.projected;else ++local.surface;
        for(auto &v:face.vertices) {
            const double x=v.position.x-mesh.center.x,y=v.position.y-mesh.center.y;
            if(projected)atlasUV(v,front,frontU(x-y),norm((x+y)*.5-v.height,minY,maxY));
            else {
                // Side/top supports locally sampled material and avoids
                // stretching the full source picture around the volume.
                const bool top=std::abs(n.z)>.65;
                const double u=top||std::abs(n.y)>std::abs(n.x)?norm(x,-radius,radius):norm(y,-radius,radius);
                const double vv=top?norm(y,-radius,radius):1-norm(v.height,lowZ,highZ);
                atlasUV(v,face.foliage?leaf:body,u,vv);
            }
        }
    }
    std::array<bool,256> palette{};
    for(auto v:atlas.pixels)palette[v]=true;
    local.colors=unsigned(std::count(palette.begin(),palette.end(),true));
    local.bytes=atlas.pixels.size();
    mesh.material=std::move(atlas);
    if(stats)*stats=local;
    return true;
}

} // namespace devilution::first_person
