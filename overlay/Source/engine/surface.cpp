#include "engine/surface.hpp"
#include "engine/render/presentation_io.hpp"

#include <cstdint>
#include <cstring>

namespace devilution {

namespace {

template <bool SkipColorIndexZero>
void SurfaceBlit(const Surface &src, SDL_Rect srcRect, const Surface &dst, Point dstPosition)
{
	// We do not use `SDL_BlitSurface` here because the palettes may be different objects
	// and SDL would attempt to map them.

	dst.Clip(&srcRect, &dstPosition);
	if (srcRect.w <= 0 || srcRect.h <= 0)
		return;

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    auto &ui=first_person::NativeUiCapture;
    if(ui.Matches(dst)) {
        if(srcRect.x<0||srcRect.y<0||srcRect.x+srcRect.w>src.w()||srcRect.y+srcRect.h>src.h()){
            ui.frame.failed=true;return;
        }
        if(ui.Matches(src)){
            ui.Copy(dst,dstPosition.x,dstPosition.y,srcRect.w,srcRect.h,
                src.region.x+srcRect.x,src.region.y+srcRect.y,SkipColorIndexZero);
            return;
        }
        ui.Pixels(dst,dstPosition.x,dstPosition.y,srcRect.w,srcRect.h,false,[&](int x,int y){
            const auto c=*src.at(srcRect.x+x,srcRect.y+y);
            return uint16_t(SkipColorIndexZero&&c==0?0:256+c);
        });
        return;
    }
    // Reading the active GPU target back into an offscreen CPU asset is not
    // an ordinary native UI operation; fail closed if a new caller does it.
    if(ui.Matches(src)){ui.frame.failed=true;return;}
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    first_person::RecordPresentationIo(first_person::PresentationIoKind::CpuTargetBlit,
        first_person::PresentationPayload(srcRect.w, srcRect.h, 1));
#endif
	const std::uint8_t *srcBuf = src.at(srcRect.x, srcRect.y);
	const auto srcPitch = src.pitch();
	std::uint8_t *dstBuf = &dst[dstPosition];
	const auto dstPitch = dst.pitch();

	for (unsigned h = srcRect.h; h != 0; --h) {
		if (SkipColorIndexZero) {
			for (unsigned w = srcRect.w; w != 0; --w) {
				if (*srcBuf != 0)
					*dstBuf = *srcBuf;
				++srcBuf, ++dstBuf;
			}
			srcBuf += srcPitch - srcRect.w;
			dstBuf += dstPitch - srcRect.w;
		} else {
			std::memcpy(dstBuf, srcBuf, srcRect.w);
			srcBuf += srcPitch;
			dstBuf += dstPitch;
		}
	}
}

} // namespace

void Surface::BlitFrom(const Surface &src, SDL_Rect srcRect, Point targetPosition) const
{
	SurfaceBlit</*SkipColorIndexZero=*/false>(src, srcRect, *this, targetPosition);
}

void Surface::BlitFromSkipColorIndexZero(const Surface &src, SDL_Rect srcRect, Point targetPosition) const
{
	SurfaceBlit</*SkipColorIndexZero=*/true>(src, srcRect, *this, targetPosition);
}

} // namespace devilution
