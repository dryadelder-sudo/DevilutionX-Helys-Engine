#pragma once
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace devilution::first_person {

// 2D reference is an independent switch. Switching 3D perspective while
// in 2D changes only the remembered preference.
struct ViewSelection { bool fps=false, iso=false, preferIso=false; };
inline ViewSelection Switch3DCamera(ViewSelection v, bool isoAllowed)
{
    if(!isoAllowed&&!v.iso)return v;
    const bool active=v.fps||v.iso;
    v.preferIso=active?v.fps:!v.preferIso;
    if(active){v.fps=!v.preferIso;v.iso=v.preferIso;}
    return v;
}
inline ViewSelection ToggleLegacyView(ViewSelection v, bool isoAllowed)
{
    if(v.fps||v.iso) {
        v.preferIso=v.iso;
        v.fps=v.iso=false;
    } else {
        v.iso=v.preferIso&&isoAllowed;
        v.fps=!v.iso;
    }
    return v;
}
// World yaw 0 is +X (native SouthEast); native South is +X,+Y.
// Bound ties consistently to the increasing world-angle sector.
inline constexpr double FacingStep=0.78539816339744830962;
inline unsigned FacingSector(double yaw)
{
    if(!std::isfinite(yaw))return 0;
    double angle=std::fmod(yaw,8*FacingStep);
    if(angle<0)angle+=8*FacingStep;
    return unsigned(std::floor(angle/FacingStep+.5+1e-12))%8;
}
inline double FacingYaw(unsigned nativeDirection)
{
    return double((nativeDirection+1)%8)*FacingStep;
}
inline unsigned NativeFacing(double yaw) { return (FacingSector(yaw)+7)%8; }

// JNI supplies normalized left/right cutout insets in 1/10000 units,
// packed as two unsigned 16-bit integers. Round up in logical UI pixels.
struct EditorSafeArea { int left=0,right=0; };
inline EditorSafeArea EditorCutoutArea(uint32_t packed,int width)
{
    if(width<=0)return {};
    const auto pixels=[width](uint32_t fraction) {
        return int((int64_t(std::min(fraction,10000u))*width+9999)/10000);
    };
    return {pixels(packed>>16),pixels(packed&65535u)};
}

} // namespace devilution::first_person
