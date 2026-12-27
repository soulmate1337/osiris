#pragma once

// Immutable snapshots passed to the world renderer. No target pointers or gameplay state.
namespace SpellFX
{
	enum class School { None, Fire, Frost, Arcane, Light, Shadow, Blood, Mana, Summon, Spirit, Sand };
	enum class Phase { Charge, Release, Flight, Impact, Ground };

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
	};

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
