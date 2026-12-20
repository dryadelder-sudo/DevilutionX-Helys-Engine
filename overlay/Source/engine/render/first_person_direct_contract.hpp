#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace devilution::first_person {
// Manual QA controls are process-local. Ordinary and multiplayer sessions
// always run normally regardless of any stale diagnostic state.
enum class QaPauseMode : uint8_t { Running, Actors, All };
struct QaPauseState {
    QaPauseMode mode=QaPauseMode::Running;
    bool step=false;
    void Reset(){mode=QaPauseMode::Running;step=false;}
    void ToggleActors(){mode=mode==QaPauseMode::Actors?QaPauseMode::Running:QaPauseMode::Actors;step=false;}
    void ToggleAll(){mode=mode==QaPauseMode::All?QaPauseMode::Running:QaPauseMode::All;step=false;}
    void StepActors(){mode=QaPauseMode::Actors;step=true;}
    bool WorldPaused(bool isolated,bool multiplayer) const {return isolated&&!multiplayer&&mode==QaPauseMode::All;}
    bool ActorsFrozen(bool isolated,bool multiplayer) const {return isolated&&!multiplayer&&mode!=QaPauseMode::Running;}
    bool AllowActorTick(bool isolated,bool multiplayer) {
        if(!isolated||multiplayer||mode==QaPauseMode::Running)return true;
        if(mode==QaPauseMode::All||!step)return false;
        step=false;return true;
    }
};
inline bool QaIsoAllowed(bool gpu,bool multiplayer,bool automaticQa,bool geometryBusy)
{
    return gpu&&!multiplayer&&!automaticQa&&!geometryBusy;
}
// A producer advertises whether its complete frame can be rendered by Vulkan.
// Surface readiness only selects the presentation route for a capable producer.
enum class RenderRequest { Cpu, Vulkan };
enum class RenderRoute { CpuManual, CpuUnported, CpuSurfaceWait, CpuVulkanFailed, VulkanDirect, ExplicitBridge, VulkanSurfaceWait, VulkanRetry, VulkanUnported, Count };

struct RendererFrameState {
    struct Decision {
        RenderRoute route;
        bool startedWait;
        bool resumedDirect;
    };

    Decision Observe(RenderRequest request, bool capable, bool surfaceReady, bool explicitBridge=false)
    {
        const auto leaveWait = [&](RenderRoute route) {
            waiting_ = false;
            return Decision {route, false, false};
        };
        if (request == RenderRequest::Cpu) return leaveWait(RenderRoute::CpuManual);
        if (failed_) return leaveWait(RenderRoute::VulkanRetry);
        if (explicitBridge) return leaveWait(RenderRoute::ExplicitBridge);
        if (!capable) return leaveWait(RenderRoute::VulkanUnported);
        const bool wasWaiting = waiting_;
        waiting_ = !surfaceReady;
        if (waiting_) return {RenderRoute::VulkanSurfaceWait, !wasWaiting, false};
        return {RenderRoute::VulkanDirect, false, wasWaiting};
    }

    void ResetSurface() { waiting_ = false; }
    void MarkFailed() { failed_ = true; ResetSurface(); }
    void Retry() { failed_ = false; ResetSurface(); }
    bool Failed() const { return failed_; }

private:
    bool waiting_ = false;
    bool failed_ = false;
};
struct DirectRect { unsigned x,y,w,h; };
inline DirectRect DirectPresentationRect(unsigned w,unsigned h,unsigned logicalW,unsigned logicalH,bool integer)
{
    if(!w||!h||!logicalW||!logicalH)throw std::runtime_error("Empty presentation extent");
    double scale=std::min(double(w)/logicalW,double(h)/logicalH);
    if(integer&&scale>=1)scale=std::floor(scale);
    const unsigned dw=std::min(w,std::max(1U,unsigned(std::round(logicalW*scale))));
    const unsigned dh=std::min(h,std::max(1U,unsigned(std::round(logicalH*scale))));
    return {(w-dw)/2,(h-dh)/2,dw,dh};
}
// TL, TR, BR, BL in logical pixel space, using the native item pivot.
inline std::array<std::array<float,2>,4> DirectItemCorners(double cx,double cy,
    double w,double h,double scale,double angle,double sourcePivotY)
{
    const double cs=std::cos(angle),sn=std::sin(angle);
    std::array<std::array<float,2>,4> result{};
    const std::array<std::array<double,2>,4> uv{{{0,0},{w,0},{w,h},{0,h}}};
    for(size_t i=0;i<uv.size();++i) {
        const double x=(uv[i][0]-w*0.5)*scale;
        const double y=(uv[i][1]-sourcePivotY)*scale;
        result[i]={float(cx+x*cs-y*sn),float(cy+x*sn+y*cs)};
    }
    return result;
}
inline uint32_t DirectRgba(uint8_t r,uint8_t g,uint8_t b,uint8_t a=255)
{
    return uint32_t(r)|(uint32_t(g)<<8)|(uint32_t(b)<<16)|(uint32_t(a)<<24);
}
// Convert straight-alpha asset texels to the Vulkan ONE/ONE_MINUS_SRC_ALPHA blend contract.
inline uint32_t DirectPremultiply(uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
    const auto channel=[a](uint8_t c){return uint8_t((unsigned(c)*a+127)/255);};
    return DirectRgba(channel(r),channel(g),channel(b),a);
}
// RGB already premultiplied by alpha. Used for native translucent rectangles.
inline uint32_t DirectHalfOver(uint32_t previous,uint8_t r,uint8_t g,uint8_t b)
{
    const auto channel=[&](uint8_t c,unsigned shift) {
        return uint8_t((uint32_t(c)*128+((previous>>shift)&255)*127+127)/255);
    };
    return DirectRgba(channel(r,0),channel(g,8),channel(b,16),
        uint8_t(128+(((previous>>24)&255)*127+127)/255));
}
} // namespace devilution::first_person
