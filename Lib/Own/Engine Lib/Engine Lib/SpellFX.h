#pragma once

// Immutable snapshots passed to the world renderer. No target pointers or gameplay state.
namespace SpellFX
{
	enum class School { None, Fire, Frost, Arcane, Light, Shadow, Blood, Mana, Summon, Spirit, Sand };
	enum class Phase { Charge, Release, Flight, Impact, Ground, Rain, Eruption };
	constexpr unsigned phases = 7;
	constexpr unsigned whirlwindSkill = 418;
	constexpr unsigned icyAirSkill = 423;
	constexpr unsigned iceRainTick = 425;

	// TSkill.tcd: the linked damage, aura and turret records have no class-specific kind.
	constexpr School school(unsigned id, unsigned kind, unsigned casterClass)
	{
		if (id == 34)
			return casterClass == 4 ? School::Light : casterClass == 5 ? School::Mana : School::Arcane;
		if (id == 606 || id == 607) return School::Sand;
		if (id >= 400 && id <= 415) return School::Fire;
		if (id >= 416 && id <= 426) return School::Frost;
		if (id >= 427 && id <= 438) return School::Arcane;
		if (id >= 500 && id <= 513) return School::Light;
		if (id >= 514 && id <= 531) return School::Shadow;
		if (id >= 532 && id <= 538) return School::Blood;
		if (id >= 600 && id <= 616) return School::Mana;
		if (id >= 617 && id <= 628) return School::Summon;
		if (id >= 629 && id <= 643) return School::Spirit;
		return kind >= 10 && kind <= 18 ? School(kind - 9) : School::None;
	}

	struct Event
	{
		School element;
		Phase phase;
		float x, y, z, radius;
		float progress, seed, strength;
		float seconds = 1.f;			// how long it lasts, progress runs from 0 to 1 in it
		float floor = 0.f;				// how far the ground is below, for Charge and Release
		float dx = 0.f, dy = 0.f, dz = 1.f;	// where it flies, for Flight
		bool painted = false;			// fire in the painted style of the eruption: bands of color, no smoke
		unsigned short skillID = 0;	// shared phases can have different visuals, e.g. Ice Rain and Ice Storm

		float rainHeight() const { return skillID == iceRainTick ? 24.f : 12.f; }
	};

	// Old effects of the skill table (TSFX.tcd) that the new ones take the place of. Only their sound stays.
	constexpr bool replaced(unsigned sfx)
	{
		return sfx == 300 || sfx == 318 || sfx == 321 || sfx == 323 || sfx == 324 || sfx == 332;
	}

	// Set by the renderer while it can draw spells. Without it the old effects are all there is.
	inline bool& shown() { static bool on = false; return on; }

	// Sizes in meters and milliseconds for the camera of the game: 8 m behind the caster, targets another 10 to 20 m
	// away. height is the target's, range the skill's area.
	struct Look { float radius; unsigned duration; float strength; };
	inline Look look(Phase phase, School element, float height, float range)
	{
		const bool frost = element == School::Frost, fire = element == School::Fire;
		const auto limit = [](float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; };
		switch (phase)
		{
		case Phase::Charge:		return {1.55f, 0, 1.f};		// as long as the cast
		case Phase::Release:	return {1.7f, 480, 1.f};
		case Phase::Flight:		return {.95f, 0, 1.1f};
		case Phase::Ground:		return {limit(range * .6f, 2.4f, 6.5f), frost ? 2600u : fire ? 2100u : 1500u, 1.25f};
		case Phase::Rain:		return {5.5f, 1950, 1.2f};		// again every second
		case Phase::Eruption:	return {7.6f, 1900, 1.2f};		// "Pillar of Lava"
		default:				return {limit(height * 1.15f, 1.9f, 3.2f), frost ? 1900u : fire ? 1700u : 950u, 1.3f};
		}
	}

	constexpr unsigned capacity = 16;
	struct Frame
	{
		Event events[capacity] = {};
		float priorities[capacity] = {};
		unsigned count = 0;
		unsigned quality = 2;
		float aimX = -1.f, aimY = -1.f;

		// Prefer the player's spells, then nearby ones. Ties keep submission order.
		void offer(Event event, float priority)
		{
			unsigned i = count;
			while (i && priorities[i-1] < priority)
			{
				if (i < capacity)
				{
					events[i] = events[i-1];
					priorities[i] = priorities[i-1];
				}
				--i;
			}
			if (i == capacity) return;
			events[i] = event;
			priorities[i] = priority;
			if (count < capacity) ++count;
		}
	};
}
