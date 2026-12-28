#pragma once

// Generic FPH1 voxel and FPM1 triangle formats adapted from Kayo-b:
// Source/fp/fp_buildings.cpp LoadHouseModels / LoadHouseMeshes.
// The caller supplies independent model data. No stock placements or art fitting.
#include "first_person_kayo_mesh.hpp"
#include <set>

namespace devilution::first_person {
inline bool IsKayoHousePack(const std::vector<uint8_t>& b)
{
    return b.size()>=8 && (!std::memcmp(b.data(),"FPH1",4)||!std::memcmp(b.data(),"FPM1",4));
}
inline void KayoWriteReal(std::vector<uint8_t>& out,float f)
{
    uint32_t bits;std::memcpy(&bits,&f,4);KayoWriteU32(out,bits);
}

// Convert local generic model records to the existing shared FPL geometry ABI.
// Voxels are meshed only on exterior faces; merge coplanar rectangles of the
// same class and shade, preserving color variation without interior geometry.
inline bool ConvertKayoHousePackAtShadeStep(const std::vector<uint8_t>& bytes,std::vector<uint8_t>& output,std::string& error,unsigned shadeStep)
{
    try {
        if(!IsKayoHousePack(bytes)||bytes.size()>KayoPackLimit)throw std::runtime_error("FPH/FPM header");
        const bool voxel=bytes[2]=='H';
        KayoReader r{bytes,4};const unsigned n=r.Read(4);
        if(!n||n>128)throw std::runtime_error("FPH/FPM model count");
        std::vector<uint8_t> v{'F','P','L',uint8_t(voxel?'2':'1')};
        if(voxel) {
            // Independent neutral RGB swatches; FPH shade has no embedded RGB.
            KayoWriteU32(v,32);
            for(unsigned c=0;c<2;++c)for(unsigned shade=0;shade<16;++shade) {
                v.insert(v.end(),{1,0,1,0});
                const unsigned value=48+shade*11;
                v.insert(v.end(),{uint8_t(value),uint8_t(c?value*3/4:value),uint8_t(c?value/2:value)});
            }
        }
        KayoWriteU32(v,n);
        std::set<std::string> names;
        size_t total=0,gridBudget=0;
        for(unsigned m=0;m<n;++m) {
            const unsigned len=r.Read(1);
            if(!len||len>64)throw std::runtime_error("FPH/FPM name");
            const size_t p=r.pos;r.Skip(len);
            std::string name(reinterpret_cast<const char*>(bytes.data()+p),len);
            if(!names.insert(name).second)throw std::runtime_error("FPH/FPM duplicate name");
            v.push_back(uint8_t(len));v.insert(v.end(),bytes.begin()+p,bytes.begin()+p+len);
            KayoWriteReal(v,1); // FPL parser computes actual mesh bounds
            const size_t countAt=v.size();KayoWriteU32(v,0);
            unsigned faces=0;
            auto emit=[&](const std::array<std::array<float,3>,3>& tri,unsigned mat,unsigned texture) {
                if(faces>=20000||total>=130000||v.size()+63>KayoPackLimit)throw std::runtime_error("FPH/FPM triangle budget");
                ++faces;++total;
                for(auto& q:tri)for(float x:q)KayoWriteReal(v,x);
                if(voxel)for(unsigned i=0;i<6;++i)KayoWriteReal(v,0);
                v.push_back(uint8_t(mat|(voxel?0x80:0)));
                if(voxel){v.push_back(uint8_t(texture));v.push_back(0);}
            };
            if(!voxel) {
                const unsigned count=r.Read(4);
                if(!count||count>20000||count>130000-total)throw std::runtime_error("FPM triangle count");
                for(unsigned i=0;i<count;++i) {
                    std::array<std::array<float,3>,3> tri{};
                    for(auto& q:tri)for(auto& x:q)x=float(r.Real());
                    const auto mat=r.Read(1);if(mat>2)throw std::runtime_error("FPM class");
                    emit(tri,mat,0);
                }
            } else {
                for(int i=0;i<3;++i)if(r.Real()<=0)throw std::runtime_error("FPH model dimensions");
                std::array<int,3> d{};for(auto& a:d){a=int(r.Read(2));if(a<1||a>256)throw std::runtime_error("FPH grid dimensions");}
                const size_t volume=size_t(d[0])*d[1]*d[2];
                if(volume>2U*1024U*1024U||volume>8U*1024U*1024U-gridBudget)throw std::runtime_error("FPH grid budget");
                gridBudget+=volume;
                const auto count=r.Read(4);if(!count||count>volume)throw std::runtime_error("FPH voxel count");
                std::vector<uint8_t> grid(volume);
                auto index=[&](const std::array<int,3>& q){return (size_t(q[0])*d[1]+q[1])*d[2]+q[2];};
                auto sample=[&](const std::array<int,3>& q)->unsigned {
                    for(int i=0;i<3;++i)if(q[i]<0||q[i]>=d[i])return 0;
                    return grid[index(q)];
                };
                for(unsigned i=0;i<count;++i) {
                    std::array<int,3> q{};for(int a=0;a<3;++a){q[a]=int(r.Read(1));if(q[a]>=d[a])throw std::runtime_error("FPH voxel coordinate");}
                    const auto mat=r.Read(1),shade=r.Read(1);
                    if(mat>1||grid[index(q)])throw std::runtime_error("FPH voxel class/duplicate");
                    grid[index(q)]=uint8_t(1+mat*16+((shade/16)/shadeStep)*shadeStep+shadeStep/2);
                }
                for(int axis=0;axis<3;++axis)for(int sign:{-1,1}) {
                    const int a=(axis+1)%3,b=(axis+2)%3;
                    std::vector<uint8_t> mask(size_t(d[a])*d[b]);
                    for(int layer=0;layer<d[axis];++layer) {
                        for(int y=0;y<d[b];++y)for(int x=0;x<d[a];++x) {
                            std::array<int,3> q{};q[axis]=layer;q[a]=x;q[b]=y;
                            const auto id=sample(q);q[axis]+=sign;
                            mask[size_t(y)*d[a]+x]=uint8_t(sample(q)?0:id);
                        }
                        for(int y=0;y<d[b];++y)for(int x=0;x<d[a];++x) {
                            const auto id=mask[size_t(y)*d[a]+x];if(!id)continue;
                            int w=1,h=1;
                            while(x+w<d[a]&&mask[size_t(y)*d[a]+x+w]==id)++w;
                            for(;y+h<d[b];++h) {
                                bool match=true;for(int t=0;t<w;++t)if(mask[size_t(y+h)*d[a]+x+t]!=id){match=false;break;}
                                if(!match)break;
                            }
                            for(int yy=0;yy<h;++yy)for(int xx=0;xx<w;++xx)mask[size_t(y+yy)*d[a]+x+xx]=0;
                            auto point=[&](int u,int z){std::array<float,3> q{};q[axis]=float(layer+(sign>0));q[a]=float(u);q[b]=float(z);return q;};
                            auto p0=point(x,y),p1=point(x+w,y),p2=point(x+w,y+h),p3=point(x,y+h);
                            if(sign<0)std::swap(p1,p3);
                            emit({p0,p1,p2},(id-1)/16,id-1);emit({p0,p2,p3},(id-1)/16,id-1);
                        }
                    }
                }
            }
            if(!faces)throw std::runtime_error("FPH/FPM empty geometry");
            for(unsigned i=0;i<4;++i)v[countAt+i]=uint8_t(faces>>(8*i));
        }
        if(r.pos!=bytes.size())throw std::runtime_error("FPH/FPM trailing data");
        output=std::move(v);error.clear();return true;
    } catch(const std::exception& e){error=e.what();return false;}
}
// Prefer 16 shades; only coarsen shade grouping if the real voxel surface
// cannot fit the bounded indexed triangle ABI. Geometry occupancy is unchanged.
inline bool ConvertKayoHousePack(const std::vector<uint8_t>& bytes,std::vector<uint8_t>& output,std::string& error)
{
    for(unsigned step:{1u,2u,4u,8u,16u}) {
        if(ConvertKayoHousePackAtShadeStep(bytes,output,error,step))return true;
        if(!IsKayoHousePack(bytes)||bytes[2]!='H'||error!="FPH/FPM triangle budget")return false;
    }
    return false;
}
inline bool ParseKayoModelPack(const std::vector<uint8_t>& bytes,const TownVolumePalette& palette,
    ArchitectureCatalog& out,std::string& error,bool dusk=true)
{
    if(!IsKayoHousePack(bytes))return ParseKayoPack(bytes,palette,out,error,dusk);
    std::vector<uint8_t> fpl;
    return ConvertKayoHousePack(bytes,fpl,error)&&ParseKayoPack(fpl,palette,out,error,dusk);
}
// Prefer triangle geometry for the same model name, retaining independently
// supplied voxel models that have no matching triangle record.
inline bool MergeKayoHouseCatalogs(const std::vector<uint8_t>& voxels,const std::vector<uint8_t>& triangles,
    const TownVolumePalette& palette,ArchitectureCatalog& out,std::string& error)
{
    ArchitectureCatalog parsed,mesh;
    if(voxels.empty()&&triangles.empty()){error="No house data";return false;}
    std::string voxelError,meshError;
    const bool voxelOk=voxels.size()>=8&&!std::memcmp(voxels.data(),"FPH1",4)&&ParseKayoModelPack(voxels,palette,parsed,voxelError);
    const bool meshOk=triangles.size()>=8&&!std::memcmp(triangles.data(),"FPM1",4)&&ParseKayoModelPack(triangles,palette,mesh,meshError);
    if(!voxelOk)parsed.clear();
    if(!meshOk)mesh.clear();
    if(!voxelOk&&!meshOk){error="No valid house catalog: "+voxelError+" "+meshError;return false;}
    for(auto& m:mesh) {
        auto it=std::find_if(parsed.begin(),parsed.end(),[&](const auto& a){return a.name==m.name;});
        if(it==parsed.end())parsed.push_back(std::move(m));else *it=std::move(m);
    }
    if(parsed.empty()||parsed.size()>128){error="House catalog size";return false;}
    out=std::move(parsed);error.clear();return true;
}
inline bool SplitKayoModelPacks(const std::vector<uint8_t>& bytes,std::vector<std::vector<uint8_t>>& out)
{
    if(!IsKayoHousePack(bytes))return SplitKayoMeshes(bytes,out);
    std::vector<uint8_t> fpl;std::string error;
    return ConvertKayoHousePack(bytes,fpl,error)&&SplitKayoMeshes(fpl,out);
}
} // namespace devilution::first_person
