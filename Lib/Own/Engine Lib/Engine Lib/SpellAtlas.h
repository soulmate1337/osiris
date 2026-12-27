#pragma once
#include <cmath>

namespace SpellFX
{
	// A looping 4x4 atlas of advected wisps. Generated once on device creation.
	constexpr int tile = 48;
	constexpr int atlasSize = tile * 4;
	inline void makeAtlas(unsigned char* pixels)
	{
		for (int frame = 0; frame < 16; ++frame)
		{
			const float t = float(frame) * .39269908f;
			for (int y = 0; y < tile; ++y)
				for (int x = 0; x < tile; ++x)
				{
					const float u = float(x) * 2.f / (tile - 1) - 1.f;
					const float v = float(y) * 2.f / (tile - 1) - 1.f;
					const float r2 = u*u + v*v;
					const float warp = .19f * sinf(6.f*v - t + 2.f*u) + .1f * sinf(11.f*u + 2.f*t);
					const float wave = .5f + .25f * sinf(13.f*(u+warp) + 3.f*t)
						+ .15f * sinf(18.f*v + 5.f*warp - 4.f*t) + .1f * cosf(29.f*u - 13.f*v + t);
					const float edge = r2 < 1.f ? 1.f - r2 : 0.f;
					const float density = edge * edge * (.24f + .76f * wave);
					pixels[(frame / 4 * tile + y) * atlasSize + frame % 4 * tile + x] =
						static_cast<unsigned char>(density * 255.f + .5f);
				}
		}
	}
}
