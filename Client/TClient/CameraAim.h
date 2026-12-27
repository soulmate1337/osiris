#pragma once
#include <cmath>

namespace CameraAim
{
	struct Hit
	{
		float gap;   // angular miss (tangent), zero for a direct hit
		float depth;
		bool betterThan(const Hit& other) const
		{
			return gap < other.gap || (gap == other.gap && depth < other.depth);
		}
	};

	// Closest points on the unit view ray and a vertical capsule axis.
	// Coordinates are relative to the camera. No model or label picking.
	inline Hit measure(float x, float y, float z, float height, float radius,
		float dx, float dy, float dz)
	{
		const float horizontal = dx*dx + dz*dz;
		const float along = x*dx + z*dz;
		if (radius > height * .5f) radius = height * .5f;
		float axis = horizontal > .000001f ? dy * along / horizontal : 0.f;
		if (axis < y + radius) axis = y + radius;
		if (axis > y + height - radius) axis = y + height - radius;

		const float depth = along + axis*dy;
		if (depth <= 0.f) return {1.f, -1.f};
		x -= depth*dx;
		axis -= depth*dy;
		z -= depth*dz;
		const float d2 = x*x + axis*axis + z*z;
		if (d2 <= radius*radius)
			return {0.f, depth - std::sqrt(radius*radius - d2)};
		return {(std::sqrt(d2) - radius) / depth, depth};
	}
}
