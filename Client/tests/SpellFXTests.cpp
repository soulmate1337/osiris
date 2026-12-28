#include "../../Lib/Own/Engine Lib/Engine Lib/SpellFX.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/SpellAtlas.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/SpellDraw.h"
#include <cassert>
#include <fstream>

int main()
{
	using namespace SpellFX;
	assert(school(34, 0, 3) == School::Arcane);
	assert(school(34, 0, 4) == School::Light);
	assert(school(34, 0, 5) == School::Mana);
	assert(school(31, 0, 3) == School::None);
	assert(school(323, 0, 2) == School::None);
	assert(school(403, 0, 3) == School::Fire);
	assert(school(426, 0, 3) == School::Frost);
	assert(school(523, 0, 4) == School::Shadow);
	assert(school(607, 0, 5) == School::Sand);
	assert(school(627, 0, 5) == School::Summon);
	assert(school(643, 0, 5) == School::Spirit);
	assert(unsigned(Phase::Eruption) + 1 == phases);
	assert(replaced(318) && !replaced(317) && !replaced(0));

	// Shipped chart: little-endian count, short ANSI name and 166 fixed bytes per row.
	std::ifstream chart("Game/Tcd/TSkill.tcd", std::ios::binary);
	unsigned short rows = 0;
	chart.read(reinterpret_cast<char*>(&rows), sizeof(rows));
	unsigned covered = 0;
	for (unsigned row = 0; row < rows; ++row)
	{
		int len = chart.get();
		assert(len >= 0 && len < 255);
		chart.ignore(len);
		unsigned char data[166];
		chart.read(reinterpret_cast<char*>(data), sizeof(data));
		assert(chart);
		unsigned id = data[0] + 256u * data[1];
		unsigned kind = data[12];
		auto element = school(id, kind, 3);
		if (kind >= 10 && kind <= 18)
			assert(element == (id == 606 ? School::Sand : School(kind - 9)));
		if (element != School::None) ++covered;
	}
	assert(chart.peek() == EOF && covered == 123);

	// Pillar of Lava opens the ground and raises the column on the same clock.
	const auto pillar = look(Phase::Eruption, School::Fire, 1.8f, 0.f);
	Event lava = {School::Fire, Phase::Eruption, 0, 0, 0, pillar.radius, .1f, 56, pillar.strength};
	lava.seconds = pillar.duration * .001f;
	lava.painted = true;
	assert(Batches::opening(0.f) > 0.f);
	assert(Batches::opening(.05f) > .8f);
	assert(Batches::opening(.11f) == 1.f);
	for (unsigned quality = 0; quality < 3; ++quality)
	{
		View view = {{0, 4, -16}, {1, 0, 0}, {0, 1, 0}, 0, 1.5f, quality};
		Batches batch;
		Event charge = lava;
		charge.phase = Phase::Charge;
		batch.add(charge, view);
		assert(batch.front.empty() && batch.ice.empty());
		charge.painted = false;
		batch.add(charge, view);
		assert(!batch.front.empty()); // Other fire spells still charge with flames.
		batch.clear();
		lava.progress = 0.f;
		batch.add(lava, view);
		assert(!batch.front.empty() && batch.front.front().params[3] == Pillar);
		assert(batch.front.front().params[0] > .5f);
		batch.clear();
		lava.progress = .04f / lava.seconds;
		batch.add(lava, view);
		assert(!batch.ice.empty() && batch.front.front().params[0] > 6.f);
		batch.clear();
		lava.progress = .4f;
		batch.add(lava, view);
		bool wide = false;
		for (const auto& c : batch.ice)
		{
			assert(c.look[3] < 0.f);
			wide |= std::hypot(c.foot[0], c.foot[2]) > .7f * pillar.radius;
		}
		assert(wide && batch.ice.size() < Batches::maxIce);
		for (const auto& card : batch.front)
			assert(card.params[3] == Pillar || card.params[3] == Streak);
		batch.clear();
		lava.progress = 1.f;
		batch.add(lava, view);
		assert(batch.ice.empty() && batch.front.empty());
	}

	// Icy Air should stay planted at all detail levels and never submit a fog card.
	assert(school(icyAirSkill, 0, 3) == School::Frost);
	const auto field = look(Phase::Ground, School::Frost, 1.8f, 12.f);
	Event air = {School::Frost, Phase::Ground, 0, 0, 9, field.radius, 0.f, 56, field.strength};
	air.skillID = icyAirSkill;
	air.seconds = field.duration * .001f;
	for (unsigned quality = 0; quality < 3; ++quality)
	{
		View view = {{0, 4, 1}, {1, 0, 0}, {0, 1, 0}, 0, 1.5f, quality};
		for (Phase phase : {Phase::Charge, Phase::Release, Phase::Flight, Phase::Impact, Phase::Ground})
		{
			Event pulse = air;
			pulse.phase = phase;
			pulse.progress = .04f;
			Batches draw;
			draw.add(pulse, view);
			for (const Card& card : draw.front) assert(card.params[3] != Volume);
			assert(!draw.ice.empty());
		}
		Batches early, held, end;
		air.progress = .4f;
		early.add(air, view);
		air.progress = .7f;
		held.add(air, view);
		assert(early.ice.size() == held.ice.size() && held.ice.size() <= 30);
		unsigned tall = 0;
		for (size_t i = 0; i < held.ice.size(); ++i)
		{
			const auto& c = held.ice[i];
			assert(c.foot[1] < 0.f && c.axis[1] < .95f && c.axis[1] > .5f);
			assert(c.look[1] == 0.f);
			for (int k = 0; k < 4; ++k)
				assert(c.foot[k] == early.ice[i].foot[k] && c.axis[k] == early.ice[i].axis[k]);
			if (c.foot[1] + c.axis[1] * c.foot[3] > 3.75f && c.axis[3] >= .5f) ++tall;
		}
		assert(tall >= 6);
		air.progress = 1.f;
		end.add(air, view);
		assert(end.ice.empty() && end.front.empty());
	}
	// The vacuum of Whirlwind: mist and grains of rime above the snowflake that only ever move
	// towards the caster, at all detail levels, and are gone after two thirds of a second.
	Event whirl = air;
	whirl.skillID = whirlwindSkill;
	whirl.radius = 8.f;
	for (unsigned quality = 0; quality < 3; ++quality)
	{
		View view = {{0, 4, 1}, {1, 0, 0}, {0, 1, 0}, 0, 1.5f, quality};
		auto distance = [&](const Card& c) { return hypotf(c.pos[0] - whirl.x, c.pos[2] - whirl.z); };
		auto mean = [&](float progress)
		{
			Batches b;
			whirl.progress = progress;
			b.add(whirl, view);
			assert(b.ice.empty() && !b.front.empty() && b.front.size() <= 290);
			float sum = 0.f;
			for (const Card& c : b.front)
			{
				assert(c.params[3] == Streak || (c.params[3] == Volume && c.params[1] >= 4.f)); // cold
				assert(distance(c) < 1.3f * whirl.radius);
				sum += distance(c);
			}
			return sum / b.front.size();
		};
		assert(mean(.03f) > .75f * whirl.radius); // in sight within 80 ms
		assert(mean(.19f) < .5f * whirl.radius);
		Batches clear;
		whirl.progress = .26f;
		clear.add(whirl, view);
		assert(clear.front.empty() && clear.ice.empty());
	}
	air.progress = .12f;
	Batches frost;
	air.skillID = 416;
	frost.add(air, {{0, 4, 1}, {1, 0, 0}, {0, 1, 0}, 0, 1.f, 2});
	assert(!frost.front.empty() && frost.front.front().params[3] == Volume);

	// Ice Rain doubles its visible drop. The short hail on Ice Storm and both footprints stay put.
	const auto hail = look(Phase::Rain, School::Frost, 0.f, 0.f);
	Event rain = {School::Frost, Phase::Rain, 0, 0, 0, hail.radius, .22f, 20, hail.strength};
	rain.seconds = hail.duration * .001f;
	View distant = {{0, 4, -45}, {1, 0, 0}, {0, 1, 0}, 0, 1.5f, 2};
	for (unsigned id : {416u, iceRainTick})
	{
		rain.skillID = static_cast<unsigned short>(id);
		rain.progress = .22f;
		Batches falling;
		falling.add(rain, distant);
		float top = 0.f;
		for (const auto& c : falling.ice)
			if (c.look[3] == 1.f) top = most(top, c.foot[1]);
		assert(id == iceRainTick ? top > 23.f : top > 11.f && top < 14.f);
		rain.progress = .77f;
		Batches landed;
		landed.add(rain, distant);
		unsigned embedded = 0;
		for (const auto& c : landed.ice)
		{
			if (c.look[3] != 1.f) continue;
			Vec tip = Vec{c.foot[0], c.foot[1], c.foot[2]} + Vec{c.axis[0], c.axis[1], c.axis[2]} * c.foot[3];
			assert(tip.y < 0.f && std::hypot(tip.x, tip.z) <= hail.radius + .15f);
			++embedded;
		}
		assert(embedded > 0);
	}

	Frame frame;
	for (unsigned i = 0; i < 100; ++i)
	{
		Event e = {};
		e.seed = float(i);
		frame.offer(e, float(i));
	}
	frame.offer({}, -1.f);
	assert(frame.count == capacity);
	for (unsigned i = 0; i < capacity; ++i)
		assert(frame.events[i].seed == float(99-i));

	unsigned char pixels[atlasSize*atlasSize];
	makeAtlas(pixels);
	for (int i = 0; i < 16; ++i)
	{
		int start = i/4 * tile * atlasSize + i%4 * tile;
		int next = (i+1)%16;
		int other = next/4 * tile * atlasSize + next%4 * tile;
		int changes = 0;
		for (int y = 0; y < tile; ++y)
			for (int x = 0; x < tile; ++x)
			{
				int offset = y * atlasSize + x;
				if (!x || !y || x == tile-1 || y == tile-1) assert(pixels[start+offset] == 0);
				changes += pixels[start+offset] != pixels[other+offset];
			}
		assert(changes > tile*tile/3);
	}
}
