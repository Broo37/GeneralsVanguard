/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 0 Hour Remastered contributors
**	Copyright 2026 GeneralsX contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// The CPU half of the 3D ground fog: the noise and the shader's constants. Plain sums, no device, so tests/gx can check them.
// Adapted from 0 Hour Remastered (Core/Libraries/Source/D3D8on11/d3d8on11_cloudsetup.h, GPL-3.0-or-later): its fog shape only,
// one struct per cloud, two qualities.
#pragma once

#include <math.h>
#include <stdint.h>
#include <string.h>

namespace GXRender { namespace FogMath {

const int kNoise = 64;			// the noise's side (64^3 RGBA8 = 1 MB)
const int kMax = 96;			// = GX_FOG_MAX
const int kGroundN = 6;			// = GX_FOG_GROUND_N
const int kGroundVec = 9;

inline int steps(unsigned q) { return q ? 40 : 24; }
inline int lightSteps(unsigned q) { return q ? 4 : 2; }
inline int shadowSteps(unsigned q) { return q ? 4 : 0; }
inline float minStep(unsigned q) { return q ? 0.06f : 0.1f; }	// the shortest step, x the fog's height
inline float scale(unsigned q) { return q ? 0.5f : 0.375f; }	// the small picture's side / the target's
const int kBlastSteps = 48;	// a blast's own number (gx_fog_blast.frag jumps over empty space)
inline float budget(unsigned q) { return q ? 2.0f : 1.5f; }		// small pictures marched at full steps; the rest get half

struct Cloud	// std140: every member a vec4
{
	float rect[4];		// clip space x0, y0, x1, y1 (y up)
	float c0[4];		// position, radius
	float c1[4];		// height, opacity, extinction per world unit at density 1, steps
	float c2[4];		// lit colour, 1 / noise scale
	float c3[4];		// shade colour, churn
	float c4[4];		// glow colour, 1 / glow radius
	float c5[4];		// glow position (a blast: the ground's slope x, y, its burning), ground shadow
	float c6[4];		// noise offset, density
	float c7[4];		// shape 0..3
	float c8[4];		// shape 4..5, light march length, kind
	float boxMin[4], boxMax[4];
	float terrain[kGroundVec][4];
};

struct Constants
{
	float lin[4];		// the projection's _33, _34, _43, _44
	float depthMap[4];	// viewport MinZ, 1 / (MaxZ - MinZ), 0, 0
	float k[4];			// pixel -> view slope: x / d = px * k0 + k1, y / d = py * k2 + k3
	float camPos[4];	// w: the clock
	float right[4];
	float up[4];
	float fwd[4];
	float sun[4];
	float sunColor[4];
	float sky[4];
	float ground[4];
	float low[4];		// target pixels per small pixel (x, y), the shortest step, ground shadow steps
	float low2[4];		// steps towards the sun, the small picture's width, height, 0
	float fogRect[4];	// clip space, all fog + a small pixel's margin
	Cloud clouds[kMax];
};
inline size_t bytes(int n) { return sizeof(Constants) - sizeof(Cloud) * size_t(kMax - n); }

// ---- the noise: tileable, hashes only

inline uint32_t hash3(int x, int y, int z, uint32_t salt)
{
	uint32_t h = (uint32_t)x * 0x8da6b343u ^ (uint32_t)y * 0xd8163841u ^ (uint32_t)z * 0xcb1ab31fu ^ salt * 0x9e3779b9u;
	h ^= h >> 15;
	h *= 0x2c1b3c6du;
	h ^= h >> 12;
	h *= 0x297a2d39u;
	h ^= h >> 15;
	return h;
}
inline float h01(uint32_t h) { return (float)(h & 0xffffffu) / 16777216.0f; }
inline int wrap(int v, int p) { v %= p; return v < 0 ? v + p : v; }
inline float fade(float t) { return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f); }
inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
inline float remap(float v, float lo0, float hi0, float lo1, float hi1) { return lo1 + (v - lo0) / (hi0 - lo0 > 1e-6f ? hi0 - lo0 : 1e-6f) * (hi1 - lo1); }

inline float perlin(float x, float y, float z, int p, uint32_t salt)
{
	const int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
	const float fx = x - ix, fy = y - iy, fz = z - iz;
	static const float g[12][3] = { {1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},{1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},{0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1} };
	float v[8];
	for (int c = 0; c < 8; ++c)
	{
		const int dx = c & 1, dy = (c >> 1) & 1, dz = (c >> 2) & 1;
		const float* gg = g[hash3(wrap(ix + dx, p), wrap(iy + dy, p), wrap(iz + dz, p), salt) % 12u];
		v[c] = gg[0] * (fx - dx) + gg[1] * (fy - dy) + gg[2] * (fz - dz);
	}
	const float u = fade(fx), w = fade(fy), t = fade(fz);
	const float a = v[0] + (v[1] - v[0]) * u, b = v[2] + (v[3] - v[2]) * u, c = v[4] + (v[5] - v[4]) * u, d = v[6] + (v[7] - v[6]) * u;
	const float e = a + (b - a) * w, f = c + (d - c) * w;
	return e + (f - e) * t;
}

// 1 - the distance to the nearest feature point: round billows
inline float worley(float x, float y, float z, int p, uint32_t salt)
{
	const int ix = (int)floorf(x), iy = (int)floorf(y), iz = (int)floorf(z);
	float best = 9.0f;
	for (int dz = -1; dz <= 1; ++dz)
		for (int dy = -1; dy <= 1; ++dy)
			for (int dx = -1; dx <= 1; ++dx)
			{
				const int cx = ix + dx, cy = iy + dy, cz = iz + dz;
				const uint32_t h = hash3(wrap(cx, p), wrap(cy, p), wrap(cz, p), salt);
				const float ax = cx + h01(h) - x, ay = cy + h01(h * 747796405u + 1u) - y, az = cz + h01(h * 2891336453u + 7u) - z;
				const float d2 = ax * ax + ay * ay + az * az;
				if (d2 < best)
					best = d2;
			}
	const float d = sqrtf(best);
	return d < 1.0f ? 1.0f - d : 0.0f;
}

// rgba (n^3 x 4, x fastest): R = Perlin-Worley billows, G / B = Worley detail at two sizes, A = Perlin; each channel stretched
// to the full range (mean to the middle, two standard deviations to either end)
inline void makeNoise(unsigned char* rgba, int n)
{
	const size_t count = (size_t)n * n * n;
	float* vals = new float[count * 4];
	for (int z = 0; z < n; ++z)
		for (int y = 0; y < n; ++y)
			for (int x = 0; x < n; ++x)
			{
				const float u = (x + 0.5f) / n, v = (y + 0.5f) / n, w = (z + 0.5f) / n;
				float pf = 0.0f, amp = 1.0f, norm = 0.0f;
				for (int o = 0, f = 4; o < 4; ++o, f *= 2, amp *= 0.5f)
				{
					pf += amp * perlin(u * f, v * f, w * f, f, 11u + o);
					norm += amp;
				}
				pf = clamp01(pf / norm * 0.9f + 0.5f);
				const float w1 = worley(u * 4, v * 4, w * 4, 4, 101u), w2 = worley(u * 8, v * 8, w * 8, 8, 102u);
				const float w3 = worley(u * 16, v * 16, w * 16, 16, 103u), w4 = worley(u * 32, v * 32, w * 32, 32, 104u);
				const float wl = w1 * 0.625f + w2 * 0.25f + w3 * 0.125f;
				float* o = vals + 4 * ((size_t)(z * n + y) * n + x);
				o[0] = clamp01(remap(pf, wl - 1.0f, 1.0f, 0.0f, 1.0f)) * 0.5f + wl * 0.5f;
				o[1] = w2 * 0.625f + w3 * 0.25f + w4 * 0.125f;
				o[2] = w3 * 0.625f + w4 * 0.375f;
				o[3] = pf;
			}
	for (int ch = 0; ch < 4; ++ch)
	{
		double s = 0.0, s2 = 0.0;
		for (size_t i = 0; i < count; ++i)
		{
			s += vals[i * 4 + ch];
			s2 += (double)vals[i * 4 + ch] * vals[i * 4 + ch];
		}
		const double mean = s / count, var = s2 / count - mean * mean;
		const float sd = var > 1e-12 ? (float)sqrt(var) : 1.0f;
		for (size_t i = 0; i < count; ++i)
			rgba[i * 4 + ch] = (unsigned char)(clamp01(0.5f + (vals[i * 4 + ch] - (float)mean) / (4.0f * sd)) * 255.0f + 0.5f);
	}
	delete[] vals;
}

// ---- the frame

struct View
{
	float p11, p22, p31, p32, p33, p34, p43, p44;	// the projection, D3D row vectors
	float minZ, maxZ;
	double vx, vy, vw, vh;		// the viewport, in the target's pixels
	unsigned width, height;		// the target
	unsigned lowW, lowH;		// the small picture
};

inline bool ok(float v, float lo, float hi) { return v >= lo && v <= hi; }	// false for NaN

template <class C> inline bool usable(const C& c)
{
	bool good = ok(c.radius, 1.0f, 5000.0f) && ok(c.height, 1.0f, 5000.0f) && ok(c.density, 0.001f, 8.0f) && ok(c.opacity, 0.002f, 1.0f)
		&& ok(c.noiseScale, 4.0f, 5000.0f) && ok(c.churn, 0.0f, 8.0f) && ok(c.shadow, 0.0f, 1.0f) && ok(c.seed, 0.0f, 1000.0f)
		&& ok(c.x, -1e6f, 1e6f) && ok(c.y, -1e6f, 1e6f) && ok(c.z, -1e6f, 1e6f) && ok(c.glowZ, -1e6f, 1e6f) && ok(c.glowRadius, 0.0f, 5000.0f)
		&& c.kind <= 2u && ok(c.slopeX, -1.0f, 1.0f) && ok(c.slopeY, -1.0f, 1.0f) && ok(c.scroll, -1e6f, 1e6f);
	for (int k = 0; k < 3; ++k)
		good = good && ok(c.lit[k], 0.0f, 4.0f) && ok(c.shade[k], 0.0f, 4.0f) && ok(c.glow[k], 0.0f, 64.0f);
	for (int k = 0; k < 6; ++k)
		good = good && ok(c.shape[k], -100.0f, 100.0f);
	for (float g : c.ground)
		good = good && ok(g, -5000.0f, 5000.0f);
	return good;
}

// Fills c (back to front) from f (GxFogFrame's fields) and returns how many clouds are on the screen.
template <class F> inline int build(const F& f, const View& v, Constants& c)
{
	memset(&c, 0, sizeof(c));
	const unsigned q = f.quality ? 1u : 0u;
	const float flip = v.p34 < 0.0f ? -1.0f : 1.0f;
	if (!(v.vw >= 1.0) || !(v.vh >= 1.0) || !v.width || !v.height || !v.lowW || !v.lowH || !(fabsf(v.p11) > 1e-6f) || !(fabsf(v.p22) > 1e-6f))
		return 0;
	c.lin[0] = v.p33;
	c.lin[1] = v.p34;
	c.lin[2] = v.p43;
	c.lin[3] = v.p44;
	c.depthMap[0] = v.minZ;
	c.depthMap[1] = v.maxZ > v.minZ ? 1.0f / (v.maxZ - v.minZ) : 1.0f;
	const double k0 = 2.0 / (v.vw * v.p11), k1 = (-2.0 * v.vx / v.vw - 1.0 - flip * v.p31) / v.p11;
	const double k2 = -2.0 / (v.vh * v.p22), k3 = (2.0 * v.vy / v.vh + 1.0 - flip * v.p32) / v.p22;
	c.k[0] = (float)k0;
	c.k[1] = (float)k1;
	c.k[2] = (float)k2;
	c.k[3] = (float)k3;
	// the view's rows are the camera's axes in the world; the camera sits at -R^T t
	const float* m = f.view;
	for (int k = 0; k < 3; ++k)
	{
		c.right[k] = m[k];
		c.up[k] = m[4 + k];
		c.fwd[k] = flip * m[8 + k];
		c.camPos[k] = -(m[k] * m[3] + m[4 + k] * m[7] + m[8 + k] * m[11]);
	}
	c.camPos[3] = f.time;
	float sun[3] = { 0.0f, 0.0f, 1.0f };
	const float sl = sqrtf(f.sunTowards[0] * f.sunTowards[0] + f.sunTowards[1] * f.sunTowards[1] + f.sunTowards[2] * f.sunTowards[2]);
	if (sl > 1e-6f && f.sunTowards[2] > 0.0f)
		for (int k = 0; k < 3; ++k)
			sun[k] = f.sunTowards[k] / sl;
	if (sun[2] < 0.25f)	// a very low sun would make the ground shadow endless: 14 degrees at least
	{
		const float h = sqrtf(sun[0] * sun[0] + sun[1] * sun[1]);
		const float s = h > 1e-6f ? 0.9682f / h : 0.0f;
		sun[0] *= s;
		sun[1] *= s;
		sun[2] = 0.25f;
	}
	for (int k = 0; k < 3; ++k)
	{
		c.sun[k] = sun[k];
		c.sunColor[k] = f.sunColor[k];
		c.sky[k] = f.skyColor[k];
		c.ground[k] = f.groundColor[k];
	}

	struct Item { int index; float depth, x0, y0, x1, y1, mn[3], mx[3]; };
	Item items[kMax];
	int n = 0;
	const double lx = v.vx > 0.0 ? v.vx : 0.0, ly = v.vy > 0.0 ? v.vy : 0.0;
	const double hx = v.vx + v.vw < v.width ? v.vx + v.vw : v.width, hy = v.vy + v.vh < v.height ? v.vy + v.vh : v.height;
	for (unsigned i = 0; i < f.count && i < (unsigned)kMax; ++i)
	{
		const auto& cl = f.clouds[i];
		if (!usable(cl))
			continue;
		Item& it = items[n];
		const float r = cl.radius * 1.08f;
		float gLo = 0.0f, gHi = 0.0f;
		for (float g : cl.ground)
		{
			gLo = g < gLo ? g : gLo;
			gHi = g > gHi ? g : gHi;
		}
		it.mn[0] = cl.x - r;
		it.mn[1] = cl.y - r;
		it.mn[2] = cl.z + gLo - cl.height * 0.04f - 2.0f;
		it.mx[0] = cl.x + r;
		it.mx[1] = cl.y + r;
		it.mx[2] = cl.z + gHi + cl.height * 1.06f;
		const bool blast = cl.kind != 0u;
		if (blast)	// as far as its light reaches; on a hillside the ground lies lower on one side
		{
			const float slope = 0.6f * cl.radius * (fabsf(cl.slopeX) + fabsf(cl.slopeY));
			for (int k = 0; k < 2; ++k)
			{
				it.mn[k] = (k ? cl.y : cl.x) - cl.radius;
				it.mx[k] = (k ? cl.y : cl.x) + cl.radius;
			}
			it.mn[2] = cl.z - 30.0f - slope;
			it.mx[2] = cl.z + cl.height * (cl.kind == 2u ? 1.45f : 1.0f) + 60.0f + slope;	// (a mushroom stands higher)
		}
		// what is drawn includes the ground shadow, away from the sun
		float smn[3] = { it.mn[0], it.mn[1], it.mn[2] }, smx[3] = { it.mx[0], it.mx[1], it.mx[2] };
		if (!blast && cl.shadow > 0.0f && shadowSteps(q) > 0)
		{
			const float reach = cl.height * 1.06f / sun[2], ox = -sun[0] * reach, oy = -sun[1] * reach;
			if (ox < 0.0f) smn[0] += ox; else smx[0] += ox;
			if (oy < 0.0f) smn[1] += oy; else smx[1] += oy;
			smn[2] -= cl.height * 0.25f + 20.0f;
		}
		bool behind = false, allBehind = true;
		double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
		for (int k = 0; k < 8; ++k)
		{
			const float p[3] = { (k & 1) ? smx[0] : smn[0], (k & 2) ? smx[1] : smn[1], (k & 4) ? smx[2] : smn[2] };
			const float x = p[0] * m[0] + p[1] * m[1] + p[2] * m[2] + m[3];
			const float y = p[0] * m[4] + p[1] * m[5] + p[2] * m[6] + m[7];
			const float d = flip * (p[0] * m[8] + p[1] * m[9] + p[2] * m[10] + m[11]);
			if (!(d > 1.0f))
			{
				behind = true;
				continue;
			}
			allBehind = false;
			const double px = (x / d - k1) / k0, py = (y / d - k3) / k2;
			if (px < x0) x0 = px;
			if (px > x1) x1 = px;
			if (py < y0) y0 = py;
			if (py > y1) y1 = py;
		}
		if (allBehind)
			continue;
		if (behind)	// the camera is inside or beside the box: the whole view
		{
			x0 = lx; y0 = ly; x1 = hx; y1 = hy;
		}
		if (x0 < lx) x0 = lx;
		if (y0 < ly) y0 = ly;
		if (x1 > hx) x1 = hx;
		if (y1 > hy) y1 = hy;
		if (!(x1 > x0) || !(y1 > y0))
			continue;
		it.index = (int)i;
		it.depth = flip * (cl.x * m[8] + cl.y * m[9] + 0.5f * (it.mn[2] + it.mx[2]) * m[10] + m[11]);
		it.x0 = (float)floor(x0);
		it.y0 = (float)floor(y0);
		it.x1 = (float)ceil(x1);
		it.y1 = (float)ceil(y1);
		++n;
	}
	for (int i = 1; i < n; ++i)	// back to front
	{
		const Item t = items[i];
		int j = i - 1;
		for (; j >= 0 && items[j].depth < t.depth; --j)
			items[j + 1] = items[j];
		items[j + 1] = t;
	}
	const double sx = (double)v.width / v.lowW, sy = (double)v.height / v.lowH;
	const int full = steps(q), cheap = full / 2;
	const double most = budget(q) * (double)v.lowW * v.lowH * full;
	const double mostBlast = 2.0 * (double)v.lowW * v.lowH * kBlastSteps;	// two that fill the picture; the rest get half
	double spent = 0.0, spentBlast = 0.0, fx0 = 1e9, fy0 = 1e9, fx1 = -1e9, fy1 = -1e9;
	for (int s = n - 1; s >= 0; --s)	// nearest first: the budget
	{
		const Item& it = items[s];
		const auto& cl = f.clouds[it.index];
		Cloud& o = c.clouds[s];
		o.rect[0] = (float)(it.x0 / v.width * 2.0 - 1.0);
		o.rect[1] = (float)(1.0 - it.y0 / v.height * 2.0);
		o.rect[2] = (float)(it.x1 / v.width * 2.0 - 1.0);
		o.rect[3] = (float)(1.0 - it.y1 / v.height * 2.0);
		const float narrow = cl.radius < cl.height ? cl.radius : cl.height;
		const bool blast = cl.kind != 0u;
		const float pos[3] = { cl.x, cl.y, cl.z }, glowAt[3] = { blast ? cl.slopeX : cl.x, blast ? cl.slopeY : cl.y, cl.glowZ };
		const float place[3] = { cl.seed * 37.0f, cl.seed * 53.0f, cl.scroll };	// another place in the noise per seed
		for (int k = 0; k < 3; ++k)
		{
			o.c0[k] = pos[k];
			o.c2[k] = cl.lit[k];
			o.c3[k] = cl.shade[k];
			o.c4[k] = cl.glow[k];
			o.c5[k] = glowAt[k];
			o.c6[k] = place[k];
			o.boxMin[k] = it.mn[k];
			o.boxMax[k] = it.mx[k];
		}
		o.c0[3] = cl.radius;
		o.c1[0] = cl.height;
		o.c1[1] = cl.opacity;
		o.c1[2] = 6.0f / narrow;	// about 6 optical depths through the narrow side at density 1
		o.c2[3] = 1.0f / cl.noiseScale;
		o.c3[3] = cl.churn;
		o.c4[3] = cl.glowRadius > 0.5f ? 1.0f / cl.glowRadius : 0.0f;
		o.c5[3] = cl.shadow;
		o.c6[3] = cl.density;
		for (int k = 0; k < 4; ++k)
			o.c7[k] = cl.shape[k];
		o.c8[0] = cl.shape[4];
		o.c8[1] = cl.shape[5];
		o.c8[2] = narrow * 0.8f;
		o.c8[3] = (float)cl.kind;
		for (int g = 0; g < kGroundN * kGroundN; ++g)
			o.terrain[g / 4][g % 4] = cl.ground[g];
		const double area = (double)(it.x1 - it.x0) * (it.y1 - it.y0) / (sx * sy);
		double& used = blast ? spentBlast : spent;
		const int want = blast ? kBlastSteps : full;
		const int take = used + area * want <= (blast ? mostBlast : most) ? want : (blast ? kBlastSteps / 2 : cheap);
		used += area * take;
		o.c1[3] = (float)take;
		if (it.x0 < fx0) fx0 = it.x0;
		if (it.y0 < fy0) fy0 = it.y0;
		if (it.x1 > fx1) fx1 = it.x1;
		if (it.y1 > fy1) fy1 = it.y1;
	}
	c.low[0] = (float)sx;
	c.low[1] = (float)sy;
	c.low[2] = minStep(q);
	c.low[3] = (float)shadowSteps(q);
	c.low2[0] = (float)lightSteps(q);
	c.low2[1] = (float)v.lowW;
	c.low2[2] = (float)v.lowH;
	if (n)
	{
		fx0 = floor(fx0 / sx - 1.0) * sx;
		fy0 = floor(fy0 / sy - 1.0) * sy;
		fx1 = ceil(fx1 / sx + 1.0) * sx;
		fy1 = ceil(fy1 / sy + 1.0) * sy;
		if (fx0 < 0.0) fx0 = 0.0;
		if (fy0 < 0.0) fy0 = 0.0;
		if (fx1 > v.width) fx1 = v.width;
		if (fy1 > v.height) fy1 = v.height;
		c.fogRect[0] = (float)(fx0 / v.width * 2.0 - 1.0);
		c.fogRect[1] = (float)(1.0 - fy0 / v.height * 2.0);
		c.fogRect[2] = (float)(fx1 / v.width * 2.0 - 1.0);
		c.fogRect[3] = (float)(1.0 - fy1 / v.height * 2.0);
	}
	return n;
}

}} // namespace GXRender::FogMath
