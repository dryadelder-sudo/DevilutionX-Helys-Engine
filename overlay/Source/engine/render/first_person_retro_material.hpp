#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

namespace devilution::first_person {

// Independently authored procedural masonry. Only the frequency of local
// palette indices is consulted, never the source artwork's spatial layout.
struct RetroMasonry {
    std::array<uint8_t,64*128> wall {};
    std::array<uint8_t,64*64> ceiling {};
};

inline uint32_t RetroMaterialHash(unsigned x,unsigned y,unsigned seed)
{
    uint32_t n=uint32_t(x)*0x9e3779b9U ^ uint32_t(y)*0x85ebca6bU ^ uint32_t(seed)*0xc2b2ae35U;
    n ^= n >> 16;
    n *= 0x7feb352dU;
    n ^= n >> 15;
    n *= 0x846ca68bU;
    return n ^ (n >> 16);
}

// These are a new, stylized stone pattern, not a reconstruction of any
// supplied texture/model. The bounded palette keeps each tileset coherent.
template<class ShadePixel>
RetroMasonry MakeRetroMasonry(const std::array<uint8_t,64*128> &paletteSample,ShadePixel shade)
{
    std::array<unsigned,256> frequency {};
    for(uint8_t index:paletteSample) if(index!=0) ++frequency[index];
    std::array<uint8_t,4> tones {};
    for(auto &tone:tones) {
        unsigned best=1;
        for(unsigned i=2;i<frequency.size();++i)
            if(frequency[i]>frequency[best]) best=i;
        tone=frequency[best] ? uint8_t(best) : tones[0];
        if(!tone) tone=1; // absent source art does not create transparent holes
        frequency[best]=0;
    }
    const auto tile=[&](unsigned x,unsigned y,bool ceiling)->uint8_t {
        // Wall: staggered, alternately narrow and wide ashlar courses.
        // Ceiling: a distinct two-dimensional offset slab layout.
        const unsigned course=y/16;
        const unsigned width=ceiling?16:(course%3==1?32:16);
        const unsigned shifted=(x+(course%2)*8)%64;
        const unsigned bx=shifted/width, localX=shifted%width, localY=y%16;
        const unsigned seed=ceiling?29:11;
        const auto block=RetroMaterialHash(bx,course,seed);
        const auto grain=RetroMaterialHash(x/2,y/2,seed+7);
        // Prefer the dominant tone, with restrained block-to-block variation.
        const auto base=tones[(block%7<4)?0:1+block%3];
        int dark=0;
        if(localX==0||localY==0) dark=5; // recessed mortar
        else if(localX==1||localY==1) dark=2; // bevel
        else if(localX==width-1||localY==15) dark=3;
        else dark=int((grain>>4)%5==0)+int(block%6==0);
        const uint8_t shaded=shade(base,dark);
        return shaded ? shaded : base;
    };
    RetroMasonry result;
    for(unsigned y=0;y<128;++y) for(unsigned x=0;x<64;++x) result.wall[y*64+x]=tile(x,y,false);
    for(unsigned y=0;y<64;++y) for(unsigned x=0;x<64;++x) result.ceiling[y*64+x]=tile(x,y,true);
    return result;
}

// A thin decorative band remains entirely in the solid part of an opening
// and is bounded by the surrounding wall and ceiling. No collision changes.
inline double RetroArchBandRadius(double inner,double outer,double spring,double rise,double roomHeight)
{
    if(inner<=0||outer<=inner||rise<=0||roomHeight-spring-rise<=1e-6) return inner;
    const double ceilingLimit=inner*(roomHeight-spring)/rise;
    return std::max(inner,std::min({outer,inner+0.075,ceilingLimit}));
}

} // namespace devilution::first_person
