#pragma once

#include <array>
#include <vector>

#include "engine/render/first_person_math.hpp"

namespace devilution::first_person {

struct MeshVertex {
	Vec2 position;
	double height;
	double u;
	double v;
};

inline double MeshDepth(const MeshVertex &vertex, Vec2 camera, Vec2 forward)
{
	const Vec2 delta = vertex.position - camera;
	return delta.x * forward.x + delta.y * forward.y;
}

// Clip before projection: stairs and roofs may cross the eye plane while walking.
inline std::vector<MeshVertex> ClipNearPlane(const std::array<MeshVertex, 3> &triangle, Vec2 camera, Vec2 forward, double nearClip = 0.04, double eye=0, double slope=0)
{
	std::vector<MeshVertex> result;
	MeshVertex previous = triangle.back();
	const auto basis=PerspectiveBasis::FromSlope(slope);
    const auto depthOf=[&](const MeshVertex& v){return basis.Depth(MeshDepth(v,camera,forward),eye-v.height);};
    double previousDepth = depthOf(previous);
	for (const MeshVertex &current : triangle) {
		const double depth = depthOf(current);
		if ((depth >= nearClip) != (previousDepth >= nearClip)) {
			const double t = (nearClip - previousDepth) / (depth - previousDepth);
			result.push_back({ previous.position + (current.position - previous.position) * t,
			    previous.height + (current.height - previous.height) * t,
			    previous.u + (current.u - previous.u) * t,
			    previous.v + (current.v - previous.v) * t });
		}
		if (depth >= nearClip) result.push_back(current);
		previous = current;
		previousDepth = depth;
	}
	return result;
}

} // namespace devilution::first_person
