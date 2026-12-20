#pragma once
#include "first_person_math.hpp"
namespace devilution::first_person {
// 2:1 dimetric ground diamond: fixed 45-degree azimuth, 30-degree elevation.
// Orthographic center is the native tile center; pixel scale matches the
// native map's 64x32 diamond (and 2x zoom). Depth is independent of perspective.
inline constexpr double IsoYaw = -3.0 * Pi / 4.0;
inline constexpr double IsoDown = .5;
inline constexpr double IsoHorizontal = .86602540378443864676;
inline constexpr double IsoTileFocal = 45.25483399593904156;
// Match the existing capture margin while using a consistent floating-point type.
inline int IsoCaptureRadius(int width, int height, double focal)
{
    return std::max(32, static_cast<int>(std::ceil(std::max(width * .5, static_cast<double>(height)) / focal)) + 4);
}
struct IsoClip { double x,y,z; };
inline IsoClip ProjectIso(Vec2 delta, double z, Vec2 forward, Vec2 right,
    double focal, double width, double height, double originX, double originY, double farPlane)
{
    const double d=delta.x*forward.x+delta.y*forward.y;
    const double side=delta.x*right.x+delta.y*right.y;
    return {2*(originX+side*focal)/width-1,
        2*(originY+(-d*IsoDown-z*IsoHorizontal)*focal)/height-1,
        .5+(d*IsoHorizontal-z*IsoDown)/(2*farPlane)};
}
inline Vec2 IsoGroundFromScreen(Vec2 screen,Vec2 origin,double focal,Vec2 camera)
{
    const auto f=Forward(IsoYaw), r=Right(IsoYaw);
    return camera+r*((screen.x-origin.x)/focal)-f*((screen.y-origin.y)/(focal*IsoDown));
}
}
