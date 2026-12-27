#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace devilution::first_person {

constexpr double Pi = 3.14159265358979323846;
constexpr double FarPlane = 32.0;
inline double PlaneScale = std::tan(110.0 * Pi / 360.0); // Horizontal FOV; changed only on the game thread.
inline double PlaneScaleForFov(int degrees)
{
	return std::tan(std::clamp(degrees, 60, 140) * Pi / 360.0);
}
// Pitch is stored as the center ray's slope for native gameplay traces.
// Input rotates by angular delta; projection rotates the complete camera basis.
inline constexpr double MaxLookAngle=85.0*Pi/180.0;
inline constexpr double MaxLookPitch=11.43005230276134;
inline double ClampLookPitch(double pitch) { return std::clamp(pitch, -MaxLookPitch, MaxLookPitch); }
inline double AddLookPitch(double pitch,double radians)
{
    return std::tan(std::clamp(std::atan(ClampLookPitch(pitch))+radians,-MaxLookAngle,MaxLookAngle));
}
inline double TouchLookPitch(double pitch, double dy)
{
    return AddLookPitch(pitch,-std::clamp(dy,-.15,.15)*2.5);
}
struct PerspectiveBasis {
    double cosine=1,sine=0;
    static PerspectiveBasis FromSlope(double slope) {
        const double c=1./std::hypot(1.,slope);return {c,slope*c};
    }
    double Depth(double forward,double down) const {return cosine*forward-sine*down;}
    double Down(double forward,double down) const {return sine*forward+cosine*down;}
};

struct Vec2 {
	double x;
	double y;
	Vec2 operator+(Vec2 b) const { return { x + b.x, y + b.y }; }
	Vec2 operator-(Vec2 b) const { return { x - b.x, y - b.y }; }
	Vec2 operator*(double n) const { return { x * n, y * n }; }
};

inline Vec2 Forward(double yaw) { return { std::cos(yaw), std::sin(yaw) }; }
inline Vec2 Right(double yaw) { return { -std::sin(yaw), std::cos(yaw) }; }
inline Vec2 FromScreenOffset(double x, double y) { return { x / 64.0 + y / 32.0, y / 32.0 - x / 64.0 }; }
inline int Tile(double value) { return static_cast<int>(std::floor(value)); }

struct RayHit {
	int x = 0;
	int y = 0;
	double distance = FarPlane;
	double u = 0;
	bool side = false;
	bool hit = false;
};

// DDA distances are measured along the camera's forward vector: no fisheye correction needed.
template <typename Solid>
RayHit CastRay(Vec2 origin, Vec2 ray, Solid solid)
{
	RayHit result;
	result.x = Tile(origin.x);
	result.y = Tile(origin.y);
	const double dx = ray.x == 0 ? std::numeric_limits<double>::infinity() : std::abs(1 / ray.x);
	const double dy = ray.y == 0 ? std::numeric_limits<double>::infinity() : std::abs(1 / ray.y);
	const int sx = ray.x < 0 ? -1 : 1;
	const int sy = ray.y < 0 ? -1 : 1;
	double tx = (ray.x < 0 ? origin.x - result.x : result.x + 1 - origin.x) * dx;
	double ty = (ray.y < 0 ? origin.y - result.y : result.y + 1 - origin.y) * dy;
	for (int i = 0; i < 128; ++i) {
		if (tx < ty) {
			result.x += sx;
			result.distance = tx;
			tx += dx;
			result.side = false;
		} else {
			result.y += sy;
			result.distance = ty;
			ty += dy;
			result.side = true;
		}
		if (result.distance > FarPlane) {
			result.distance = FarPlane;
			break;
		}
		if (solid(result.x, result.y)) {
			result.hit = true;
			double u = result.side ? origin.x + ray.x * result.distance : origin.y + ray.y * result.distance;
			result.u = u - std::floor(u);
			if ((!result.side && ray.x > 0) || (result.side && ray.y < 0))
				result.u = 1 - result.u;
			break;
		}
	}
	return result;
}

struct Projection {
	double depth;
	double lateral;
	double screenX;
};

// A door or counter may be solid in its own cell. That exception must not
// permit selecting an actor or loot through a different, nearer wall cell.
inline bool HasLineOfSight(const RayHit &occluder, double distance, int targetX, int targetY, bool allowSolidTarget = false)
{
	return !occluder.hit || occluder.distance + 0.01 >= distance
	    || (allowSolidTarget && occluder.x == targetX && occluder.y == targetY);
}

inline Projection Project(Vec2 origin, double yaw, Vec2 point, int width)
{
	const Vec2 delta = point - origin;
	const Vec2 f = Forward(yaw);
	const Vec2 r = Right(yaw);
	const double depth = delta.x * f.x + delta.y * f.y;
	const double lateral = delta.x * r.x + delta.y * r.y;
	return { depth, lateral, width * 0.5 + lateral * (width / (2 * PlaneScale)) / std::max(depth, 0.01) };
}

// Temporary melee range: full 5x5 Chebyshev mask, including all four corners.
// Aim uses continuous coordinates; do not clip diagonal cells by Euclidean radius.
inline bool FpsMeleeAim(Vec2 origin, double yaw, Vec2 target, int gridDistance)
{
    const Vec2 d = target - origin;
    const Vec2 f = Forward(yaw), r = Right(yaw);
    return gridDistance <= 2
        && d.x*f.x+d.y*f.y > 0 && std::abs(d.x*r.x+d.y*r.y) <= 0.45;
}

inline int StepComponent(double value) { return value > 0.3827 ? 1 : value < -0.3827 ? -1 : 0; }

// Diablo retains its authoritative tile movement. Error diffusion alternates
// adjacent steps to follow a continuous camera heading, instead of rounding
// every step to the same 45-degree direction. Never slide backwards.
template <typename CanMove>
Vec2 SteeredStep(Vec2 direction, Vec2 &error, CanMove canMove)
{
	const double scale = std::max(std::abs(direction.x), std::abs(direction.y));
	if (scale < 0.001) { error = { 0, 0 }; return { 0, 0 }; }
	const Vec2 desired = direction * (1 / scale);
	const Vec2 goal = desired + error;
	Vec2 best { 0, 0 };
	double bestScore = std::numeric_limits<double>::infinity();
	for (int x = -1; x <= 1; ++x) {
		for (int y = -1; y <= 1; ++y) {
			const double alignment = x * direction.x + y * direction.y;
			if ((x == 0 && y == 0) || alignment <= 0.05 || !canMove(x, y)) continue;
			// A secondary axis may be omitted; it must not oppose the input.
			if (x * direction.x < -0.001 || y * direction.y < -0.001) continue;
			const double score = (goal.x - x) * (goal.x - x) + (goal.y - y) * (goal.y - y)
			    + 0.05 * (1 - alignment / std::hypot(x, y));
			if (score < bestScore) { best = { static_cast<double>(x), static_cast<double>(y) }; bestScore = score; }
		}
	}
	if (best.x == 0 && best.y == 0) { error = { 0, 0 }; return best; }
	error = { std::clamp(goal.x - best.x, -0.5, 0.5), std::clamp(goal.y - best.y, -0.5, 0.5) };
	// Do not bank motion against a blocked wall and suddenly lurch at an exit.
	if (desired.x != 0 && !canMove(desired.x > 0 ? 1 : -1, 0)) error.x = 0;
	if (desired.y != 0 && !canMove(0, desired.y > 0 ? 1 : -1)) error.y = 0;
	return best;
}

// Inputs are SDL dead-zone-scaled thumbstick axes. Normalize diagonal
// magnitude to one; preserve partial throw and reject non-finite samples.
inline Vec2 ControllerMoveAxes(double x,double y)
{
    if (!std::isfinite(x) || !std::isfinite(y)) return {};
    x=std::clamp(x,-1.0,1.0);y=std::clamp(y,-1.0,1.0);
    const double length=std::hypot(x,y);
    return length>1 ? Vec2{x/length,y/length} : Vec2{x,y};
}
inline Vec2 ControllerLookDelta(double x,double y,uint32_t elapsedMs)
{
    const auto axes=ControllerMoveAxes(x,y);
    const double dt=std::min(elapsedMs,uint32_t{50})/1000.0;
    return {axes.x*2.7*dt,axes.y*0.85*dt};
}

inline Vec2 CameraMovement(double yaw, double forward, double sideways)
{
	return Forward(yaw) * forward + Right(yaw) * sideways;
}

// Read the actual direction of the virtual stick rather than quantizing it
// into eight digital directions before the existing tile steering algorithm.
inline Vec2 TouchStickMovement(double x, double y, double radius)
{
	if (radius <= 0 || std::hypot(x, y) <= radius * 0.16)
		return { 0, 0 };
	const double magnitude = std::hypot(x, y);
	const double strength = std::clamp((magnitude / radius - 0.16) / 0.84, 0.0, 1.0);
	return { -y / magnitude * strength, x / magnitude * strength }; // forward, sideways
}

} // namespace devilution::first_person
