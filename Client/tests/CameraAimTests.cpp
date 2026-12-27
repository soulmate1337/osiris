#include "../TClient/CameraAim.h"
#include <cassert>

int main()
{
	using namespace CameraAim;
	assert(limitOffset(0, 960) == 0);
	assert(limitOffset(-115, 540) == -115);
	assert(limitOffset(960, 960) == 948);
	assert(limitOffset(-540, 540) == -528);
	assert(limitOffset(500, 10) == 0);

	for (unsigned id = 0; id < 6; ++id)
	{
		assert(basicSkill(id, false) == (id == 0 ? 38 : 31));
		assert(basicSkill(id, true) == (id < 2 ? 32 : id == 2 ? 33 : 34));
	}
	assert(basicSkill(6, false) == 0);
	assert(basicSkill(255, true) == 0);

	const Hit precision{0.f, 100.f};
	const Hit assist{assistGap, 100.f};
	const auto straight = [](float x, float y, float z) {
		return measure(x, y, z, 2.f, .5f, 0.f, 0.f, 1.f);
	};

	const auto direct = straight(0, -1, 10);
	assert(direct.betterThan(precision));
	assert(direct.depth == 9.5f);
	assert(straight(.5f, -1, 10).betterThan(precision));
	assert(straight(0, -1, 5).betterThan(direct));
	assert(straight(0, -1, -3).depth < 0);
	assert(!straight(0, -2.2f, 10).betterThan(assist));

	const auto nearMiss = straight(.55f, -1, 10);
	assert(!nearMiss.betterThan(precision));
	assert(nearMiss.betterThan(assist));
	// Ten units away, 0.11 outside the capsule now qualifies, 0.12 still misses.
	assert(straight(.61f, -1, 10).betterThan(assist));
	assert(!straight(.61f, -1, 10).betterThan(precision));
	assert(!straight(.62f, -1, 10).betterThan(assist));
	assert(direct.betterThan(nearMiss));
	assert(straight(0, -1, 20).betterThan(nearMiss));
	assert(straight(.53f, -1, 10).betterThan(nearMiss));

	// Downward pitch, a vertical view and a short target.
	assert(measure(0, -7, 8, 2, .5f, 0, -.6f, .8f).betterThan(precision));
	assert(measure(0, -5, 0, 2, .5f, 0, -1, 0).betterThan(precision));
	assert(measure(0, -.1f, 1, .2f, .5f, 0, 0, 1).betterThan(precision));
}
