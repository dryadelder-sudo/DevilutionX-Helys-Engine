/**
 * @file dx.cpp
 *
 * Implementation of functions setting up the graphics pipeline.
 */
#include "engine/dx.h"
#include "engine/render/first_person.hpp"

#include <chrono>

#include <cstdint>
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
#include <cstring>
#include <stdexcept>
#include <vector>
#ifdef __ANDROID__
#include <jni.h>
#ifdef USE_SDL3
#include <SDL3/SDL_system.h>
#else
#include <SDL_system.h>
#endif
#else
#include "utils/paths.h"
#include <ctime>
#endif
#endif

#ifdef USE_SDL3
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#else
#include <SDL.h>
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "controls/control_mode.hpp"
#include "controls/plrctrls.h"
#include "engine/render/primitive_render.hpp"
#include "headless_mode.hpp"
#include "init.hpp"
#include "options.h"
#include "utils/display.h"
#include "utils/log.hpp"
#include "utils/sdl_wrap.h"
#include "utils/static_vector.hpp"

#ifndef USE_SDL1
#include "controls/touch/renderers.h"
#endif

#ifdef __3DS__
#include <3ds.h>
#endif

namespace devilution {

int refreshDelay;
SDL_Renderer *renderer;
#ifndef USE_SDL1
SDLTextureUniquePtr texture;
#endif

/** Currently active palette */
SDLPaletteUniquePtr Palette;

/** 24-bit renderer texture surface */
SDLSurfaceUniquePtr RendererTextureSurface;

/** 8-bit surface that we render to */
SDL_Surface *PalSurface;
namespace {
SDLSurfaceUniquePtr PinnedPalSurface;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool ScreenshotRequested=false;
uint64_t SurfacePayload(const SDL_Surface *surface, const SDL_Rect *rect = nullptr)
{
    if (!surface) return 0;
#ifdef USE_SDL3
    const int bytesPerPixel = SDL_BYTESPERPIXEL(surface->format);
#else
    const int bytesPerPixel = surface->format->BytesPerPixel;
#endif
    return first_person::PresentationPayload(rect ? rect->w : surface->w,
        rect ? rect->h : surface->h, bytesPerPixel);
}
#endif

#ifndef USE_SDL1
constexpr size_t MaxDirtyRects = 16;
StaticVector<SDL_Rect, MaxDirtyRects> DirtyRects;
bool ForceFullUpdate;
const void *LastPresentedPixels;
#endif
} // namespace

/** Whether we render directly to the screen surface, i.e. `PalSurface == GetOutputSurface()` */
bool RenderDirectlyToOutputSurface;

namespace {

bool CanRenderDirectlyToOutputSurface()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    // Keep an indexed render target independent of Android's SDL output
    // surface, including when SDL can supply an 8-bit window surface.
    return false;
#elif defined(USE_SDL1)
#ifdef SDL1_FORCE_DIRECT_RENDER
	return true;
#else
	auto *outputSurface = GetOutputSurface();
	return ((outputSurface->flags & SDL_DOUBLEBUF) == SDL_DOUBLEBUF
	    && outputSurface->w == gnScreenWidth && outputSurface->h == gnScreenHeight
	    && outputSurface->format->BitsPerPixel == 8);
#endif
#else // !USE_SDL1
	if (renderer != nullptr) return false;
	SDL_Surface *outputSurface = GetOutputSurface();
	// Assumes double-buffering is available.
	return outputSurface->w == static_cast<int>(gnScreenWidth)
	    && outputSurface->h == static_cast<int>(gnScreenHeight)
	    && SDLC_SURFACE_BITSPERPIXEL(outputSurface) == 8;
#endif
}

/**
 * @brief Limit FPS to avoid high CPU load, use when v-sync isn't available
 */
void LimitFrameRate()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    const int labCap=FirstPersonGeometryLabFrameCap();
    if (labCap>=0) {
        using Clock=std::chrono::steady_clock;
        static Clock::time_point previous {};
        const auto now=Clock::now();
        if (labCap>0 && previous!=Clock::time_point {}) {
            const auto deadline=previous+std::chrono::microseconds(1000000/labCap);
            const auto remaining=std::chrono::duration_cast<std::chrono::milliseconds>(deadline-now).count();
            if (remaining>0) SDL_Delay(uint32_t(remaining));
        }
        previous=Clock::now();
        return;
    }
#endif
	if (*GetOptions().Graphics.frameRateControl != FrameRateControl::CPUSleep)
		return;
	static uint32_t frameDeadline;
	const uint32_t tc = SDL_GetTicks() * 1000;
	uint32_t v = 0;
	if (frameDeadline > tc) {
		v = tc % refreshDelay;
		#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        const auto start = std::chrono::steady_clock::now();
#endif
        SDL_Delay((v / 1000) + 1); // ceil
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        FirstPersonRecordFramePacing(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
#endif
	}
	frameDeadline = tc + v + refreshDelay;
}

} // namespace

void dx_init()
{
#ifndef USE_SDL1
	SDL_RaiseWindow(ghMainWnd);
	SDL_ShowWindow(ghMainWnd);
#endif

	Palette = SDLWrap::AllocPalette();
	palette_init();
	CreateBackBuffer();
}

Surface GlobalBackBuffer()
{
	return Surface(PalSurface, SDL_Rect { 0, 0, gnScreenWidth, gnScreenHeight });
}

void dx_cleanup()
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    ScreenshotRequested=false;
    FirstPersonStopDirectPresentation();
#endif
#ifndef USE_SDL1
	if (ghMainWnd != nullptr)
		SDL_HideWindow(ghMainWnd);
#endif

	PalSurface = nullptr;
	PinnedPalSurface = nullptr;
	Palette = nullptr;
	RendererTextureSurface = nullptr;
#ifndef USE_SDL1
	texture = nullptr;
	FreeVirtualGamepadTextures();
	if (*GetOptions().Graphics.upscale)
		SDL_DestroyRenderer(renderer);
#endif
	SDL_DestroyWindow(ghMainWnd);
}

void CreateBackBuffer()
{
	if (CanRenderDirectlyToOutputSurface()) {
		Log("{}", "Will render directly to the SDL output surface");
		PalSurface = GetOutputSurface();
		RenderDirectlyToOutputSurface = true;
	} else {
		PinnedPalSurface = SDLWrap::CreateRGBSurfaceWithFormat(
		    /*flags=*/0,
		    /*width=*/gnScreenWidth,
		    /*height=*/gnScreenHeight,
		    /*depth=*/8,
		    SDL_PIXELFORMAT_INDEX8);
		PalSurface = PinnedPalSurface.get();
	}

#if defined(USE_SDL3)
	if (!SDL_SetSurfacePalette(PalSurface, Palette.get())) ErrSdl();
#elif !defined(USE_SDL1)
	// In SDL2, `PalSurface` points to the global `palette`.
	if (SDL_SetSurfacePalette(PalSurface, Palette.get()) < 0)
		ErrSdl();
#else
	// In SDL1, `PalSurface` owns its palette and we must update it every
	// time the global `palette` is changed. No need to do anything here as
	// the global `palette` doesn't have any colors set yet.
#endif
}

void BltFast(SDL_Rect *srcRect, SDL_Rect *dstRect)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if(FirstPersonDirectFramePrepared() || FirstPersonVulkanOwnsOutput())return;
#endif
	if (RenderDirectlyToOutputSurface) {
#ifndef USE_SDL1
		// A null rect means the caller changed the entire surface.
		if (dstRect == nullptr || DirtyRects.size() == MaxDirtyRects)
			ForceFullUpdate = true;
		else
			DirtyRects.push_back(*dstRect);
#endif
		return;
	}
	Blit(PalSurface, srcRect, dstRect);
}

void Blit(SDL_Surface *src, SDL_Rect *srcRect, SDL_Rect *dstRect)
{
	if (HeadlessMode)
		return;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (FirstPersonVulkanOwnsOutput()) return;
#endif

	SDL_Surface *dst = GetOutputSurface();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    first_person::RecordPresentationIo(first_person::PresentationIoKind::CpuOutputBlit, SurfacePayload(src, srcRect));
#endif
#if defined(USE_SDL3)
	if (!SDL_BlitSurface(src, srcRect, dst, dstRect)) ErrSdl();
#elif !defined(USE_SDL1)
	if (SDL_BlitSurface(src, srcRect, dst, dstRect) < 0)
		ErrSdl();
#else
	if (!OutputRequiresScaling()) {
		if (SDL_BlitSurface(src, srcRect, dst, dstRect) < 0)
			ErrSdl();
		return;
	}

	SDL_Rect scaledDstRect;
	if (dstRect != NULL) {
		scaledDstRect = *dstRect;
		ScaleOutputRect(&scaledDstRect);
		dstRect = &scaledDstRect;
	}

	// Same pixel format: We can call BlitScaled directly.
	if (SDLBackport_PixelFormatFormatEq(src->format, dst->format)) {
		if (SDL_BlitScaled(src, srcRect, dst, dstRect) < 0)
			ErrSdl();
		return;
	}

	// If the surface has a color key, we must stretch first and can then call BlitSurface.
	if (SDL_HasColorKey(src)) {
		SDLSurfaceUniquePtr stretched = SDLWrap::CreateRGBSurface(SDL_SWSURFACE, dstRect->w, dstRect->h, src->format->BitsPerPixel,
		    src->format->Rmask, src->format->Gmask, src->format->BitsPerPixel, src->format->Amask);
		SDL_SetColorKey(stretched.get(), SDL_SRCCOLORKEY, src->format->colorkey);
		if (src->format->palette != NULL)
			SDL_SetPalette(stretched.get(), SDL_LOGPAL, src->format->palette->colors, 0, src->format->palette->ncolors);
		SDL_Rect stretched_rect = { 0, 0, dstRect->w, dstRect->h };
		if (SDL_SoftStretch(src, srcRect, stretched.get(), &stretched_rect) < 0
		    || SDL_BlitSurface(stretched.get(), &stretched_rect, dst, dstRect) < 0) {
			ErrSdl();
		}
		return;
	}

	// A surface with a non-output pixel format but without a color key needs scaling.
	// We can convert the format and then call BlitScaled.
	SDLSurfaceUniquePtr converted = SDLWrap::ConvertSurface(src, dst->format, 0);
	if (SDL_BlitScaled(converted.get(), srcRect, dst, dstRect) < 0)
		ErrSdl();
#endif
}

#ifndef USE_SDL1
namespace {

void UpdateOutputSurface()
{

	// Only do partial blitting if the output buffer is the same as last frame.
	const SDL_Surface *outputSurface = GetOutputSurface();
	const void *pixels = outputSurface != nullptr ? outputSurface->pixels : nullptr;
	const void *lastPixels = LastPresentedPixels;
	LastPresentedPixels = pixels;

	if (!ForceFullUpdate && !DirtyRects.empty() && pixels == lastPixels) {
		const int numRects = static_cast<int>(DirtyRects.size());
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        uint64_t payload = 0;
        for (const auto &rect : DirtyRects) payload += SurfacePayload(outputSurface, &rect);
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlWindowRects, payload);
#endif
#ifdef USE_SDL3
		const bool updated = SDL_UpdateWindowSurfaceRects(ghMainWnd, DirtyRects.data(), numRects);
#else
		const bool updated = SDL_UpdateWindowSurfaceRects(ghMainWnd, DirtyRects.data(), numRects) >= 0;
#endif
		DirtyRects.clear();
		if (!updated) ErrSdl();
		return;
	}
	DirtyRects.clear();
	ForceFullUpdate = false;
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlWindowFull, SurfacePayload(outputSurface));
#endif

#ifdef USE_SDL3
	if (!SDL_UpdateWindowSurface(ghMainWnd)) ErrSdl();
#else
	if (SDL_UpdateWindowSurface(ghMainWnd) <= -1) ErrSdl();
#endif
}

} // namespace
#endif

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void RequestInGameScreenshot()
{
    ScreenshotRequested=true;
}

namespace {
void SaveScreenshotPixels(int width,int height,const std::vector<uint32_t>& pixels)
{
#ifdef __ANDROID__
#ifdef USE_SDL3
    auto *env=static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
    auto activity=static_cast<jobject>(SDL_GetAndroidActivity());
#else
    auto *env=static_cast<JNIEnv *>(SDL_AndroidGetJNIEnv());
    auto activity=static_cast<jobject>(SDL_AndroidGetActivity());
#endif
    if(!env||!activity) { LogError("SHOT: Android activity unavailable"); return; }
    jclass cls=env->GetObjectClass(activity);
    jmethodID method=cls&&!env->ExceptionCheck()
        ?env->GetMethodID(cls,"saveInGameScreenshot","(II[I)V"):nullptr;
    jintArray array=nullptr;
    if(method&&!env->ExceptionCheck()) {
        array=env->NewIntArray(static_cast<jsize>(pixels.size()));
        if(array&&!env->ExceptionCheck()) {
            env->SetIntArrayRegion(array,0,static_cast<jsize>(pixels.size()),reinterpret_cast<const jint *>(pixels.data()));
            if(!env->ExceptionCheck())
                env->CallVoidMethod(activity,method,static_cast<jint>(width),static_cast<jint>(height),array);
        }
    }
    if(env->ExceptionCheck()) {
        env->ExceptionClear();
        LogError("SHOT: screenshot export JNI failed");
    } else if(!method||!array) LogError("SHOT: screenshot export unavailable");
    if(array)env->DeleteLocalRef(array);
    if(cls)env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
#else
    const auto name=paths::PrefPath()+"helys-shot-"+std::to_string(std::time(nullptr))+"-"+std::to_string(SDL_GetTicks())+".bmp";
    SDLSurfaceUniquePtr image(SDL_CreateRGBSurfaceWithFormatFrom(const_cast<uint32_t *>(pixels.data()),
        width,height,32,width*4,SDL_PIXELFORMAT_ARGB8888));
    if (!image || SDL_SaveBMP(image.get(),name.c_str())!=0) LogError("SHOT: {}",SDL_GetError());
    else Log("Screenshot saved at {}",name);
#endif
}

size_t ScreenshotPixelCount(int width,int height)
{
    if(width<=0||height<=0||uint64_t(width)*uint64_t(height)>12000000)
        throw std::runtime_error("Invalid screenshot dimensions");
    return size_t(width)*size_t(height);
}

void CaptureScreenshot(SDL_Surface *surface,SDL_Renderer *currentRenderer)
{
    if(!ScreenshotRequested)return;
    ScreenshotRequested=false;
    try {
        int width=0,height=0;
        std::vector<uint32_t> pixels;
#ifndef USE_SDL3
        if(currentRenderer) {
            if(SDL_GetRendererOutputSize(currentRenderer,&width,&height)<0)
                throw std::runtime_error(SDL_GetError());
            pixels.resize(ScreenshotPixelCount(width,height));
            first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlShotReadback,
                first_person::PresentationPayload(width, height, 4));
            if(SDL_RenderReadPixels(currentRenderer,nullptr,SDL_PIXELFORMAT_ARGB8888,
                pixels.data(),width*int(sizeof(uint32_t)))<0)
                throw std::runtime_error(SDL_GetError());
        } else
#endif
        {
#ifdef USE_SDL3
            SDLSurfaceUniquePtr readback;
            if(currentRenderer) {
                readback.reset(SDL_RenderReadPixels(currentRenderer,nullptr));
                if(!readback)throw std::runtime_error(SDL_GetError());
                surface=readback.get();
                first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlShotReadback, SurfacePayload(surface));
            }
#endif
            if(!surface)throw std::runtime_error("No screenshot surface");
            width=surface->w;height=surface->h;
            pixels.resize(ScreenshotPixelCount(width,height));
#ifdef USE_SDL3
            SDLSurfaceUniquePtr converted(SDL_ConvertSurface(surface,SDL_PIXELFORMAT_ARGB8888));
#else
            SDLSurfaceUniquePtr converted(SDL_ConvertSurfaceFormat(surface,SDL_PIXELFORMAT_ARGB8888,0));
#endif
            if(!converted)throw std::runtime_error(SDL_GetError());
            const bool lock=SDL_MUSTLOCK(converted.get());
            if(lock) {
#ifdef USE_SDL3
                if(!SDL_LockSurface(converted.get()))throw std::runtime_error(SDL_GetError());
#else
                if(SDL_LockSurface(converted.get())<0)throw std::runtime_error(SDL_GetError());
#endif
            }
            const auto *source=static_cast<const uint8_t *>(converted->pixels);
            for(int y=0;y<height;++y)
                std::memcpy(pixels.data()+size_t(y)*width,source+size_t(y)*converted->pitch,size_t(width)*sizeof(uint32_t));
            if(lock)SDL_UnlockSurface(converted.get());
        }
        for(auto &pixel:pixels)pixel|=uint32_t(0xff000000u);
        SaveScreenshotPixels(width,height,pixels);
    } catch(const std::exception &error) {
        LogError("SHOT: {}",error.what());
    } catch(...) {
        LogError("SHOT: capture failed");
    }
}
} // namespace
#endif

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
bool TryPresentIndexedMenu(const Surface &surface, void (*draw)(void *), void *context, bool loading)
{
    std::vector<uint32_t> shot;
    int w=0,h=0;
    if (!PresentIndexedMenuFrame(surface, draw, context, loading, ScreenshotRequested, &shot, &w, &h))
        return false;
    if (!shot.empty()) {
        ScreenshotRequested=false;
        std::vector<uint32_t> pixels(shot.begin(),shot.end());
        SaveScreenshotPixels(w,h,pixels);
    }
    LimitFrameRate();
    return true;
}
#endif

void RenderPresent(bool preserveIndexedMenuRequest)
{
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    if (!preserveIndexedMenuRequest)
        EndIndexedMenuPresentation();
#else
    (void)preserveIndexedMenuRequest;
#endif
	if (HeadlessMode)
		return;

	if (!gbActive) {
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        ScreenshotRequested=false;
        FirstPersonStopDirectPresentation();
#endif
#ifdef __EMSCRIPTEN__
		// Just yield to browser when inactive instead of blocking
		emscripten_sleep(1);
#else
		LimitFrameRate();
#endif
		return;
	}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
    {
        std::vector<uint32_t> shot;
        int w=0,h=0;
        if(FirstPersonPresentDirect(ScreenshotRequested,shot,w,h)) {
            if(!shot.empty()) {
                ScreenshotRequested=false;
                std::vector<uint32_t> pixels(shot.begin(),shot.end());
                SaveScreenshotPixels(w,h,pixels);
            }
            first_person::ServicePresentationDiagnostics();
            LimitFrameRate();
            return;
        }
    }
    // Final boundary: no SDL output is permitted for an ordinary Vulkan
    // session, even if a legacy producer bypassed command preparation.
    if (FirstPersonVulkanOwnsOutput()) return;
#endif
    SDL_Surface *surface = GetOutputSurface();
#ifndef USE_SDL1
	if (renderer != nullptr) {
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlFrameUpload, SurfacePayload(surface));
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlFrameCopy);
#endif
#ifdef USE_SDL3
		if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255)) ErrSdl();
		if (!SDL_RenderClear(renderer)) ErrSdl();
		if (!SDL_UpdateTexture(texture.get(), nullptr, surface->pixels, surface->pitch)) ErrSdl();
		if (!SDL_RenderTexture(renderer, texture.get(), nullptr, nullptr)) ErrSdl();
#else
		if (SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) <= -1) ErrSdl();
		if (SDL_RenderClear(renderer) <= -1) ErrSdl();
		if (SDL_UpdateTexture(texture.get(), nullptr, surface->pixels, surface->pitch) <= -1) ErrSdl();
		if (SDL_RenderCopy(renderer, texture.get(), nullptr, nullptr) <= -1) ErrSdl();
#endif

		if (ControlMode == ControlTypes::VirtualGamepad) {
			RenderVirtualGamepad(renderer);
		}
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        CaptureScreenshot(surface,renderer);
#endif
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::RecordPresentationIo(first_person::PresentationIoKind::SdlPresent);
#endif
		SDL_RenderPresent(renderer);
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::ServicePresentationDiagnostics();
#endif

#ifdef __EMSCRIPTEN__
		// TODO: Refactor to use emscripten_set_main_loop or requestAnimationFrame instead.
		// For now, yield to browser to allow rendering via ASYNCIFY sleep.
		emscripten_sleep(1);
#endif

		if (*GetOptions().Graphics.frameRateControl != FrameRateControl::VerticalSync) {
			LimitFrameRate();
		}
	} else {
		if (ControlMode == ControlTypes::VirtualGamepad) {
			RenderVirtualGamepad(surface);
		}

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        CaptureScreenshot(surface,nullptr);
#endif
		UpdateOutputSurface();
#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
        first_person::ServicePresentationDiagnostics();
#endif

		if (RenderDirectlyToOutputSurface)
			PalSurface = GetOutputSurface();
		LimitFrameRate();
	}
#else
	if (SDL_Flip(surface) <= -1) {
		ErrSdl();
	}
	if (RenderDirectlyToOutputSurface)
		PalSurface = GetOutputSurface();
	LimitFrameRate();
#endif
}

} // namespace devilution
