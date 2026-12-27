// Burns, blasts and freezes a small volume of air and renders it as the flipbooks of the spells.
//
//   SpellSim <explosion|flame|comet|mist> <out.raw> [grid] [threads]
//
// Staggered grid, semi-Lagrangian advection, red-black pressure solve, combustion of fuel into heat and soot.
// A picture is 256 x 256 RGBA8: sqrt of the emitted light, its temperature, sunlight scattered by the
// smoke (premultiplied), opacity. post_spell_fs.sc gives them their colors. Pack.cpp makes the texture.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <omp.h>

using Field = std::vector<float>;
static int N;						// cells per side, the volume is 1 x 1 x 1 with the ground at y = 0
static float H;
static inline int at(int x, int y, int z) { return (z * N + y) * N + x; }
static float clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static float smooth(float a, float b, float v) { v = clamp((v - a) / (b - a), 0.f, 1.f); return v * v * (3.f - 2.f * v); }

static float hash(int x, int y, int z)
{
	uint32_t n = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u;
	n = (n ^ (n >> 13)) * 1274126177u;
	return float((n ^ (n >> 16)) & 0xffff) / 65535.f;
}

static float noise(float x, float y, float z)
{
	const float fx = floorf(x), fy = floorf(y), fz = floorf(z);
	const int ix = int(fx), iy = int(fy), iz = int(fz);
	float a = x - fx, b = y - fy, c = z - fz;
	a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
	float r = 0;
	for (int i = 0; i < 8; ++i)
		r += hash(ix + (i & 1), iy + (i >> 1 & 1), iz + (i >> 2)) *
			(i & 1 ? a : 1 - a) * (i >> 1 & 1 ? b : 1 - b) * (i >> 2 ? c : 1 - c);
	return r * 2.f - 1.f;
}

static float fbm(float x, float y, float z)
{
	return noise(x, y, z) * .55f + noise(x * 2.1f + 7, y * 2.1f, z * 2.1f) * .3f + noise(x * 4.3f, y * 4.3f + 3, z * 4.3f) * .15f;
}

// Position in cells of the field, border values continue outside.
static float sample(const Field& f, float x, float y, float z)
{
	x = clamp(x, 0.f, N - 1.001f); y = clamp(y, 0.f, N - 1.001f); z = clamp(z, 0.f, N - 1.001f);
	const int i = int(x), j = int(y), k = int(z);
	const float a = x - i, b = y - j, c = z - k;
	const float* p = &f[at(i, j, k)];
	const int Y = N, Z = N * N;
	const float p0 = (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[Y] * (1 - a) + p[Y + 1] * a) * b;
	const float p1 = (p[Z] * (1 - a) + p[Z + 1] * a) * (1 - b) + (p[Z + Y] * (1 - a) + p[Z + Y + 1] * a) * b;
	return p0 * (1 - c) + p1 * c;
}

struct Rules
{
	float seconds, warmup;			// length of the flipbook, time before its first picture
	int frames;
	bool loop, floor;
	float burn, heat, soot, expand, cool, buoyancy, weight, swirl, fade, wind, drag;
	float zoom, lift;				// half the picture's width, height of its middle
	float glow, thick;				// brightness of the fire, density of the smoke
	float gusts;					// strength of the turbulence pushed into it
};

struct Sim
{
	Field u, v, w, T, S, F, div, p, tmp, a, b, c, fx, fy, fz;
	Rules r;
	std::string kind;
	float time = 0;

	Sim(const std::string& name) : kind(name)
	{
		for (Field* f : {&u, &v, &w, &T, &S, &F, &div, &p, &tmp, &a, &b, &c, &fx, &fy, &fz}) f->assign(size_t(N) * N * N, 0.f);
		//                 sec  warm frames loop  floor burn heat soot expand cool buoy weight swirl fade wind drag zoom lift glow thick gusts
		if (kind == "explosion") r = {1.9f, 0.f, 64, false, true, 8.f, 2.0f, 1.5f, 31.f, 1.f, 2.4f, .05f, .16f, .35f, 0.f, .9f, .5f, .44f, 60.f, 58.f, 3.8f};
		else if (kind == "flame") r = {1.1f, 1.2f, 32, true, true, 6.f, 2.1f, .3f, 5.f, 2.6f, 5.5f, 0.f, .16f, .9f, 0.f, .2f, .42f, .4f, 34.f, 26.f, 2.2f};
		else if (kind == "comet") r = {.8f, .9f, 32, true, false, 7.f, 2.1f, .55f, 6.f, 2.7f, 0.f, 0.f, .18f, 1.1f, 1.6f, 0.f, .42f, .42f, 34.f, 36.f, 3.5f};
		else r = {2.4f, 0.f, 64, false, true, 10.f, 0.f, 1.5f, 26.f, 1.f, 0.f, .9f, .1f, .75f, 0.f, .7f, .5f, .42f, 0.f, 15.f, 2.1f};
		if (kind == "explosion" || kind == "mist") charge();
	}

	// The bomb: a ragged ball of fuel, and lumps of it thrown out ahead of the blast.
	void charge()
	{
		const bool cold = kind == "mist";
		struct Lump { float x, y, z, r, vx, vy, vz; };
		std::vector<Lump> lumps;
		const int count = cold ? 22 : 26;
		for (int i = 0; i < count; ++i)
		{
			const float turn = i * 2.399963f + .5f * hash(i, 1, 5);
			const float up = ((i * 7) % count + hash(i, 2, 5)) / count * (cold ? .3f : 1.f);
			const float side = sqrtf(1.f - up * up), speed = (cold ? 1.7f : 1.2f) + 1.5f * hash(i, 3, 5);
			const float d = .06f + .03f * hash(i, 4, 5);
			lumps.push_back({.5f + cosf(turn) * side * d, (cold ? .05f : .1f) + up * d, .5f + sinf(turn) * side * d,
				.014f + .018f * hash(i, 6, 5), cosf(turn) * side * speed, up * speed, sinf(turn) * side * speed});
		}
#pragma omp parallel for
		for (int k = 0; k < N; ++k) for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
		{
			const float x = (i + .5f) * H, y = (j + .5f) * H, z = (k + .5f) * H;
			const float dx = x - .5f, dy = (y - (cold ? .06f : .11f)) * (cold ? 1.6f : 1.f), dz = z - .5f;
			const float d = sqrtf(dx * dx + dy * dy + dz * dz) + .03f * fbm(x * 31, y * 31, z * 31);
			const int n = at(i, j, k);
			F[n] = (1.05f + .7f * fbm(x * 26 + 9, y * 26, z * 26)) * (1.f - smooth(.055f, .085f, d));
			for (const Lump& l : lumps)
			{
				const float e = sqrtf((x - l.x) * (x - l.x) + (y - l.y) * (y - l.y) + (z - l.z) * (z - l.z)) + .012f * fbm(x * 40, y * 40, z * 40);
				const float m = 1.f - smooth(l.r * .5f, l.r, e);
				if (m <= 0) continue;
				F[n] = std::max(F[n], m); u[n] = l.vx * m; v[n] = l.vy * m; w[n] = l.vz * m;
			}
			T[n] = cold ? 0.f : F[n] * .9f;
		}
	}

	void feed(float dt)
	{
		if (kind != "flame" && kind != "comet") return;
		const bool comet = kind == "comet";
#pragma omp parallel for
		for (int k = 0; k < N; ++k) for (int j = 0; j < N * 2 / 5; ++j) for (int i = 0; i < N; ++i)
		{
			const float x = (i + .5f) * H, y = (j + .5f) * H, z = (k + .5f) * H;
			const float dx = x - .5f, dz = z - .5f, dy = comet ? y - .17f : (y - .035f) * 2.6f;
			const float n1 = fbm(x * 13, y * 13 - time * 5.f, z * 13 + time * 2.3f);
			const float d = sqrtf(dx * dx + dy * dy + dz * dz) + (comet ? .03f : .06f) * n1;
			const float m = 1.f - smooth(comet ? .055f : .075f, comet ? .095f : .15f, d);
			if (m <= 0) continue;
			const int n = at(i, j, k);
			const float gain = std::min(1.f, dt * 22.f) * m;
			F[n] += (std::max(0.f, .7f + 1.9f * n1) - F[n]) * gain;
			T[n] += (1.f - T[n]) * gain * .7f;
			if (comet) v[n] += (.15f - v[n]) * std::min(1.f, dt * 30.f) * m;
		}
	}

	void advect(Field& f, float dt, float ox, float oy, float oz)
	{
		const float s = dt / H;
#pragma omp parallel for
		for (int k = 0; k < N; ++k) for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
		{
			// Midpoint back trace. (ox, oy, oz) is the place of the value in its cell.
			auto speed = [&](float x, float y, float z, float& su, float& sv, float& sw)
			{
				su = sample(u, x + .5f, y, z); sv = sample(v, x, y + .5f, z); sw = sample(w, x, y, z + .5f);
			};
			const float x = i + ox, y = j + oy, z = k + oz;
			float su, sv, sw;
			speed(x, y, z, su, sv, sw);
			speed(x - su * s * .5f, y - sv * s * .5f, z - sw * s * .5f, su, sv, sw);
			tmp[at(i, j, k)] = sample(f, i - su * s, j - sv * s, k - sw * s);
		}
	}

	// MacCormack: trace there and back, take half of the error away, within the values around the start.
	void carry(Field& f, float dt)
	{
		const float s = dt / H;
		advect(f, dt, 0, 0, 0);
		a.swap(tmp);
		auto speed = [&](int i, int j, int k, float& su, float& sv, float& sw)
		{
			su = sample(u, i + .5f, float(j), float(k)); sv = sample(v, float(i), j + .5f, float(k)); sw = sample(w, float(i), float(j), k + .5f);
		};
#pragma omp parallel for
		for (int k = 0; k < N; ++k) for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i)
		{
			float su, sv, sw;
			speed(i, j, k, su, sv, sw);
			const int n = at(i, j, k);
			const float back = sample(a, i + su * s, j + sv * s, k + sw * s);
			float value = a[n] + .5f * (f[n] - back);
			const int x = int(clamp(i - su * s, 0, N - 2.f)), y = int(clamp(j - sv * s, 0, N - 2.f)), z = int(clamp(k - sw * s, 0, N - 2.f));
			float lo = 1e9f, hi = -1e9f;
			for (int c8 = 0; c8 < 8; ++c8)
			{
				const float q = f[at(x + (c8 & 1), y + (c8 >> 1 & 1), z + (c8 >> 2))];
				lo = std::min(lo, q); hi = std::max(hi, q);
			}
			tmp[n] = value < lo || value > hi ? a[n] : value;
		}
		f.swap(tmp);
	}

	void step(float dt)
	{
		feed(dt);
		// Fire
#pragma omp parallel for
		for (int n = 0; n < N * N * N; ++n)
		{
			const float burnt = F[n] * (1.f - expf(-r.burn * dt));
			F[n] -= burnt;
			T[n] += burnt * r.heat;
			S[n] += burnt * r.soot;
			div[n] = burnt / dt * r.expand / r.burn;
			T[n] -= dt * r.cool * (T[n] * .55f + .8f * T[n] * T[n] * T[n]);
			if (T[n] < 0) T[n] = 0;
			S[n] *= 1.f - dt * r.fade;
		}
		// Curl of the flow, then forces: lift, swirls that numeric smoothing took away, wind.
#pragma omp parallel for
		for (int k = 1; k < N - 1; ++k) for (int j = 1; j < N - 1; ++j) for (int i = 1; i < N - 1; ++i)
		{
			const int n = at(i, j, k), Y = N, Z = N * N;
			a[n] = (w[n + Y] - w[n - Y] - v[n + Z] + v[n - Z]) * .5f;
			b[n] = (u[n + Z] - u[n - Z] - w[n + 1] + w[n - 1]) * .5f;
			c[n] = (v[n + 1] - v[n - 1] - u[n + Y] + u[n - Y]) * .5f;
			tmp[n] = sqrtf(a[n] * a[n] + b[n] * b[n] + c[n] * c[n]);
		}
#pragma omp parallel for
		for (int k = 1; k < N - 1; ++k) for (int j = 1; j < N - 1; ++j) for (int i = 1; i < N - 1; ++i)
		{
			const int n = at(i, j, k), Y = N, Z = N * N;
			const float matter = std::min(1.f, S[n] * 3.f + T[n] * 2.f + F[n]);
			fx[n] = fy[n] = fz[n] = 0;
			if (matter < .002f) continue;
			float gx = tmp[n + 1] - tmp[n - 1], gy = tmp[n + Y] - tmp[n - Y], gz = tmp[n + Z] - tmp[n - Z];
			const float l = 1.f / (sqrtf(gx * gx + gy * gy + gz * gz) + 1e-5f);
			gx *= l; gy *= l; gz *= l;
			const float e = r.swirl * dt / H * matter;
			// Eddies of about a tenth and a twentieth of the volume, stronger where it is hot.
			const float g = r.gusts * dt * matter * (.35f + std::min(1.f, T[n])), x = i * H * 11, y = j * H * 11 - time * 2.5f, z = k * H * 11;
			fx[n] = e * (gy * c[n] - gz * b[n]) + g * (noise(x, y, z) + noise(x * 2 + 5, y * 2, z * 2));
			fy[n] = e * (gz * a[n] - gx * c[n]) + g * (noise(x + 31, y, z) + noise(x * 2 + 36, y * 2, z * 2)) + dt * (r.buoyancy * T[n] - r.weight * S[n]);
			fz[n] = e * (gx * b[n] - gy * a[n]) + g * (noise(x, y, z + 57) + noise(x * 2 + 5, y * 2, z * 2 + 57));
		}
#pragma omp parallel for
		for (int k = 2; k < N - 1; ++k) for (int j = 2; j < N - 1; ++j) for (int i = 2; i < N - 1; ++i)
		{
			const int n = at(i, j, k);
			u[n] += .5f * (fx[n] + fx[n - 1]); v[n] += .5f * (fy[n] + fy[n - N]); w[n] += .5f * (fz[n] + fz[n - N * N]);
		}
		if (r.drag > 0)
		{
			const float keep = expf(-r.drag * dt);
#pragma omp parallel for
			for (int n = 0; n < N * N * N; ++n) { u[n] *= keep; v[n] *= keep; w[n] *= keep; }
		}
		if (r.wind > 0)
#pragma omp parallel for
			for (int k = 0; k < N; ++k) for (int i = 0; i < N; ++i) for (int j = 0; j < 3; ++j)
			{
				const int n = at(i, j, k);
				u[n] = .25f * noise(i * H * 6, time * 6, k * H * 6); w[n] = .25f * noise(i * H * 6 + 40, time * 6, k * H * 6);
				v[n] = r.wind * (1.f + .15f * noise(i * H * 5, time * 5, k * H * 5));
			}
		project();
		// Values sit at faces (velocity) or centers (rest); index space is shared, only the trace differs.
		advect(u, dt, -.5f, 0, 0); a.swap(tmp);
		advect(v, dt, 0, -.5f, 0); b.swap(tmp);
		advect(w, dt, 0, 0, -.5f); c.swap(tmp);
		Field nu, nv, nw; nu.swap(a); nv.swap(b); nw.swap(c);
		a.assign(size_t(N) * N * N, 0.f); b.assign(size_t(N) * N * N, 0.f); c.assign(size_t(N) * N * N, 0.f);
		carry(T, dt); carry(S, dt); carry(F, dt);
		u.swap(nu); v.swap(nv); w.swap(nw);
		time += dt;
	}

	void project()
	{
#pragma omp parallel for
		for (int k = 1; k < N - 1; ++k) for (int i = 1; i < N - 1; ++i)
		{
			if (r.floor) v[at(i, 0, k)] = v[at(i, 1, k)] = 0;
			for (int j = 1; j < N - 1; ++j)
			{
				const int n = at(i, j, k);
				tmp[n] = H * (u[n + 1] - u[n] + v[n + N] - v[n] + w[n + N * N] - w[n] - div[n] * H);
			}
		}
		const float over = 1.88f;
		for (int pass = 0; pass < 44; ++pass)
#pragma omp parallel for
			for (int k = 1; k < N - 1; ++k) for (int j = 1; j < N - 1; ++j)
			{
				const int Y = N, Z = N * N;
				const bool ground = r.floor && j == 1;
				const bool blown = r.wind > 0 && j == 1;
				for (int i = 1 + ((k + j + pass) & 1); i < N - 1; i += 2)
				{
					const int n = at(i, j, k);
					const float below = ground || blown ? 0.f : p[n - Y];
					const float sum = p[n - 1] + p[n + 1] + below + p[n + Y] + p[n - Z] + p[n + Z];
					p[n] += over * ((sum - tmp[n]) / (ground || blown ? 5.f : 6.f) - p[n]);
				}
			}
#pragma omp parallel for
		for (int k = 1; k < N - 1; ++k) for (int j = 1; j < N - 1; ++j) for (int i = 1; i < N - 1; ++i)
		{
			const int n = at(i, j, k);
			u[n] -= (p[n] - p[n - 1]) / H;
			if (j > 1) v[n] -= (p[n] - p[n - N]) / H;
			w[n] -= (p[n] - p[n - N * N]) / H;
		}
	}

	static float fire(float t) { return t > .13f ? powf(t - .13f, 2.8f) * 1.3f : 0.f; }

	// Sun from the upper left behind the camera, the light of the fire on its own smoke, a camera that looks down a little.
	void render(std::vector<float>& out)
	{
		const int L = N / 2;
		Field light(size_t(L) * L * L), inner(size_t(L) * L * L), next(inner);
		auto cell = [&](int x, int y, int z) { return (z * L + y) * L + x; };
		const float sx = -.45f, sy = .78f, sz = -.43f;
#pragma omp parallel for schedule(dynamic)
		for (int k = 0; k < L; ++k) for (int j = 0; j < L; ++j) for (int i = 0; i < L; ++i)
		{
			float x = i * 2 + .5f, y = j * 2 + .5f, z = k * 2 + .5f, sum = 0;
			for (int s = 0; s < 60; ++s)
			{
				x += sx * 2; y += sy * 2; z += sz * 2;
				if (x < 0 || y > N - 1 || z < 0 || x > N - 1 || z > N - 1) break;
				sum += sample(S, x, y, z);
			}
			sum *= 2 * H * r.thick * .55f;
			light[cell(i, j, k)] = .72f * expf(-sum) + .28f * expf(-.25f * sum);
			inner[cell(i, j, k)] = fire(sample(T, i * 2 + .5f, j * 2 + .5f, k * 2 + .5f));
		}
		if (r.glow > 0) for (int pass = 0; pass < 14; ++pass)
		{
#pragma omp parallel for
			for (int k = 1; k < L - 1; ++k) for (int j = 1; j < L - 1; ++j) for (int i = 1; i < L - 1; ++i)
			{
				const int n = cell(i, j, k);
				next[n] = .16f * (inner[n - 1] + inner[n + 1] + inner[n - L] + inner[n + L] + inner[n - L * L] + inner[n + L * L]) + .03f * inner[n];
			}
			inner.swap(next);
		}
		auto low = [&](const Field& f, float x, float y, float z)
		{
			x = clamp(x * .5f, 0, L - 1.001f); y = clamp(y * .5f, 0, L - 1.001f); z = clamp(z * .5f, 0, L - 1.001f);
			const int i = int(x), j = int(y), k = int(z); const float a1 = x - i, b1 = y - j, c1 = z - k;
			float v0 = 0;
			for (int q = 0; q < 8; ++q)
				v0 += f[cell(i + (q & 1), j + (q >> 1 & 1), k + (q >> 2))] * (q & 1 ? a1 : 1 - a1) * (q >> 1 & 1 ? b1 : 1 - b1) * (q >> 2 ? c1 : 1 - c1);
			return v0;
		};
		const bool level = kind == "comet";
		const float tilt = level ? 0.f : .26f, ct = cosf(tilt), st = sinf(tilt);
		out.assign(256 * 256 * 4, 0.f);
#pragma omp parallel for schedule(dynamic, 8)
		for (int py = 0; py < 256; ++py) for (int px = 0; px < 256; ++px)
		{
			const float sxp = ((px + .5f) / 128.f - 1.f) * r.zoom, syp = (1.f - (py + .5f) / 128.f) * r.zoom;
			float through = 1, emit = 0, warm = 0, lit = 0;
			const float ds = 1.f / N;
			for (float d = -.75f; d < .75f && through > .01f; d += ds)
			{
				const float x = .5f + sxp, y = r.lift + syp * ct - d * st, z = .5f + syp * st + d * ct;
				if (x < 0 || x > 1 || y < 0 || y > 1 || z < 0 || z > 1) continue;
				const float X = x * N - .5f, Y = y * N - .5f, Z = z * N - .5f;
				const float s = sample(S, X, Y, Z), t = sample(T, X, Y, Z);
				if (s < .0015f && t < .12f) continue;
				// Nothing is cut off hard at the walls of the volume.
				const float wall = smooth(0.f, .06f, std::min(std::min(x, 1 - x), std::min(std::min(z, 1 - z), 1 - y)));
				const float hot = fire(t) * r.glow * wall;
				const float bounce = r.glow > 0 ? low(inner, X, Y, Z) * r.glow * .13f * s * wall : 0.f;
				const float dense = (s * r.thick + .5f * hot) * wall;
				const float part = 1.f - expf(-dense * ds);
				const float glow = (hot + bounce) * ds * through;
				emit += glow; warm += ds * through * (hot * std::min(1.f, t) + bounce * .42f);
				lit += through * part * low(light, X, Y, Z);
				through *= 1.f - part;
			}
			float* o = &out[(py * 256 + px) * 4];
			o[0] = emit; o[1] = emit > 1e-5f ? warm / emit : 0.f; o[2] = lit; o[3] = 1.f - through;
		}
	}
};

int main(int argc, char** argv)
{
	if (argc < 3) { puts("SpellSim <explosion|flame|comet|mist> <out.raw> [grid] [threads]"); return 1; }
	N = argc > 3 ? atoi(argv[3]) : 144; H = 1.f / N;
	omp_set_num_threads(argc > 4 ? atoi(argv[4]) : 4);
	Sim sim(argv[1]);
	const Rules& r = sim.r;
	const int extra = r.loop ? r.frames / 4 : 0;
	const float frame = r.seconds / r.frames;
	const float start = omp_get_wtime();
	auto run = [&](float until)
	{
		while (sim.time < until - 1e-5f)
		{
			float fast = .01f;
#pragma omp parallel
			{
				float mine = 0;
#pragma omp for nowait
				for (int n = 0; n < N * N * N; ++n) mine = std::max(mine, std::max(fabsf(sim.u[n]), std::max(fabsf(sim.v[n]), fabsf(sim.w[n]))));
#pragma omp critical
				fast = std::max(fast, mine);
			}
			const float most = sim.time < .06f && !r.loop ? .004f : .014f;
			sim.step(std::min(until - sim.time, clamp(3.2f * H / fast, .0025f, most)));
		}
	};
	std::vector<std::vector<float>> shots;
	for (int i = 0; i < r.frames + extra; ++i)
	{
		// The blast is quick, the smoke slow: pictures lie closer together at the start.
		const float q = (i + 1.f) / r.frames;
		run(r.loop ? r.warmup + i * frame : r.seconds * (.45f * q * q + .55f * q));
		shots.emplace_back(); sim.render(shots.back());
	}
	// A loop ends in what came before its start.
	for (int i = 0; i < extra; ++i)
	{
		const float k = (i + .5f) / extra;
		auto& head = shots[i]; const auto& tail = shots[r.frames + i];
		for (size_t n = 0; n < head.size(); ++n) head[n] = head[n] * k + tail[n] * (1 - k);
	}
	float peak = 0;
	std::vector<uint8_t> bytes;
	for (int i = 0; i < r.frames; ++i)
		for (size_t n = 0; n < shots[i].size(); n += 4)
		{
			const float* o = &shots[i][n];
			peak = std::max(peak, o[0]);
			bytes.push_back(uint8_t(clamp(sqrtf(o[0] / 6.f), 0, 1) * 255.f + .5f));
			for (int c = 1; c < 4; ++c) bytes.push_back(uint8_t(clamp(o[c], 0, 1) * 255.f + .5f));
		}
	FILE* f = fopen(argv[2], "wb");
	if (!f || fwrite(bytes.data(), 1, bytes.size(), f) != bytes.size()) return 2;
	fclose(f);
	printf("%s: %d pictures, brightest %.1f, %.0f s\n", argv[1], r.frames, peak, omp_get_wtime() - start);
}
