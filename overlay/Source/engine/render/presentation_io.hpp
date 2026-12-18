#pragma once

#include <array>
#include <cstdint>
#include <ostream>

namespace devilution::first_person {

// Observe operations at their actual call sites, separately from route
// decisions. SDL calls are submissions/attempts, not proof of display or
// physical bus traffic; successful Direct results have their own counter.
enum class PresentationIoKind : unsigned {
    CpuOutputBlit, SdlFrameUpload, SdlFrameCopy, SdlPresent,
    SdlWindowFull, SdlWindowRects, SdlShotReadback, SdlVideoBlit,
    SdlTouchTexture, SdlTouchSurface, CursorAssetScale,
    CpuTargetClear, CpuTargetBlit, VulkanDirect, VulkanHeld, Count
};
inline constexpr std::array<const char *, unsigned(PresentationIoKind::Count)> PresentationIoNames {
    "cpu_output_blit", "sdl_frame_upload", "sdl_frame_copy", "sdl_present",
    "sdl_window_full", "sdl_window_rects", "sdl_shot_readback", "sdl_video_blit",
    "sdl_touch_texture", "sdl_touch_surface", "cursor_asset_scale",
    "cpu_target_clear", "cpu_target_blit", "vulkan_direct", "vulkan_held"
};

inline uint64_t PresentationPayload(int width, int height, int bytesPerPixel)
{
    if (width <= 0 || height <= 0 || bytesPerPixel <= 0)
        return 0;
    return uint64_t(width) * uint64_t(height) * uint64_t(bytesPerPixel);
}

struct PresentationIoTotals {
    struct Counter { uint64_t calls = 0, bytes = 0; };
    std::array<std::array<Counter, PresentationIoNames.size()>, 2> modes {};
    void Add(bool requestedVulkan, PresentationIoKind kind, uint64_t bytes = 0)
    {
        const auto i = unsigned(kind);
        if (i >= PresentationIoNames.size()) return;
        auto &counter = modes[unsigned(requestedVulkan)][i];
        ++counter.calls;
        counter.bytes += bytes;
    }
    void Write(std::ostream &out) const
    {
        for (unsigned mode = 0; mode < modes.size(); ++mode)
            for (unsigned i = 0; i < PresentationIoNames.size(); ++i)
                out << "PRESENT_IO requested=" << (mode ? "vulkan" : "cpu")
                    << " operation=" << PresentationIoNames[i]
                    << " calls=" << modes[mode][i].calls
                    << " payload_bytes=" << modes[mode][i].bytes << '\n';
    }
};

#if defined(__ANDROID__) || defined(FP_WIN32_DIRECT)
void RecordPresentationIo(PresentationIoKind kind, uint64_t bytes = 0);
void ServicePresentationDiagnostics();
void RecordLoadingCheckpoint(const char *stage, bool awaitFirstFrame = false);
#else
inline void RecordPresentationIo(PresentationIoKind, uint64_t = 0) {}
inline void ServicePresentationDiagnostics() {}
inline void RecordLoadingCheckpoint(const char *, bool = false) {}
#endif

} // namespace devilution::first_person
