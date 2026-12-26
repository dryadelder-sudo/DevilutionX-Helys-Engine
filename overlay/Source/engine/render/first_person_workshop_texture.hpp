#pragma once
#include "first_person_actor_workshop.hpp"

namespace devilution::first_person {

// Eight aligned local RGBA views, bottom-up, fixed 32x32. This is a private
// input sidecar, never a recipe or a distributed/generated fixture.
inline constexpr size_t WorkshopColorBytes=WorkshopMaskBytes*4;
using WorkshopColorViews=std::vector<uint8_t>;
using WorkshopPalette=std::array<std::array<uint8_t,3>,256>;
using WorkshopIndexedViews=std::array<std::array<uint8_t,WorkshopMaskSide*WorkshopMaskSide>,8>;

inline std::optional<WorkshopColorViews> WorkshopDecodeColors(std::string_view input,const WorkshopSeed &seed)
{
    if(!seed.Valid()||seed.masks.size()!=WorkshopMaskBytes||input.size()!=9+WorkshopColorBytes||input.substr(0,9)!="AWCOLOR1\n")return std::nullopt;
    input.remove_prefix(9);
    WorkshopColorViews colors(input.begin(),input.end());
    for(size_t i=0;i<seed.masks.size();++i)
        if((colors[4*i+3]>=128)!=bool(seed.masks[i]))return std::nullopt;
    return colors;
}
// Palette-quantize once, outside per-frame drawing. Extend foreground color
// to empty texels by nearest Manhattan distance (stable scan-order tie).
// This prevents cut surfaces from becoming transparent. It is an approximation
// for unseen surfaces, not true texture/visibility reconstruction.
inline WorkshopIndexedViews WorkshopBakeIndexed(const WorkshopColorViews &rgba,const WorkshopPalette &palette)
{
    WorkshopIndexedViews result{};
    if(rgba.size()!=WorkshopColorBytes)return result;
    constexpr int n=WorkshopMaskSide;
    for(int view=0;view<8;++view){
        auto &out=result[view];
        std::vector<int> solid;
        for(int p=0;p<n*n;++p){
            const auto o=size_t(view*n*n+p)*4;
            if(rgba[o+3]<128)continue;
            unsigned best=1;int distance=std::numeric_limits<int>::max();
            for(unsigned k=1;k<palette.size();++k){
                const int r=int(rgba[o])-palette[k][0],g=int(rgba[o+1])-palette[k][1],b=int(rgba[o+2])-palette[k][2];
                const int d=r*r+g*g+b*b;if(d<distance){distance=d;best=k;}
            }
            out[p]=uint8_t(best);solid.push_back(p);
        }
        for(int p=0;p<n*n;++p){
            if(out[p]||solid.empty())continue;
            int nearest=solid[0],distance=2*n;
            for(int q:solid){
                const int d=std::abs(p%n-q%n)+std::abs(p/n-q/n);
                if(d<distance){distance=d;nearest=q;}
            }
            out[p]=out[nearest];
        }
    }
    return result;
}
// Column axes match AWINPUT1. Camera is on (dy,-dx) side. Use cardinal
// view for cardinal vertical faces. No top/bottom view is available.
inline int WorkshopVerticalView(unsigned face)
{
    constexpr std::array<int,6> views{6,2,0,4,-1,-1};
    return face<views.size()?views[face]:-1;
}
inline std::array<double,2> WorkshopProjectedUv(const std::array<float,3> &v,int view)
{
    constexpr int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
    if(view<0||view>=8)return {.5,.5};
    const double u=.5+(v[0]*dx[view]+v[1]*dy[view])/(std::abs(dx[view])+std::abs(dy[view]));
    // Avoid wrap at the exact upper edge in the repeat-addressed sampler.
    return {std::clamp(u,0.,.99999),std::clamp(double(v[2]),0.,.99999)};
}
}
