#pragma once

// Generic FPT1 surface material format from Kayo-b/DevilutionX1p's
// fp-tools/export/export_dungeon_textures.py. The bundled records contain
// credited surface textures, not level data or recreated models.
#include "first_person_kayo_mesh.hpp"
#include "first_person_kayo_filter.hpp"
#include <map>
#include <string_view>
#include <set>

namespace devilution::first_person {
struct KayoFptMaterial {
    PropMaterialAtlas indexed;
    double across=1,down=1;
};
using KayoFptMaterials=std::map<std::string,KayoFptMaterial>;

inline bool ParseKayoFpt(const std::vector<uint8_t>& bytes,const TownVolumePalette& palette,KayoFptMaterials& output,std::string_view theme={})
{
    try {
        if(bytes.size()<8||bytes.size()>KayoPackLimit||std::memcmp(bytes.data(),"FPT1",4)!=0)return false;
        KayoReader r{bytes,4};const auto count=r.Read(4);
        if(!count||count>128)return false;
        KayoPackLayout layout;std::set<std::string> seen;std::vector<std::string> names;std::vector<std::array<double,2>> repeat;
        for(unsigned i=0;i<count;++i) {
            const auto len=r.Read(1);if(!len||len>96)return false;
            const size_t p=r.pos;r.Skip(len);
            std::string name(reinterpret_cast<const char*>(bytes.data()+p),len);
            if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789/_-")!=std::string::npos
                ||!seen.insert(name).second)return false;
            const int w=int(r.Read(2)),h=int(r.Read(2));const double a=r.Real(),d=r.Real();
            if(w<=0||h<=0||w>2048||h>2048||(w&(w-1))||(h&(h-1))||a<.05||d<.05||a>16||d>16)return false;
            KayoTextureRecord t;t.width=w;t.height=h;t.pixels=r.pos;t.artColors=true;
            r.Skip(size_t(w)*h*3);t.end=r.pos;
            if(!theme.empty() && (name.size()<=theme.size() || name.compare(0,theme.size(),theme)!=0 || name[theme.size()]!='/'))continue;
            if(output.count(name))return false;
            layout.textures.push_back(t);
            names.push_back(std::move(name));repeat.push_back({a,d});
        }
        if(r.pos!=bytes.size()||names.empty())return false;
        // RGB was already graded by Kayo's exporter; do not darken it twice.
        const auto indexed=QuantizeKayoTextures(bytes,layout,palette,false);
        KayoFptMaterials staged;
        for(size_t i=0;i<names.size();++i)staged.emplace(names[i],KayoFptMaterial{(*indexed)[i],repeat[i][0],repeat[i][1]});
        output.merge(staged);return true;
    } catch(const std::exception&){return false;}
}

inline uint8_t SampleKayoFpt(const KayoFptMaterial& m,double u,double v)
{
    const auto& t=m.indexed;
    const auto wrap=[](double x,int n){return std::clamp(int((x-std::floor(x))*n),0,n-1);};
    return t.pixels[size_t(wrap(v/m.down,t.height))*t.width+wrap(u/m.across,t.width)];
}

struct KayoSurfaceTiles {
    // At most four tile phases for the supplied repeat periods (1 or 2).
    std::array<PropMaterialAtlas,4> floor,ceiling;
    std::array<PropMaterialAtlas,2> wall;
    bool valid=false;
};
inline KayoSurfaceTiles BakeKayoSurfaceTiles(const KayoFptMaterials& source,const std::string& theme,double roomHeight)
{
    KayoSurfaceTiles out;
    const auto f=source.find(theme+"/floor"),w=source.find(theme+"/wall"),c=source.find(theme+"/ceiling");
    if(f==source.end()||w==source.end()||!std::isfinite(roomHeight)||roomHeight<=0)return out;
    const auto tile=[](const KayoFptMaterial& material,int x,int y) {
        PropMaterialAtlas result;result.width=256;result.height=256;result.pixels.resize(256*256);
        for(int v=0;v<256;++v)for(int u=0;u<256;++u)
            result.pixels[size_t(v)*256+u]=SampleKayoFpt(material,x+(u+.5)/256,y+(v+.5)/256);
        return result;
    };
    for(int x=0;x<2;++x)for(int y=0;y<2;++y) {
        out.floor[x*2+y]=tile(f->second,x,y);
        if(c!=source.end())out.ceiling[x*2+y]=tile(c->second,x,y);
    }
    for(int phase=0;phase<2;++phase) {
        auto& wall=out.wall[phase];wall.width=256;wall.height=256;wall.pixels.resize(256*256);
        for(int v=0;v<256;++v)for(int u=0;u<256;++u) {
            // Helys' terrain quad samples v=12/128 at its top and 1 at its bottom.
            const double z=roomHeight*(1-std::clamp(((v+.5)/256-12./128)/(1-12./128),0.,1.));
            wall.pixels[size_t(v)*256+u]=SampleKayoFpt(w->second,phase+(u+.5)/256,-z);
        }
    }
    out.valid=true;return out;
}
// Preserve each tile's base image and create palette-space 2x2 RGB averages
// before nearest-colour quantization. No transparent index in opaque terrain.
inline PropMaterialAtlas BuildKayoMipAtlas(const PropMaterialAtlas& base,const TownVolumePalette& palette)
{
    if(!base.Valid()||base.width!=KayoMipBase||base.height!=KayoMipBase)return {};
    PropMaterialAtlas out{KayoMipBase,KayoMipHeight,std::vector<uint8_t>(KayoMipBase*KayoMipHeight)};
    std::copy(base.pixels.begin(),base.pixels.end(),out.pixels.begin());
    std::array<int16_t,32768> lookup;lookup.fill(-1);
    for(int l=1;l<=KayoMipMax;++l) {
        const int n=KayoMipBase>>l, old=KayoMipOffset(l-1), offset=KayoMipOffset(l);
        for(int y=0;y<n;++y)for(int x=0;x<n;++x) {
            std::array<int,3> sum{};
            for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx) {
                const auto& col=palette[out.pixels[size_t(old+y*2+dy)*KayoMipBase+x*2+dx]];
                for(int c=0;c<3;++c)sum[c]+=col[c];
            }
            for(auto& c:sum)c=(c+2)/4;
            const int key=(sum[0]>>3)*1024+(sum[1]>>3)*32+(sum[2]>>3);
            if(lookup[key]<0) {
                int best=std::numeric_limits<int>::max();
                for(int i=1;i<256;++i) {
                    if(i>=112&&i<=127)continue;
                    const int dr=int(palette[i][0])-((sum[0]&~7)+4),dg=int(palette[i][1])-((sum[1]&~7)+4),db=int(palette[i][2])-((sum[2]&~7)+4);
                    const int distance=3*dr*dr+6*dg*dg+db*db;
                    if(distance<best){best=distance;lookup[key]=int16_t(i);}
                }
            }
            out.pixels[size_t(offset+y)*KayoMipBase+x]=uint8_t(lookup[key]);
        }
    }
    return out;
}
inline void FilterKayoSurfaceTiles(KayoSurfaceTiles& tiles,const TownVolumePalette& palette)
{
    if(!tiles.valid)return;
    for(auto* group:{&tiles.floor,&tiles.ceiling})for(auto& t:*group)if(t.Valid())t=BuildKayoMipAtlas(t,palette);
    for(auto& t:tiles.wall)if(t.Valid())t=BuildKayoMipAtlas(t,palette);
}
inline size_t KayoTilePhase(int x,int y){return size_t((x%2+2)%2)*2+(y%2+2)%2;}

// KHS1: panorama derived solely from Kayo's original procedural hell sky
// index field; embedded original game palette is not shipped. The player's
// own loaded palette supplies the colors at runtime.
inline bool ParseKayoSky(const std::vector<uint8_t>& bytes,PropMaterialAtlas& out)
{
    // KSC1: palette-free, uncompressed original indexed cubemap faces.
    // The Kayo FPS1 zlib stream is expanded at packaging time; no game
    // palette bytes or platform-specific compression dependency are shipped.
    if(bytes.size()>=8 && std::memcmp(bytes.data(),"KSC1",4)==0) {
        const unsigned n=unsigned(bytes[4])|(unsigned(bytes[5])<<8);
        const unsigned rows=unsigned(bytes[6])|(unsigned(bytes[7])<<8);
        if(!n||n>1024||!rows||rows>n||bytes.size()!=8+size_t(n)*(4*rows+n))return false;
        if(std::find(bytes.begin()+8,bytes.end(),0)!=bytes.end())return false;
        constexpr int W=1024,H=256;
        constexpr double pi=3.14159265358979323846;
        PropMaterialAtlas sky{W,H,std::vector<uint8_t>(W*H)};
        for(int y=0;y<H;++y)for(int x=0;x<W;++x) {
            const double yaw=2*pi*(x+.5)/W;
            const double elev=pi/2-(pi/2+pi/16)*(y+.5)/H;
            const double dx=std::cos(elev)*std::cos(yaw),dy=std::cos(elev)*std::sin(yaw),dz=std::sin(elev);
            const double ax=std::abs(dx),ay=std::abs(dy);
            unsigned face;double u,v;
            if(dz>=ax&&dz>=ay){face=4;u=dx/dz;v=dy/dz;}
            else if(ax>=ay){face=dx>0?0:2;u=dy/dx;v=-dz/ax;}
            else {face=dy>0?1:3;u=-dx/dy;v=-dz/ay;}
            const int col=std::clamp(int((u+1)*n*.5),0,int(n)-1);
            const int row=std::clamp(int((v+1)*n*.5),0,int(face==4?n:rows)-1);
            sky.pixels[size_t(y)*W+x]=bytes[8+size_t(face)*n*rows+size_t(row)*n+col];
        }
        out=std::move(sky);return true;
    }
    if(bytes.size()<8||std::memcmp(bytes.data(),"KHS1",4)!=0)return false;
    const unsigned w=unsigned(bytes[4])|(unsigned(bytes[5])<<8),h=unsigned(bytes[6])|(unsigned(bytes[7])<<8);
    if(!w||!h||w>2048||h>1024||bytes.size()!=8+size_t(w)*h)return false;
    PropMaterialAtlas sky{int(w),int(h),std::vector<uint8_t>(bytes.begin()+8,bytes.end())};
    if(std::find(sky.pixels.begin(),sky.pixels.end(),0)!=sky.pixels.end())return false;
    out=std::move(sky);return true;
}
} // namespace devilution::first_person
