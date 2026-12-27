#include "../../Lib/Own/Engine Lib/Engine Lib/SpellFX.h"
#include "../../Lib/Own/Engine Lib/Engine Lib/SpellAtlas.h"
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
