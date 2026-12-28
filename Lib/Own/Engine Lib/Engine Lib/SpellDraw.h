#pragma once
#include "SpellFX.h"
#include <algorithm>
#include <cmath>
#include <vector>

// Turns the events of a frame into what the renderer draws: cards that face the camera and crystals of ice.
// Everything follows from the event's progress and seed, so nothing has to be kept between frames.
namespace SpellFX
{
	inline float least(float a, float b) { return a < b ? a : b; }
	inline float most(float a, float b) { return a > b ? a : b; }

	struct Vec { float x, y, z; };
	inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
	inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
	inline Vec operator*(Vec a, float f) { return {a.x * f, a.y * f, a.z * f}; }
	inline float dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	inline Vec unit(Vec a) { const float l = sqrtf(dot(a, a)); return l > 1e-6f ? a * (1.f / l) : Vec{0, 1, 0}; }

	// The last number of params says what it is: Streak and Volume for post_flow_vs.sc, the others and, from 0 on,
	// sparks for post_spell_vs.sc.
	// Seal projects onto the ground. Pillar stands upright in the foreground.
	enum Layer { Seal = -6, Pillar = -5, Streak = -4, Volume = -3, Light = -2, Air = -1 };
	struct Card { float pos[4], color[4], params[4]; };
	// post_ice_vs.sc: foot and length, direction and radius, then seed, melt, glow and type.
	// Types: 0 crystal, 1 falling icicle, 2 Icy Air, -1 lava rock.
	struct Crystal { float foot[4], axis[4], look[4]; };

	// The flipbooks of Data\SFX\SpellFX.bc5 (Tools/SpellSim).
	enum Book { Blast, Flame, Comet, Mist };

	struct View { Vec eye, right, up; float time, strength; unsigned quality; };

	struct Batches
	{
		std::vector<Card> ground, front;
		std::vector<Crystal> ice;

		static constexpr unsigned maxIce = 600, maxFront = 1100;

		static float ramp(float a, float b, float v) { v = (v - a) / (b - a); v = v < 0 ? 0 : v > 1 ? 1 : v; return v * v * (3 - 2 * v); }
		// The same number for the same thing in every frame.
		static float dice(float seed, int i, int n)
		{
			const float v = sinf(seed * 12.9898f + float(i) * 78.233f + float(n) * 37.719f) * 43758.547f;
			return v - floorf(v);
		}

		void clear() { ground.clear(); front.clear(); ice.clear(); }

		void volume(Book book, Vec p, float size, float frame, float power, float soot, bool cold, bool flip, float ux = 0.f, float uy = 1.f)
		{
			if (power <= .004f || size <= .01f || front.size() >= maxFront) return;
			const float page = book == Blast ? 0.f : book == Mist ? 2.f : 1.f;
			if (book == Flame) frame = fmodf(frame, 32.f);
			else if (book == Comet) frame = 32.f + fmodf(frame, 32.f);
			else frame = least(most(frame, 0.f), 62.99f);
			front.push_back({{p.x, p.y, p.z, size}, {ux, uy, soot, power}, {frame, page + (cold ? 4.f : 0.f), flip ? -1.f : 1.f, float(Volume)}});
		}

		void streak(Vec tail, Vec head, float width, Vec rgb, float power)
		{
			if (power <= .01f || front.size() >= maxFront) return;
			const Vec mid = (tail + head) * .5f, half = (head - tail) * .5f;
			front.push_back({{mid.x, mid.y, mid.z, width}, {rgb.x, rgb.y, rgb.z, power}, {half.x, half.y, half.z, float(Streak)}});
		}

		void crystal(Vec foot, Vec axis, float length, float radius, float seed, float melt, float glow, float kind)
		{
			if (length <= .01f || melt >= 1.f || ice.size() >= maxIce) return;
			axis = unit(axis);
			ice.push_back({{foot.x, foot.y, foot.z, length}, {axis.x, axis.y, axis.z, radius}, {seed, melt, glow, kind}});
		}

		// The simulation is quick at first and slow later, seconds to picture (SpellSim.cpp).
		static float blastFrame(float seconds)
		{
			const float s = least(1.f, most(0.f, seconds) / 1.9f);
			return 64.f * (sqrtf(.3025f + 1.8f * s) - .55f) / .9f - 1.f;
		}

		// The ground of the picture is at 91 % of its lower half.
		void blast(Vec ground, float size, float seconds, float power, float soot, bool flip)
		{
			if (seconds < 0) return;
			volume(Blast, ground + Vec{0, .9f * size, 0}, size, blastFrame(seconds), power * (1.f - ramp(1.05f, 1.65f, seconds)), soot, false, flip);
		}

		// Thrown out, slowed by the air, pulled down, cooling from yellow to red.
		void embers(Vec from, float reach, float seconds, float life, int count, float seed, float power, bool cold, float wide = 1.f)
		{
			for (int i = 0; i < count; ++i)
			{
				const float a = dice(seed, i, 1) * 6.2831853f, up = .15f + .85f * dice(seed, i, 2);
				const float side = sqrtf(most(0.f, 1.f - up * up)), speed = reach * (2.6f + 7.4f * dice(seed, i, 3));
				const float mine = life * (.45f + .55f * dice(seed, i, 4));
				if (seconds <= 0 || seconds >= mine) continue;
				const Vec v = {cosf(a) * side * speed, up * speed * .95f, sinf(a) * side * speed};
				auto at = [&](float t) { const float d = (1.f - expf(-2.7f * t)) / 2.7f; return from + v * d + Vec{0, -2.f * t * t, 0}; };
				Vec head = at(seconds), tail = at(most(0.f, seconds - .04f));
				if (head.y < from.y - .25f * reach) continue;
				const float old = seconds / mine, flicker = .7f + .3f * sinf(seconds * 60.f + i);
				const Vec hot = cold ? Vec{.75f, 1.05f, 1.4f} : Vec{2.8f, 1.6f - 1.2f * old, .5f - .46f * old};
				streak(tail, head, (.011f + .016f * dice(seed, i, 5)) * wide, hot, power * flicker * (1.f - old * old));
			}
		}

		// Splinters of ice: thrown like embers, but bodies that tumble.
		void splinters(Vec from, float reach, float seconds, float life, int count, float seed, float glow, float kind = 0.f)
		{
			if (seconds <= 0 || seconds >= life) return;
			for (int i = 0; i < count; ++i)
			{
				const float a = dice(seed, i, 11) * 6.2831853f, up = .2f + .7f * dice(seed, i, 12), side = sqrtf(1.f - up * up);
				const Vec v = Vec{cosf(a) * side, up, sinf(a) * side} * (reach * (2.2f + 2.6f * dice(seed, i, 13)));
				const Vec p = from + v * seconds + Vec{0, -5.2f * seconds * seconds, 0};
				if (p.y < from.y - .3f * reach) continue;
				const float turn = seconds * (9.f + 9.f * dice(seed, i, 14)) + i;
				const Vec axis = {cosf(turn) * cosf(a), sinf(turn), cosf(turn) * sinf(a)};
				const float l = reach * (.09f + .13f * dice(seed, i, 15));
				crystal(p - unit(axis) * (l * .5f), axis, l, l * (kind < 0 ? .3f : .17f), seed + i, ramp(.65f, 1.f, seconds / life), glow, kind);
			}
		}

		// Breaks out of the ground, stands, falls to pieces.
		void spike(Vec foot, Vec lean, float length, float seconds, float hold, float seed, float glow, float kind = 0.f)
		{
			if (seconds <= 0) return;
			const float s = seconds / .13f;
			const float grow = s < 1.f ? 1.12f * (1.f - (1.f - s) * (1.f - s)) : 1.f + .12f * expf(-(s - 1.f) * 3.f);
			crystal(foot - unit(lean) * (.12f * length), lean, length * grow * 1.12f, length * (.115f + .05f * dice(seed, 3, 21)) * (kind < 0 ? 1.7f : 1.f), seed,
				ramp(hold, hold + .42f, seconds), glow, kind);
		}

		// Cracks and flame share one fast attack. Start with a visible vent on the hit frame.
		static float opening(float seconds)
		{
			const float left = 1.f - least(1.f, seconds / .11f);
			return 1.f - .91f * left * left * left;
		}

		void eruption(const Event& e, float share, float power)
		{
			const Vec p = {e.x, e.y, e.z};
			const float s = e.progress * e.seconds, rise = opening(s), gone = ramp(.81f, 1.49f, s);
			if (power > .01f && gone < 1.f && front.size() < maxFront)
				front.push_back({{p.x, p.y - .13f, p.z, 2.45f}, {0.f, 0.f, 0.f, power}, {8.6f * rise, gone, e.seed, float(Pillar)}});

			// Red droplets rise along the column, then break away at the lip.
			const int drops = 10 + int(32 * share);
			for (int i = 0; i < drops && s < 1.45f; ++i)
			{
				const float u = fmodf(s * 1.4f + dice(e.seed, i, 31), 1.f);
				const float a = i * 2.399963f + u * .6f + e.seed;
				const float r = .84f + dice(e.seed, i, 32) + .75f * u * u;
				const Vec head = p + Vec{cosf(a) * r, u * 7.6f, sinf(a) * r};
				if (u > rise) continue;
				streak(head - Vec{.04f * cosf(a), .06f + .18f * dice(e.seed, i, 33), .04f * sinf(a)}, head,
					.013f + .023f * dice(e.seed, i, 34), {2.1f, .036f, .08f}, power * (1.f - ramp(.75f, 1.45f, s)) * (1.f - u * u));
			}

			// Broken slabs at the crater lip tilt away from the target.
			const float glow = (1.f - ramp(.3f, 1.62f, s)) * least(1.f, power);
			const int slabs = 10 + int(22 * share);
			for (int i = 0; i < slabs; ++i)
			{
				const float a = i * 2.399963f + e.seed;
				const Vec out = {cosf(a), 0.f, sinf(a)};
				const float r = 1.f + 2.6f * dice(e.seed, i, 41), u = s - .009f * (r - 1.f);
				if (u <= 0.f) continue;
				const float length = (.85f + 1.55f * dice(e.seed, i, 42)) * (1.22f - .14f * r);
				const Vec lean = out + Vec{0, .32f + .55f * dice(e.seed, i, 43), 0};
				crystal(p + out * r - Vec{0, .22f, 0}, lean, length * ramp(0.f, .075f, u),
					.31f * length, e.seed + i, ramp(.68f + .33f * dice(e.seed, i, 44), 1.43f, u), glow, -1.f);
			}

			// A fast radial throw, then gravity takes over. Large blocks tumble among the chips.
			const int pieces = 20 + int(64 * share);
			for (int i = 0; i < pieces; ++i)
			{
				const float u = s - .035f * dice(e.seed, i, 51);
				const float life = .65f + .78f * dice(e.seed, i, 52);
				if (u <= 0.f || u >= life) continue;
				const float a = i * 2.399963f + e.seed + .32f * dice(e.seed, i, 53);
				const Vec out = {cosf(a), 0.f, sinf(a)};
				const float reach = e.radius * (.45f + .68f * dice(e.seed, i, 54));
				const float r = .7f + reach * (1.f - expf(-3.1f * u));
				const float h = .12f + u * (life - u) * (3.f + 5.7f * dice(e.seed, i, 55));
				const Vec at = p + out * r + Vec{0, h, 0};
				const float spin = i + u * (4.f + 7.f * dice(e.seed, i, 56));
				// Tilt the spin plane so the mesh keeps one tangent frame when tumbling upright.
				const Vec axis = unit(out * cosf(spin) + Vec{-.56f * out.z, sinf(spin), .56f * out.x});
				const float length = (i % 4 ? .12f : .52f) * (.8f + 1.1f * dice(e.seed, i, 57));
				crystal(at - axis * (.5f * length), axis, length, .41f * length, e.seed + i + 70.f,
					ramp(.8f * life, life, u), glow, -1.f);
				if (u < .55f)
					streak(at - out * (1.45f * expf(-2.6f * u)) - Vec{0, .24f, 0}, at, .031f,
						{2.3f, .05f, .09f}, power * (1.f - ramp(.1f, .55f, u)));
			}
		}

		void fire(const Event& e, const View& v, float share, float power)
		{
			if (e.phase == Phase::Eruption) { eruption(e, share, power); return; }
			const Vec p = {e.x, e.y, e.z};
			const float seconds = e.progress * e.seconds, clock = v.time * 29.f;
			switch (e.phase)
			{
			case Phase::Charge:
			{
				if (e.painted) return; // Only the projected seal, no fire around the caster.
				const float grow = ramp(0.f, .9f, e.progress), hand = .22f + .34f * grow;
				volume(Flame, p + Vec{0, .82f * hand, 0}, hand, clock + e.seed, power, .4f, false, false);
				const Vec feet = {p.x, p.y - e.floor, p.z};
				const int count = 7 + int(6 * share);
				for (int i = 0; i < count; ++i)
				{
					const float a = (i + .5f * dice(e.seed, i, 1)) / count * 6.2831853f, lit = ramp(float(i) / count * .7f, float(i) / count * .7f + .25f, e.progress);
					const float size = (.2f + .22f * dice(e.seed, i, 2) + .2f * grow) * lit, r = 1.02f + .16f * dice(e.seed, i, 3);
					volume(Flame, feet + Vec{cosf(a) * r, .9f * size, sinf(a) * r}, size, clock * (.85f + .3f * dice(e.seed, i, 4)) + 32.f * dice(e.seed, i, 5), power * lit, .35f, false, (i & 1) != 0);
				}
				for (int i = 0; i < int(16 * share); ++i)
				{
					const float life = fmodf(v.time * (.7f + .5f * dice(e.seed, i, 7)) + dice(e.seed, i, 6), 1.f), a = dice(e.seed, i, 8) * 6.2831853f + life * 1.8f;
					const float r = 1.1f - .55f * life, y = life * 2.2f;
					const Vec head = feet + Vec{cosf(a) * r, y, sinf(a) * r};
					streak(head - Vec{0, .05f, 0}, head, .009f, {2.1f, .95f - .5f * life, .16f}, power * grow * sinf(life * 3.14159f));
				}
				break;
			}
			case Phase::Release:
				volume(Blast, p + Vec{0, .2f, 0}, .95f, blastFrame(.05f + seconds * 1.7f), power * (1.f - ramp(.25f, .48f, seconds)), .25f, false, e.seed > 125.f);
				embers(p, .75f, seconds, .5f, int(22 * share), e.seed, power, false);
				break;
			case Phase::Flight:
			{
				const Vec back = Vec{e.dx, e.dy, e.dz} * -1.f;
				volume(Comet, p + back * (.6f * e.radius), e.radius, clock * 1.4f + e.seed, power, e.painted ? -1.f : .5f, false, false, dot(back, v.right), dot(back, v.up));
				for (int i = 0; i < int(12 * share); ++i)
				{
					const float life = fmodf(v.time * 2.2f + dice(e.seed, i, 6), 1.f);
					const Vec off = Vec{dice(e.seed, i, 7) - .5f, dice(e.seed, i, 8) - .5f - .4f * life, dice(e.seed, i, 9) - .5f} * (.25f + .7f * life);
					const Vec head = p + off + back * (2.4f * life);
					streak(head + back * .12f, head, .011f, {2.2f, 1.1f - .8f * life, .2f}, power * (1.f - life));
				}
				break;
			}
			case Phase::Ground:
			{
				blast(p, e.radius * .72f, seconds, power, 1.f, e.seed > 125.f);
				const int count = 2 + int(4 * share);
				for (int i = 0; i < count; ++i)
				{
					const float a = (i + .7f * dice(e.seed, i, 1)) / count * 6.2831853f, r = e.radius * (.5f + .25f * dice(e.seed, i, 2));
					const Vec at = p + Vec{cosf(a) * r, 0, sinf(a) * r};
					const float late = .06f + .3f * dice(e.seed, i, 3), size = e.radius * (.32f + .16f * dice(e.seed, i, 4));
					blast(at, size, seconds - late, power, 1.f, (i & 1) != 0);
					embers(at + Vec{0, .3f, 0}, size, seconds - late, .8f, int(12 * share), e.seed + i, power, false);
				}
				embers(p + Vec{0, .4f, 0}, e.radius * .6f, seconds, 1.2f, int(40 * share), e.seed, power, false);
				break;
			}
			default:
				blast(p, e.radius * 1.2f, seconds, power, 1.f, e.seed > 125.f);
				embers(p + Vec{0, .5f, 0}, e.radius * .8f, seconds, 1.05f, int(44 * share), e.seed, power, false);
			}
		}

		// Icy Air is one stationary field around the caster, regardless of how many targets it hits.
		// Leave the centre open. Tall blades lean out over shorter, more steeply splayed clusters.
		void iceField(const Event& e, float share, float power, float glow)
		{
			const Vec p = {e.x, e.y, e.z};
			const float seconds = e.progress * e.seconds;
			const int pillars = 6 + int(4 * share);
			for (int i = 0; i < pillars; ++i)
			{
				const float a = e.seed + (i + .36f * dice(e.seed, i, 61)) * 6.2831853f / pillars;
				const float radius = e.radius * (.26f + .13f * dice(e.seed, i, 62));
				const float length = 4.7f + 1.65f * dice(e.seed, i, 63);
				const float tilt = .41f + .31f * dice(e.seed, i, 64);
				const int blades = 2 + (dice(e.seed, i, 65) < share ? 1 : 0);
				for (int j = 0; j < blades; ++j)
				{
					const int k = i * 3 + j;
					const float angle = a + (j == 0 ? 0.f : j == 1 ? .24f : -.21f);
					const Vec out = {cosf(angle), 0.f, sinf(angle)};
					const float reach = radius + (j ? .65f + .94f * dice(e.seed, k, 66) : 0.f);
					const float age = seconds - .042f * dice(e.seed, i, 67) - .042f * j;
					if (age <= 0.f) continue;
					const float height = length * (j == 0 ? 1.f : j == 1 ? .62f : .39f);
					const float width = (.5f + .2f * dice(e.seed, k, 68)) * (j == 0 ? 1.f : j == 1 ? .76f : .56f);
					const Vec axis = unit(out * (tilt + .29f * j) + Vec{0, 1, 0});
					const float left = 1.f - least(1.f, age / .135f);
					const float rise = 1.f - left * left * left;
					const float melt = ramp(1.86f + .22f * dice(e.seed, k, 69), 2.42f, age);
					crystal(p + out * reach - axis * .36f, axis, (height + .36f) * rise, width * sqrtf(rise),
						e.seed + k, melt, glow * (1.1f + 1.65f * (1.f - ramp(.06f, .34f, age))), 2.f);
				}
			}
			splinters(p + Vec{0, .35f, 0}, 2.4f, seconds, .86f, 8 + int(16 * share), e.seed, glow);
			embers(p + Vec{0, .28f, 0}, 2.8f, seconds, .8f, int(28 * share), e.seed, power, true);
		}

		void whirlwindMist(const Event& e, float share, float power)
		{
			// The vacuum: for half a second everything is torn in from the rim, one wisp after the other, ever
			// faster and in a spiral, as the mist on the ground in snowflake(). At the caster it is sucked upwards.
			if (e.progress >= .26f) return;
			struct Path { Vec at, out; float u; };
			auto path = [&](float t, float start, float length, float from, float angle, float height)
			{
				const float u = least(1.f, most(0.f, (t - start) / length)), fall = u * u;
				const float r = e.radius * (from + (.05f - from) * fall), a = angle + 1.25f * fall * u;
				const Vec out = {cosf(a), 0.f, sinf(a)};
				return Path{{e.x + out.x * r, e.y + height, e.z + out.z * r}, out, u};
			};
			auto shown = [](float u) { return ramp(0.f, .22f, u) * (1.f - ramp(.8f, 1.f, u)); };

			// Low banks fill the area, from the late pictures of the simulation: torn and translucent.
			const int banks = 10 + int(10 * share);
			for (int i = 0; i < banks; ++i)
			{
				const float angle = (i + .6f * dice(e.seed, i, 1)) * 6.2831853f / banks + e.seed;
				const Path p = path(e.progress, .06f * dice(e.seed, i, 0), .13f, .82f + .16f * dice(e.seed, i, 4), angle, 0.f);
				const float size = e.radius * (.24f + .1f * dice(e.seed, i, 2)) * (1.f - .6f * p.u * p.u);
				volume(Mist, p.at + Vec{0, .6f * size, 0}, size, 31.f + 12.f * dice(e.seed, i, 3) + p.u * 18.f,
					power * shown(p.u) * .5f, 1.f, true, i % 2, 0.f, .42f);
			}
			// Ribbons of mist above the ground, soft and long: overlapping pieces of the way behind them.
			const int ribbons = 12 + int(22 * share);
			for (int i = 0; i < ribbons; ++i)
			{
				const float angle = (i + .7f * dice(e.seed, i, 11)) * 6.2831853f / ribbons + e.seed + 2.f;
				const float start = .1f * dice(e.seed, i, 10), from = .9f + .15f * dice(e.seed, i, 12);
				const float height = .2f + 1.1f * dice(e.seed, i, 13), wide = .1f + .16f * dice(e.seed, i, 14);
				auto at = [&](float t)
				{
					const Path p = path(t, start, .11f, from, angle, height);
					return p.at + Vec{0, .9f * p.u * p.u * p.u * p.u, 0};
				};
				for (int k = 0; k < 5; ++k)
				{
					const float t = e.progress - .009f * k, u = (t - start) / .11f;
					if (u <= 0.f || u >= 1.f) continue;
					streak(at(t - .02f), at(t), wide * (1.f - .5f * u), {.26f, .46f, .6f}, power * .5f * ramp(.2f, .55f, u) * shown(u) * (1.f - .17f * k));
				}
			}
			// Rime carried by the draught. Its tails lengthen as it speeds up.
			const int grains = 30 + int(70 * share);
			for (int i = 0; i < grains; ++i)
			{
				const float start = .12f * dice(e.seed, i, 5), from = 1.05f - .4f * dice(e.seed, i, 6);
				const float height = .12f + 1.3f * dice(e.seed, i, 7) * dice(e.seed, i, 8);
				auto at = [&](float t)
				{
					const Path p = path(t, start, .1f, from, i * 2.399963f + e.seed, height);
					return p.at + Vec{0, 1.9f * p.u * p.u * p.u * p.u, 0};
				};
				const float u = (e.progress - start) / .1f;
				if (u <= 0.f || u >= 1.f) continue;
				streak(at(e.progress - .012f), at(e.progress), .013f + .017f * dice(e.seed, i, 9), {.7f, 1.05f, 1.35f}, power * .9f * shown(u));
			}
		}

		void frost(const Event& e, const View& v, float share, float power)
		{
			const Vec p = {e.x, e.y, e.z};
			const float seconds = e.progress * e.seconds, glow = .35f * least(power, 1.5f);
			const bool icyAir = e.skillID == icyAirSkill;
			if (icyAir && e.phase == Phase::Ground)
			{
				iceField(e, share, power, glow);
				return;
			}
			if (e.skillID == whirlwindSkill && e.phase == Phase::Ground)
			{
				whirlwindMist(e, share, power);
				return;
			}
			if ((icyAir || e.skillID == whirlwindSkill) && e.phase == Phase::Impact)
			{
				// A short fracture on each victim, never another full field or fog bank.
				splinters(p + Vec{0, .65f, 0}, 1.05f, seconds, .62f, 4 + int(6 * share), e.seed, glow * 1.5f);
				embers(p + Vec{0, .55f, 0}, 1.2f, seconds, .48f, int(9 * share), e.seed, power, true);
				return;
			}
			// Cold air sinks: the cloud lies on the ground (its line is at 93 %) and rolls outwards.
			auto mist = [&](Vec ground, float size, float s, float strength)
			{
				if (s >= 0) volume(Mist, ground + Vec{0, .9f * size, 0}, size, blastFrame(s * .8f) , power * strength * (1.f - ramp(1.f, 2.2f, s)), 1.f, true, e.seed > 125.f);
			};
			switch (e.phase)
			{
			case Phase::Charge:
			{
				const Vec feet = {p.x, p.y - e.floor, p.z};
				const float grow = ramp(0.f, .95f, e.progress);
				const int count = 6 + int(6 * share);
				for (int i = 0; i < count; ++i)
				{
					const float a = (i + .6f * dice(e.seed, i, 1)) / count * 6.2831853f, r = .95f + .25f * dice(e.seed, i, 2), start = .6f * dice(e.seed, i, 3);
					const float size = (.3f + .4f * dice(e.seed, i, 4)) * ramp(start, start + .25f, e.progress);
					crystal(feet + Vec{cosf(a) * r, -.05f, sinf(a) * r}, {cosf(a) * .45f, 1.f, sinf(a) * .45f}, size, size * .15f, e.seed + i, 0.f, glow, 0.f);
				}
				// Splinters gather between the hands.
				for (int i = 0; i < 4 + int(5 * share); ++i)
				{
					const float a = dice(e.seed, i, 5) * 6.2831853f + v.time * (2.f + 2.f * dice(e.seed, i, 6)), r = .16f + .75f * (1.f - grow) * dice(e.seed, i, 7);
					const float l = .13f + .17f * grow * dice(e.seed, i, 8);
					const Vec axis = {cosf(a * 1.3f), sinf(a * .7f + i), sinf(a)};
					crystal(p + Vec{cosf(a) * r, .22f * sinf(a * .8f + i), sinf(a) * r} - unit(axis) * (l * .5f), axis, l, l * .17f, e.seed + 31.f + i, 0.f, glow * 1.6f, 0.f);
				}
				if (!icyAir) volume(Mist, feet + Vec{0, .9f * 1.5f, 0}, 1.5f, 14.f + 26.f * e.progress, power * .55f * grow, 1.f, true, false);
				break;
			}
			case Phase::Release:
				if (!icyAir) volume(Mist, p + Vec{0, .75f, 0}, 1.15f, blastFrame(seconds * 1.8f), power * .7f * (1.f - ramp(.2f, .48f, seconds)), 1.f, true, e.seed > 125.f);
				splinters(p, .8f, seconds, .48f, 5 + int(9 * share), e.seed, glow);
				embers(p, .7f, seconds, .45f, int(12 * share), e.seed, power * .8f, true);
				break;
			case Phase::Flight:
			{
				const Vec dir = {e.dx, e.dy, e.dz}, back = dir * -1.f;
				crystal(p - dir * .95f, dir, 1.5f, .17f, e.seed, 0.f, glow * 1.5f, 0.f);
				for (int i = 0; i < 3 + int(3 * share); ++i)
				{
					const float a = v.time * 9.f + i * 2.4f, l = .35f + .3f * dice(e.seed, i, 1);
					const Vec side = v.right * cosf(a) + v.up * sinf(a);
					crystal(p + side * .3f + back * (.5f + .7f * dice(e.seed, i, 2)), dir, l, l * .13f, e.seed + 7.f + i, 0.f, glow, 0.f);
				}
				if (!icyAir) volume(Comet, p + back * (.6f * e.radius), e.radius, v.time * 40.f + e.seed, power * .8f, 1.f, true, false, dot(back, v.right), dot(back, v.up));
				break;
			}
			case Phase::Rain: rain(e, v, share, power, glow); break;
			case Phase::Ground:
			{
				const int count = 14 + int(30 * share);
				for (int i = 0; i < count; ++i)
				{
					const float away = sqrtf((i + .5f) / count), a = i * 2.399963f + e.seed, r = e.radius * .92f * away;
					const float size = (1.75f - 1.05f * away) * (.65f + .6f * dice(e.seed, i, 1)) * (.55f + .11f * e.radius);
					const Vec lean = {cosf(a) * (.2f + .5f * away), 1.f, sinf(a) * (.2f + .5f * away)};
					spike(p + Vec{cosf(a) * r, 0, sinf(a) * r}, lean, size, seconds - .32f * away - .05f * dice(e.seed, i, 2), 1.75f + .4f * dice(e.seed, i, 3), e.seed + i, glow);
				}
				mist(p, e.radius * 1.15f, seconds, .8f);
				splinters(p + Vec{0, .4f, 0}, e.radius * .4f, seconds, .9f, 6 + int(16 * share), e.seed, glow);
				embers(p + Vec{0, .3f, 0}, e.radius * .5f, seconds, 1.2f, int(26 * share), e.seed, power * .7f, true);
				break;
			}
			default:
			{
				const int count = 7 + int(9 * share);
				for (int i = 0; i < count; ++i)
				{
					const float a = (i + .7f * dice(e.seed, i, 1)) / count * 6.2831853f, inner = i % 3 == 0 ? .5f : .85f;
					const float size = e.radius * (i % 3 == 0 ? .62f : .4f) * (.75f + .6f * dice(e.seed, i, 2)), r = e.radius * .36f * inner + .22f;
					spike(p + Vec{cosf(a) * r, 0, sinf(a) * r}, {cosf(a) * .62f, 1.f, sinf(a) * .62f}, size, seconds - .07f * dice(e.seed, i, 3), 1.15f + .3f * dice(e.seed, i, 4), e.seed + i, glow);
				}
				mist(p, e.radius * 1.15f, seconds, .75f);
				splinters(p + Vec{0, .7f, 0}, e.radius * .55f, seconds, .75f, 6 + int(14 * share), e.seed, glow);
				embers(p + Vec{0, .6f, 0}, e.radius * .6f, seconds, .9f, int(20 * share), e.seed, power * .8f, true);
			}
			}
		}

		// Icicles shoot down in all of the first second, stick in the ground and burst. The next event takes over.
		void rain(const Event& e, const View& v, float share, float power, float glow)
		{
			// Keep the full fall, one second of spawns and the embedded tips within the 1.95 s pulse.
			const float height = e.rainHeight(), speed = e.skillID == iceRainTick ? 56.f : 42.f;
			const float drift = 12.f / height;
			const float seconds = e.progress * e.seconds;
			const Vec p = {e.x, e.y, e.z}, fall = unit({.16f, -1.f, .07f});
			const int count = 30 + int(80 * share);
			for (int i = 0; i < count; ++i)
			{
				const float a = dice(e.seed, i, 1) * 6.2831853f, r = e.radius * sqrtf(dice(e.seed, i, 2));
				const Vec hit = p + Vec{cosf(a) * r, 0, sinf(a) * r};
				const float length = .9f + 1.1f * dice(e.seed, i, 4), lands = height / speed;
				const float s = seconds - (i + dice(e.seed, i, 3)) / count * 1.f;
				if (s <= 0) continue;
				const Vec dir = unit({drift * (fall.x + .1f * (dice(e.seed, i, 5) - .5f)), fall.y,
					drift * (fall.z + .1f * (dice(e.seed, i, 6) - .5f))});
				const float left = most(0.f, lands - s) * speed;
				// The tip ends a quarter of its length below the ground.
				const Vec tip = hit + dir * (.25f * length - left);
				if (s < lands)
				{
					crystal(tip - dir * length, dir, length, length * .085f, e.seed + i, 0.f, glow * 1.4f, 1.f);
					streak(tip - dir * (length + 3.2f), tip - dir * (length * .6f), .035f, {.55f, .85f, 1.2f}, .5f * power);
					continue;
				}
				const float stuck = s - lands;
				crystal(tip - dir * length, dir, length, length * .085f, e.seed + i, ramp(.28f, .5f, stuck), glow, 1.f);
				if (i % 4 == 0) volume(Mist, hit + Vec{0, .9f * .85f, 0}, .85f, blastFrame(stuck * 1.8f), power * .6f * (1.f - ramp(.25f, .7f, stuck)), 1.f, true, (i & 2) != 0);
				embers(hit, .4f, stuck, .3f, int(3 * share), e.seed + i, power * .9f, true);
				if (i % 5 == 0) splinters(hit + Vec{0, .1f, 0}, .4f, stuck, .45f, 1 + int(3 * share), e.seed + i, glow);
			}
		}

		void add(const Event& e, const View& v)
		{
			const float share = v.quality >= 2 ? 1.f : v.quality ? .6f : .25f;
			const float power = e.strength * v.strength;
			if (e.element == School::Fire) fire(e, v, share, power);
			else frost(e, v, share, power);
		}

		// Far to near, so that near ones cover far ones. Streaks only add light and come last.
		void sort(const View& v)
		{
			auto away = [&](const float* p) { const Vec d = Vec{p[0], p[1], p[2]} - v.eye; return dot(d, d); };
			std::sort(front.begin(), front.end(), [&](const Card& a, const Card& b)
			{
				const bool va = a.params[3] != float(Streak), vb = b.params[3] != float(Streak);
				return va != vb ? va : va && away(a.pos) > away(b.pos);
			});
			auto middle = [&](const Crystal& c)
			{
				const float half[] = {c.foot[0] + c.axis[0] * c.foot[3] * .5f, c.foot[1] + c.axis[1] * c.foot[3] * .5f, c.foot[2] + c.axis[2] * c.foot[3] * .5f};
				return away(half);
			};
			std::sort(ice.begin(), ice.end(), [&](const Crystal& a, const Crystal& b) { return middle(a) > middle(b); });
		}
	};

	// Two rings and a tip, six sides that never look the same twice: side 0 to 6, height, radius.
	inline std::vector<float> crystalMesh()
	{
		static const float ring[][2] = {{0.f, 0.f}, {0.f, .82f}, {.13f, 1.f}, {.66f, .74f}, {1.f, 0.f}};
		std::vector<float> out;
		for (int k = 0; k < 6; ++k)
			for (int i = 0; i < 4; ++i)
			{
				const float a[] = {float(k), ring[i][0], ring[i][1]}, b[] = {float(k + 1), ring[i][0], ring[i][1]};
				const float c[] = {float(k), ring[i+1][0], ring[i+1][1]}, d[] = {float(k + 1), ring[i+1][0], ring[i+1][1]};
				if (i) for (const float* q : {a, c, b}) out.insert(out.end(), q, q + 3);
				if (i < 3) for (const float* q : {b, c, d}) out.insert(out.end(), q, q + 3);
			}
		return out;
	}
}
