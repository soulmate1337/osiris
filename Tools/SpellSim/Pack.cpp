// Pack <explosion.raw> <flame.raw> <comet.raw> <mist.raw> <SpellFX.bc5>
// Three layers of 2048 x 2048 with mipmaps, 8 x 8 pictures each: blast; flame and comet, 32 each; mist.
// Plain BC5 blocks as bgfx::createTexture2D takes them: light and temperature of the three layers, large to small,
// then sunlight and opacity of the three.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <omp.h>

// One channel of 4 x 4 pixels: two ends and eight steps between them, the ends moved in a little if that fits better.
static void pack4(const float* in, uint8_t* out)
{
	int v[16], lo = 255, hi = 0;
	for (int i = 0; i < 16; ++i) { v[i] = int(in[i] * 255.f + .5f); lo = std::min(lo, v[i]); hi = std::max(hi, v[i]); }
	int best = 1 << 30;
	const int reach = std::min(4, (hi - lo) / 8);
	for (int a = 0; a <= reach; ++a) for (int b = 0; b <= reach; ++b)
	{
		const int top = hi - a, low = lo + b;
		int step[8] = {top, low}, miss = 0;
		for (int i = 1; i < 7; ++i) step[i + 1] = top > low ? ((7 - i) * top + i * low + 3) / 7 : low;
		uint64_t bits = 0;
		for (int i = 0; i < 16; ++i)
		{
			int pick = 0, far = 1 << 30;
			for (int k = 0; k < (top > low ? 8 : 1); ++k) { const int d = (v[i] - step[k]) * (v[i] - step[k]); if (d < far) { far = d; pick = k; } }
			miss += far; bits |= uint64_t(pick) << (3 * i);
		}
		if (miss >= best) continue;
		best = miss; out[0] = uint8_t(top); out[1] = uint8_t(low);
		for (int i = 0; i < 6; ++i) out[2 + i] = uint8_t(bits >> (8 * i));
	}
}


int main(int argc, char** argv)
{
	if (argc < 6) { puts("Pack <explosion.raw> <flame.raw> <comet.raw> <mist.raw> <SpellFX.bc5>"); return 1; }
	constexpr int S = 2048;
	std::vector<std::vector<float>> layers(3, std::vector<float>(size_t(S) * S * 4));
	const struct { int file, layer, first; } parts[] = {{1, 0, 0}, {2, 1, 0}, {3, 1, 32}, {4, 2, 0}};
	for (const auto& part : parts)
	{
		FILE* f = fopen(argv[part.file], "rb");
		if (!f) return 2;
		std::vector<uint8_t> shot(256 * 256 * 4);
		for (int n = part.first; n < 64 && fread(shot.data(), 1, shot.size(), f) == shot.size(); ++n)
			for (int y = 0; y < 256; ++y)
				for (int x = 0; x < 256; ++x)
				{
					// Pictures end in nothing, so filtering never brings in the neighbour.
					const int rim = std::min(std::min(x, 255 - x), std::min(y, 255 - y));
					const float keep = std::min(1.f, rim / 14.f);
					for (int c = 0; c < 4; ++c)
						layers[part.layer][((n / 8 * 256 + y) * size_t(S) + n % 8 * 256 + x) * 4 + c] =
							shot[(y * 256 + x) * 4 + c] / 255.f * (c == 1 ? 1.f : keep);
				}
		fclose(f);
	}
	FILE* out = fopen(argv[5], "wb");
	if (!out) return 3;
	omp_set_num_threads(8);
	for (int pair = 0; pair < 4; pair += 2)
		for (auto level : layers)
			for (int size = S; size; size /= 2)
			{
				const int blocks = std::max(1, size / 4);
				std::vector<uint8_t> packed(size_t(blocks) * blocks * 16);
#pragma omp parallel for schedule(dynamic, 4)
				for (int by = 0; by < blocks; ++by) for (int bx = 0; bx < blocks; ++bx) for (int c = 0; c < 2; ++c)
				{
					float v[16];
					for (int i = 0; i < 16; ++i)
						v[i] = level[(size_t((by * 4 + i / 4) % size) * size + (bx * 4 + i % 4) % size) * 4 + pair + c];
					pack4(v, &packed[(size_t(by) * blocks + bx) * 16 + c * 8]);
				}
				fwrite(packed.data(), 1, packed.size(), out);
				const int half = size / 2;
				std::vector<float> next(size_t(half) * half * 4);
				for (int y = 0; y < half; ++y) for (int x = 0; x < half; ++x) for (int c = 0; c < 4; ++c)
					next[(size_t(y) * half + x) * 4 + c] = .25f * (level[(size_t(y) * 2 * size + x * 2) * 4 + c] + level[(size_t(y) * 2 * size + x * 2 + 1) * 4 + c] +
						level[((size_t(y) * 2 + 1) * size + x * 2) * 4 + c] + level[((size_t(y) * 2 + 1) * size + x * 2 + 1) * 4 + c]);
				level.swap(next);
			}
	fclose(out);
}
