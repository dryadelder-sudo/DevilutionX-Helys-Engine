#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace devilution::two_fronts {
// Native body and backpack share a single pixel scale and ground anchor.
// Two authored layers per view: rear/far hardware, then the native body,
// then the visible near hardware. A wall still occludes the combined actor.
constexpr unsigned HelysThrusterFrame(unsigned direction,bool foreground)
{
    return (direction%8)*2+unsigned(foreground);
}
constexpr int HelysThrusterBottomOffset(int bodyHeight)
{
    return std::max(0,bodyHeight/4);
}
struct ThrusterImageView {
    const uint8_t* pixels=nullptr;
    int width=0,height=0;
    bool Valid() const { return pixels&&width>0&&height>0&&width<=1024&&height<=1024; }
};
struct ThrusterComposite {
    int width=0,height=0;
    std::vector<uint8_t> pixels;
};
inline ThrusterComposite ComposeHelysThrusters(ThrusterImageView body,ThrusterImageView back,ThrusterImageView front,const uint8_t* tint)
{
    if(!body.Valid()||!back.Valid()||!front.Valid())return {};
    const int offset=HelysThrusterBottomOffset(body.height);
    ThrusterComposite result;
    result.width=std::max({body.width,back.width,front.width});
    result.height=std::max({body.height,offset+back.height,offset+front.height});
    result.pixels.resize(size_t(result.width)*result.height);
    const auto draw=[&](ThrusterImageView layer,int bottom,const uint8_t* translation) {
        const int x0=(result.width-layer.width)/2,y0=result.height-bottom-layer.height;
        for(int y=0;y<layer.height;++y)for(int x=0;x<layer.width;++x) {
            const uint8_t color=layer.pixels[size_t(y)*layer.width+x];
            if(color)result.pixels[size_t(y+y0)*result.width+x+x0]=translation?translation[color]:color;
        }
    };
    draw(back,offset,nullptr);
    draw(body,0,tint);
    draw(front,offset,nullptr);
    return result;
}
} // namespace devilution::two_fronts
