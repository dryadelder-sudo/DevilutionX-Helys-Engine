#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "engine/render/first_person_world.hpp"

namespace devilution::first_person {

struct SoftwareMeshView {
    Vec2 camera;
    double yaw;
    double eyeHeight;
    double horizon;
    double focal;
    int height;
};

// Existing perspective-correct CPU triangle rasterizer, lifted out of
// the game renderer. Pixel format / palette lighting remain injected.
// No SDL, global camera, native dungeon state or game objects here.
template<class SurfaceType, class ShadePixel>
inline void RasterizeWorldTriangle(const SurfaceType &out,
    std::vector<float> &depths, const SoftwareMeshView &view,
    const WorldTriangle &triangle, ShadePixel shade)
{
    auto vertices=triangle.vertices;
    const auto *texture=triangle.material.pixels;
    const int textureWidth=triangle.material.width;
    const int textureHeight=triangle.material.height;
    const int light=triangle.material.light;
const auto polygon = ClipNearPlane(vertices, view.camera, Forward(view.yaw));
	for (size_t triangle = 1; triangle + 1 < polygon.size(); ++triangle) {
		vertices = { polygon[0], polygon[triangle], polygon[triangle + 1] };
		struct ScreenVertex { double x, y, reciprocal, u, v; };
		std::array<ScreenVertex, 3> screen;
		for (int i = 0; i < 3; ++i) {
			const auto p = Project(view.camera, view.yaw, vertices[i].position, out.w());
			screen[i] = { p.screenX, view.horizon + (view.eyeHeight - vertices[i].height) * view.focal / p.depth, 1 / p.depth, vertices[i].u / p.depth, vertices[i].v / p.depth };
		}
		const auto edge = [](const ScreenVertex &a, const ScreenVertex &b, double x, double y) { return (x - a.x) * (b.y - a.y) - (y - a.y) * (b.x - a.x); };
		const double area = edge(screen[0], screen[1], screen[2].x, screen[2].y);
		if (std::abs(area) < 0.001) continue;
		const int left = std::max(0, static_cast<int>(std::floor(std::min({ screen[0].x, screen[1].x, screen[2].x }))));
		const int right = std::min(out.w() - 1, static_cast<int>(std::ceil(std::max({ screen[0].x, screen[1].x, screen[2].x }))));
		const int top = std::max(0, static_cast<int>(std::floor(std::min({ screen[0].y, screen[1].y, screen[2].y }))));
		const int bottom = std::min(view.height - 1, static_cast<int>(std::ceil(std::max({ screen[0].y, screen[1].y, screen[2].y }))));
		for (int y = top; y <= bottom; ++y)
			for (int x = left; x <= right; ++x) {
				const double a = edge(screen[1], screen[2], x + 0.5, y + 0.5) / area;
				const double b = edge(screen[2], screen[0], x + 0.5, y + 0.5) / area;
				const double c = 1 - a - b;
				if (a < -0.00001 || b < -0.00001 || c < -0.00001) continue;
				const double reciprocal = a * screen[0].reciprocal + b * screen[1].reciprocal + c * screen[2].reciprocal;
				if (reciprocal <= 0) continue;
				const double depth = 1 / reciprocal;
				if (depth > FarPlane || depth > depths[y * out.w() + x] + 0.001) continue;
				const double u = (a * screen[0].u + b * screen[1].u + c * screen[2].u) * depth;
				const double v = (a * screen[0].v + b * screen[1].v + c * screen[2].v) * depth;
				const int sx = (Tile(u * textureWidth) % textureWidth + textureWidth) % textureWidth;
				const int sy = (Tile(v * textureHeight) % textureHeight + textureHeight) % textureHeight;
				const uint8_t color = texture[sy * textureWidth + sx];
				if (color == 0) continue;
				out[{ x, y }] = shade(color, light);
				depths[y * out.w() + x] = static_cast<float>(depth);
			}
	}
}
} // namespace devilution::first_person
