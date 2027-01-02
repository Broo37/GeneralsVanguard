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

// A fuel air bomb or a MOAB in the small picture of the 3D ground fog (GxFog.cpp), instead of gx_fog_march.frag for that one cloud.
// Adapted from 0 Hour Remastered's clouds.hlsl (FuelAir, GPL-3.0-or-later), rewritten in GLSL; ours: the last lines of main. The fuel
// vapour hangs, thin flames crawl out through it, a flame front runs out, all of it burns as one low rolling dome behind a wall of
// dust, which is then drawn in and up into dark oily smoke over burning ground.
// Of its Cloud: c7 = dome radius, dome height (x 100), heat, smoke cover; c8.xy = dust wall radius (x 100; 0 = not gone off yet),
// dissolved 0..1; c3 = flash, dust, mist, roll of the rim; c4 = flame front radius, plume height, plume radius (x 10), 1 / pressure
// shell radius; c5 = ground slope x, y, burning ground, then before: reach of the crawling flames (x 80), after: scorched ground;
// c1.x = 200 x its size; c6.w = stretch of the billows.
// GX_NUKE (gx_fog_nuke.frag, ours): a nuclear missile. No vapour and no flames before it; the plume is a mushroom: c4 = stem radius (x 10),
// cap height, cap radius (x 10), and the dome is the fireball first and the smoke round the foot after.
#include "gx_fog_common.glsl"

layout(set = 0, binding = 2) uniform sampler3D uNoise;
layout(set = 0, binding = 3) uniform sampler2D uLowDepth;
layout(location = 0) flat in int iCloud;
layout(location = 0) out vec4 oColour;	// premultiplied colour, what stays of the scene; blended: colour + below x alpha

#define CLOUD u.clouds[iCloud]

struct MarchResult
{
	vec3 col;
	float cover;
	float groundKeep;
};

float sat(float v) { return clamp(v, 0.0, 1.0); }
float ramp(float a, float b, float x) { const float t = sat((x - a) / (b - a)); return t * t * (3.0 - 2.0 * t); }	// smoothstep, also downhill (a > b)
float jitter(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }
vec4 noiseAt(vec3 p) { return textureLod(uNoise, p, 0.0); }
vec3 safeDir(vec3 d) { return mix(d, mix(vec3(-1e-5), vec3(1e-5), greaterThanEqual(d, vec3(0.0))), lessThanEqual(abs(d), vec3(1e-5))); }
void sinCos(float a, out float s, out float c) { s = sin(a); c = cos(a); }

float SMin(float a, float b, float k)
{
	const float h = sat(0.5 + 0.5 * (b - a) / k);
	return mix(b, a, h) - k * h * (1.0 - h);
}

vec3 FuelFire(float h)
{
	h = sat(h);
	const vec3 c = vec3(1.0, 0.055 + h * (0.20 + 0.52 * h), 0.01 + 0.30 * h * h * h * h);
	return c * (0.10 * h + 2.1 * h * h);
}

struct FuelShape
{
	float R, H, Rp, zp, rc, zc, tube;
#ifdef GX_NUKE
	float Rs;
#endif
};

float FuelField(FuelShape f, vec3 q)
{
	const float r = length(q.xy);
	const vec2 e = vec2(r, q.z - 0.18 * f.H);
	const vec2 ax = vec2(f.R, f.H);
	const float k0 = length(e / ax);
	float d = k0 * (k0 - 1.0) / max(length(e / (ax * ax)), 1e-4);
	d = SMin(d, length(vec2(r - f.rc, q.z - f.zc)) - f.tube, 0.45 * f.tube);
#ifdef GX_NUKE
	// a stem, wide at the foot and where it opens into the cap; the cap is a rolling ring under a dome
	const float hs = sat(q.z / max(f.zp, 1.0));
	const float foot = (1.0 - hs) * (1.0 - hs);
	const float stem = max(r - f.Rs * (0.82 + 0.75 * foot * foot + 0.55 * hs * hs * hs * hs), q.z - f.zp);
	d = SMin(d, stem, 0.9 * f.Rs);
	const float ringN = length(vec2(r - 0.60 * f.Rp, (q.z - f.zp + 0.10 * f.Rp) * 1.12)) - 0.38 * f.Rp;
	const vec2 ce = vec2(r, q.z - f.zp), cx = vec2(0.88 * f.Rp, 0.60 * f.Rp);
	const float k1 = length(ce / cx);
	const float domeN = k1 * (k1 - 1.0) / max(length(ce / (cx * cx)), 1e-4);
	return SMin(d, SMin(ringN, domeN, 0.25 * f.Rp), 0.30 * f.Rp);
#else
	// what is drawn in and up: a column under a round curling cap
	const float hz = sat((q.z - 10.0) / max(f.zp - 10.0, 1.0));
	d = SMin(d, length(vec2(r, (q.z - mix(10.0, f.zp, hz)) * 0.85)) - f.Rp * (0.66 + 0.18 * hz), 0.9 * f.Rp);
	const float cap = length(vec2(max(r - 0.55 * f.Rp, 0.0), (q.z - f.zp) * 1.15)) - 0.62 * f.Rp;
	return SMin(d, cap, 0.5 * f.Rp);
#endif
}

/// Sparks torn up from the fire and drawn in to the column: three sheets of cells facing the camera
vec3 FuelEmbers(vec3 O, vec3 dir, float tEnd, float top, float amount)
{
	vec3 sum = vec3(0.0);
	for (int i = 0; i < 3; ++i)
	{
		const float dn = max(dot(dir, u.fwd.xyz), 0.2);
		const float t = (dot(vec3(0.0, 0.0, 35.0) - O, u.fwd.xyz) + (i - 1) * 48.0) / dn;
		const vec3 p = O + dir * t;
		const float size = 14.0 + 6.0 * i;
		vec2 uv = vec2(dot(p, u.right.xyz), dot(p, u.up.xyz));
		uv.x *= 1.0 + 0.0042 * max(uv.y, 0.0);	// drawn in as they climb
		uv.y -= u.camPos.w * (34.0 + 15.0 * i);
		uv.x += 6.0 * sin(uv.y * 0.045 + i * 2.1) + 3.0 * sin(uv.y * 0.13 + i);
		const vec2 cell = floor(uv / size);
		const vec2 rnd = fract(sin(vec2(dot(cell, vec2(127.1, 311.7)), dot(cell, vec2(269.5, 183.3))) + i * 17.0) * 43758.5453);
		const vec2 v = uv - (cell + 0.25 + 0.5 * rnd) * size;
		const float pick = fract(rnd.x * 7.31 + rnd.y * 3.7);
		// fewer and smaller as the fire dies: each goes out by itself
		const float on = sat((pick - mix(1.0, 0.62, sat(amount))) * 8.0);
		const float flick = sat(0.55 + 0.75 * sin(u.camPos.w * (9.0 + 14.0 * rnd.x) + rnd.y * 40.0));
		const float r = length(p.xy);
		const float win = sat(1.3 - r / 130.0) * sat(p.z * 0.1) * sat((top - p.z) / 60.0) * (t < tEnd ? 1.0 : 0.0);
		const float thin = 0.55 + 1.6 * rnd.x;
		const float core = exp(-dot(v * vec2(1.5, 0.42), v * vec2(1.5, 0.42)) * thin);
		sum += (FuelFire(0.60 + 0.35 * rnd.y) * core + vec3(1.3, 0.85, 0.35) * core * core * core) * (on * flick * win);
	}
	return sum;
}

/// Where the ray is inside a flat round layer on the ground (0 .. top high, radius R): the way in and out; in > out = never
void FuelLayer(vec3 O, vec3 dir, float top, float R, float tEnd, out float t0, out float t1)
{
	const float inv = 1.0 / (abs(dir.z) > 1e-4 ? dir.z : -1e-4);
	const float a = (top - O.z) * inv, b = (-1.0 - O.z) * inv;
	const float A = max(dot(dir.xy, dir.xy), 1e-6), B = dot(O.xy, dir.xy), C = dot(O.xy, O.xy) - R * R;
	const float disc = B * B - A * C, sq = sqrt(max(disc, 0.0));
	t0 = max(max(min(a, b), (-B - sq) / A), 0.5);
	t1 = disc > 0.0 ? min(min(max(a, b), (-B + sq) / A), tEnd) : -1.0;
}

/// steps: the quality's march steps, or half of them when the frame's budget is spent (64 = High, all of everything)
MarchResult FuelAir(vec2 px, float tScene, float jit, float steps)
{
#ifdef GX_NUKE
	const int stepsMax = 16 + int(steps * 0.45);	// (taller)
#else
	const int stepsMax = 16 + int(steps * 0.28);
#endif
	const float detail = sat(steps * 0.015625);	// the fixed loops: 12, 12 and 17 steps on High, fewer below
	MarchResult res;
	res.col = vec3(0.0);
	res.cover = 0.0;
	res.groundKeep = 1.0;
	const vec3 D = (px.x * u.k.x + u.k.y) * u.right.xyz + (px.y * u.k.z + u.k.w) * u.up.xyz + u.fwd.xyz;
	const float lenW = length(D);
	const vec2 slope = CLOUD.c5.xy;
	// everything relative to the foot, the ground's slope taken out
	const float size = CLOUD.c1.x * 0.005;
	vec3 O = (u.camPos.xyz - CLOUD.c0.xyz) / size;
	O.z -= dot(O.xy, slope);
	vec3 dir = D / lenW;
	dir.z -= dot(dir.xy, slope);
	const float reach = CLOUD.c0.w / size, opacity = CLOUD.c1.y;
	const float heat = CLOUD.c7.z, cover = CLOUD.c7.w, gone = sat(CLOUD.c8.y);
	const float flash = CLOUD.c3.x, mist = CLOUD.c3.z, roll = CLOUD.c3.w, burn = CLOUD.c5.z, front = CLOUD.c4.x * 10.0;
	const float ringR = CLOUD.c8.x * 100.0, ring = CLOUD.c3.y;
	const bool lit = ringR > 1.0;
	const float crawl = lit ? 0.0 : CLOUD.c5.w * 80.0, scorch = lit ? CLOUD.c5.w : 0.0;
	const float clock = u.camPos.w;
	FuelShape f;
	f.R = max(CLOUD.c7.x * 100.0, 1.0);
	f.H = max(CLOUD.c7.y * 100.0, 1.0);
	f.zp = CLOUD.c4.y * 10.0;
	f.Rp = CLOUD.c4.z * 10.0;
#ifdef GX_NUKE
	f.Rs = max(CLOUD.c4.x * 10.0, 0.5);
#endif
	f.tube = 0.36 * f.H + 0.05 * f.R;
	f.rc = max(f.R - 0.75 * f.tube, 1.0);
	f.zc = 0.75 * f.tube;
	const float tEnd = tScene * lenW / size;
	const bool solid = tScene < 1e8;
	{
		// nothing of it lies outside this ball (its light ends at reach; the dust and the dome are always inside)
		const float A0 = dot(dir, dir), B0 = dot(O, dir), R0 = reach + 40.0;
		const float disc0 = B0 * B0 - A0 * (dot(O, O) - R0 * R0);
		const float sq0 = sqrt(max(disc0, 0.0));
		if (disc0 <= 0.0 || sq0 < B0 || tEnd * A0 < -B0 - sq0)
			return res;
	}
	const vec3 P = O + dir * tEnd;
	const float pr = length(P.xy);
	const float nk = CLOUD.c2.w * 0.25;
	const vec3 off = CLOUD.c6.xyz;
	const float flatRay = ramp(-0.42, -0.24, dir.z);	// > 0 = a camera lower than the game's own: long ways through the flat layers, so their steps are scattered
	const float fresh = ramp(3.0, 26.0, front);	// the front's own light comes up as it sets off: no step
	const float flicker = 0.86 + 0.14 * sin(clock * 11.0) * sin(clock * 17.3 + 1.0);

	float T = 1.0;
	vec3 col = vec3(0.0);
	const vec3 fireLight = FuelFire(heat * 0.62) * vec3(1.0, 0.80, 0.62);

	// the hanging vapour and the flame front running out through it (its own few even steps: thin and soft)
	if (mist > 0.004)
	{
		const float Rm = 122.0, Hm = 46.0;
		const vec3 mn = vec3(-Rm, -Rm, 0.0), mx = vec3(Rm, Rm, Hm);
		const vec3 inv = 1.0 / safeDir(dir);
		const vec3 a = (mn - O) * inv, b = (mx - O) * inv;
		const vec3 lo = min(a, b), hi = max(a, b);
		const float m0 = max(max(max(lo.x, lo.y), lo.z), 0.5), m1 = min(min(min(hi.x, hi.y), hi.z), tEnd);
		if (m1 > m0)
		{
			const int n = 5 + int(7.0 * detail);
			const float dt = (m1 - m0) / n;
			const vec3 day = u.sunColor.rgb;
			const float glowR = 10.0 + 0.55 * crawl;
			for (int k = 0; k < n && T > 0.03; ++k)
			{
				const vec3 q = O + dir * (m0 + (k + 0.25 + 0.5 * jit) * dt);
				const float r = length(q.xy);
				// slowly rolling heaps
				const vec3 np = vec3(q.xy + off.xy, q.z * 1.5 - clock * 4.0) * (nk * 1.15) + vec3(0.016, 0.010, 0.0) * clock;
				const vec4 ns = noiseAt(np);
				const float heap = ns.r * 0.65 + ns.g * 0.35;
				const float edge = ramp(1.04, 0.66, r / Rm + (0.5 - ns.r) * 0.24);
				const float topZ = Hm * (0.34 + 0.72 * heap) * (0.45 + 0.55 * edge);
				const float body = edge * ramp(0.0, -9.0, q.z - topZ);
				const float dd = length(vec3(q.xy, q.z * 1.5 - 18.0)) + ((ns.g - 0.5) * 34.0 + (ns.r - 0.5) * 22.0) * sat(front * 0.06) - front;	// < 0: already burnt
				const float left = front > 0.02 ? ramp(-6.0, 4.0, dd + 10.0 * (1.0 - sat(front * 0.1))) : 1.0;
				const float ext = body * left * mist * (0.020 + 0.050 * heap);
				const float sT = exp(-ext * dt);
				// a cold sheen on the heaps, dark oily folds between them
				const float sheen = sat((heap - 0.20) * 1.6) * sat(0.35 + q.z / max(topZ, 1.0) * 0.75);
				vec3 L = mix(vec3(0.052, 0.054, 0.040), vec3(0.40, 0.41, 0.36), sheen * sheen) * (dot(day, vec3(0.35, 0.45, 0.2)) * 0.65 + day * 0.35 + u.sky.rgb * 0.55);
				vec3 E = vec3(0.0);
				if (crawl > 0.5)
					L += FuelFire(0.66) * (0.55 * flicker * (0.4 + 0.9 * heap) / (1.0 + r * r / (glowR * glowR)));	// lit from inside
				if (front > 0.02)
				{
					const float shell = exp(-dd * dd * (dd > 0.0 ? 0.030 : 0.006)) * sat(1.2 - r / Rm) * sat(1.2 - q.z / Hm);
					E = sat(front * 0.08) * (FuelFire(0.26 + 0.62 * ns.b * (0.5 + heap)) * (0.060 * shell) + vec3(0.08, 0.24, 1.0) * (0.030 * shell * sat(dd * 0.2)));
					L += FuelFire(0.70) * (0.9 * fresh / (1.0 + dd * dd * 0.0016));
				}
				col += T * ((1.0 - sT) * L + E * min(dt, 12.0));
				T *= sT * exp(-dot(E, vec3(0.14)) * dt);
			}
		}
		// its shadow
		if (solid)
			res.groundKeep *= 1.0 - 0.45 * mist * sat(1.35 - pr / 100.0) * mix(1.0, ramp(-20.0, 10.0, pr - front), fresh);
		// thin flames feeling their way out from the spark: worked out on two level sheets, no march
		if (crawl > 0.5)
		{
			for (int k = 0; k < 2; ++k)
			{
				const float tj = (9.0 + 11.0 * k - O.z) / (abs(dir.z) > 0.004 ? dir.z : -0.004);
				const vec3 q = O + dir * tj;
				const float r0 = length(q.xy);
				if (tj > 1.0 && tj < tEnd && r0 < 95.0)
				{
					const vec4 w = noiseAt(vec3(q.xy + off.xy, 31.0 * k + clock * 9.0) * 0.0075);
					const vec2 qw = q.xy + (w.ra - 0.5) * (6.0 + 0.32 * r0);
					const float r = max(length(qw), 0.5);
					const vec4 fn = noiseAt(vec3(qw / r * 0.52, r * 0.0016 + clock * 0.10 + 0.37 * k + off.x * 0.01));
					const float farAt = crawl * (0.45 + 1.0 * fn.g);
					const float vein = abs(fn.a - 0.5) * (6.0 + 0.55 * r);
					const float line0 = exp(-vein * vein * 0.9) + 0.40 * exp(-vein * 0.9);
					const float in1 = ramp(farAt, farAt * 0.72, r);
					const float tip = in1 * ramp(farAt * 0.45, farAt * 0.95, r);
					const float live1 = sat(0.75 + 0.6 * sin(clock * 23.0 + w.a * 9.0));
					const vec3 c = mix(FuelFire(0.62 + 0.25 * w.b) * (0.35 + 0.65 * exp(-r * 0.03)), vec3(0.16, 0.42, 1.30), tip * 0.55);
					col += c * (line0 * in1 * live1 * ramp(0.004, 0.04, abs(dir.z)) * (k == 0 ? 0.85 : 0.55) * mist);
				}
			}
			// the spark itself
			const vec3 S = vec3(0.0, 0.0, 12.0);
			const float ts = dot(S - O, dir) / dot(dir, dir);
			const vec3 sr = O + dir * ts - S;
			const float s2 = dot(sr, sr), core = 2.0 + 0.055 * crawl;
			if (ts < tEnd + 20.0)
				col += (vec3(1.9, 1.5, 0.85) * exp(-s2 / (core * core)) + FuelFire(0.8) * 0.45 * exp(-s2 / (core * core * 12.0)) + FuelFire(0.55) * 0.35 * exp(-s2 / (120.0 + crawl * crawl * 0.5))) * flicker;
		}
	}

	// the wall of dust the pressure drives out: a low torn lip, its own few even steps through a flat slab
	float dustT = 1.0;
	vec3 dustC = vec3(0.0);
	float dustNear = 0.0;	// 1 = this side of the fire, 0 = behind it
	if (ring > 0.01)
	{
		const float hw = (15.0 + 0.075 * ringR) * (0.55 + 0.45 * ring);
		float s0, s1;
		FuelLayer(O, dir, hw * 1.25, ringR + 26.0, tEnd, s0, s1);
		const vec3 A = O + dir * s0, B = O + dir * s1;
		const float ra = length(A.xy), rb = length(B.xy);
		if (s1 > s0 && max(ra, rb) > ringR - 78.0 && min(ra, rb) < ringR + 26.5)
		{
			dustNear = ramp(18.0, -30.0, dot(A.xy + B.xy, normalize(dir.xy + 1e-5)) * 0.5);
			const int n = 6 + int(6.0 * detail);	// (the same for every pixel: no pattern)
			const float dt = (s1 - s0) / n;
			const vec3 day = mix(u.sunColor.rgb, vec3(dot(u.sunColor.rgb, vec3(0.35, 0.50, 0.15))), 0.45);
			for (int k = 0; k < n; ++k)
			{
				const vec3 q = O + dir * (s0 + (k + mix(0.5, jit, flatRay)) * dt);
				const float r = max(length(q.xy), 1.0);
				const float x = r - ringR;
				const vec4 n0 = noiseAt(vec3(q.xy / r * (170.0 + 0.45 * x), q.z * 1.2 - clock * 9.0) * (nk * 1.9) + off.yxz * 0.002);
				const float tear = n0.r * 0.42 + n0.g * 0.34 + n0.b * 0.24;
				const vec4 n1 = noiseAt(vec3(q.xy / r * 95.0, ringR * 0.25) * nk + off.yxz * 0.002);
				const float xe = x + (0.5 - tear) * 13.0 + (n1.a - 0.5) * 30.0;	// runs further here than there
				// steep outside, a long thin tail inside
				const float lip = exp(-(xe + 10.0) * (xe + 10.0) / (xe > -10.0 ? 110.0 : 420.0));
				const float zt = hw * (0.16 + 0.84 * lip) * (0.34 + 1.25 * tear) * (0.80 + 0.5 * n1.g);
				const float dens = ramp(5.0, -4.0, xe) * (0.10 * ramp(-60.0, -15.0, xe) + 0.90 * lip) * ramp(0.0, -0.45 * hw, q.z - zt) * ramp(f.R * 0.88, f.R * 1.06, r);
				if (dens > 0.003)
				{
					const float ext = dens * ring * (0.05 + 0.17 * tear);
					const float inner = ramp(2.0, -18.0, xe);	// the fire shines on its inner face
					const float rel = 0.12 + 1.15 * sat((tear - 0.30) * 2.2) * sat(0.15 + 1.1 * q.z / max(zt, 1.0));
					const vec3 L = vec3(0.62, 0.52, 0.40) * (day * rel * mix(0.50, 0.9, inner) + u.sky.rgb * 0.30)
						+ vec3(1.0, 0.40, 0.11) * ((0.05 + 0.95 * inner) * (0.10 + 1.3 * tear * tear) * 0.80 * heat * sat(1.5 - max(r - f.R, 0.0) / 95.0));
					const float sT = exp(-ext * dt);
					dustC += dustT * (1.0 - sT) * L;
					dustT *= sT;
				}
			}
			// (shared out between before and behind where the two meet: no cut)
			const float nearT = pow(max(dustT, 1e-3), dustNear);
			dustC /= max(1.0 - dustT, 1e-3);
			col += T * (1.0 - nearT) * dustC;
			T *= nearT;
			dustT = dustT / nearT;
		}
	}

#ifdef GX_NUKE
	const float topZ = max(f.H * 1.25, f.zp + 1.00 * f.Rp) + 12.0;	// (the billows stand out from the cap)
#else
	const float topZ = max(f.H * 1.25, f.zp + 0.62 * f.Rp) + 16.0;
#endif
	const float lean = 0.10 + 0.32 * gone;	// the smoke leans over with the wind as it thins
#ifdef GX_NUKE
	// (as far as the billows stand out: a tighter box cut the fireball flat)
	const float side = max(f.R + 0.30 * (f.H + min(f.R, 2.0 * f.H)), f.Rp * 1.4) + 16.0 + lean * topZ * 0.45;
#else
	const float side = max(f.R * 1.16 + 8.0, f.Rp * 1.2 + 24.0) + lean * 60.0;
#endif
	const vec3 bmn = vec3(-side, -side, -3.0), bmx = vec3(side, side, topZ);
	const vec3 binv = 1.0 / safeDir(dir);
	const vec3 ta = (bmn - O) * binv, tb = (bmx - O) * binv;
	const vec3 tlo = min(ta, tb), thi = max(ta, tb);
	const float t0 = max(max(max(tlo.x, tlo.y), tlo.z), 0.5), t1 = min(min(min(thi.x, thi.y), thi.z), tEnd);
	if (t1 > t0 && f.R > 8.0 && gone < 0.995 && T > 0.03)
	{
#ifdef GX_NUKE
		const float unit = max(0.5 * (f.H + min(f.R, 2.0 * f.H)), 0.80 * f.Rp);
#else
		const float unit = 0.5 * (f.H + min(f.R, 2.0 * f.H));	// how thick the dome is
#endif
		const float soft = (0.055 + 0.20 * gone) * unit;
		const float minStep = max(0.070 * unit, 1.5);
#ifdef GX_NUKE
		const float ampMost = 0.42 * unit;
#else
		const float amp = 0.42 * unit;
#endif
		const float last = 1.0 - ramp(0.62, 0.985, gone);	// what is left thins to nothing before it is dropped
		const float Tin = T;
		float t = t0 + jit * 0.25 * minStep;
		for (int k = 0; k < stepsMax && t < t1 && T > 0.07 * Tin; ++k)
		{
			vec3 q = O + dir * t;
			// past the dome's top on the way out: nothing more to come
			if (dir.z > 0.0 && q.z > topZ - 4.0)
				break;
			const float up = sat(q.z / topZ);
			q.xy -= vec2(0.80, 0.60) * (lean * up * up * topZ * 0.55);
			const float d0 = FuelField(f, q);
#ifdef GX_NUKE
			const float inCap = ramp(f.zp - 1.15 * f.Rp, f.zp - 0.25 * f.Rp, q.z);	// 0 = the stem and the foot
			const float amp = ampMost * mix(0.45, 1.0, inCap);	// (a stem torn as deep as the cap falls to pieces)
#endif
			float stride = max(d0 - amp * 0.92, minStep);
			if (d0 <= amp * 0.94 + soft * 0.6)
			{
				const float r = max(length(q.xy), 1e-3);
				// the rim rolls like a smoke ring: up inside, out over the top, down outside
#ifdef GX_NUKE
				// its billows keep their shape and climb: turned with the ring they were drawn out into stripes
				vec3 nq = q * CLOUD.c6.w;
				nq.z += off.z;
#else
				const float pr0 = max(f.rc, 104.0);
				const vec2 m = vec2(r - pr0, q.z - f.zc);
				float sn, cs;
				sinCos(roll * exp(-dot(m, m) / 5600.0) * ramp(0.0, 0.55, r / pr0), sn, cs);
				const vec2 mr = vec2(cs * m.x - sn * m.y, sn * m.x + cs * m.y);
				// and the column over the middle turns as it is drawn up
				float sw, cw;
				sinCos(off.z * 0.0045 * exp(-r * r / 5200.0), sw, cw);
				const vec2 qt = vec2(cw * q.x - sw * q.y, sw * q.x + cw * q.y);
				vec3 nq = vec3(qt / r * (pr0 + mr.x), f.zc + mr.y) * CLOUD.c6.w;
				// it boils: the whole pattern climbs through the dome, so new billows swell out of it and swallow the old ones (all at one
				// speed, a little quicker in the middle: nothing is smeared)
				nq.z += off.z * (0.72 + 0.28 * exp(-r * r / 9000.0));
#endif
				const vec3 np = (nq + vec3(off.xy, 0.0)) * nk;
				const vec4 n = noiseAt(np);
				const float bil = n.r * 0.62 + n.g * 0.38;
				// (steeper outside: a billow stays on the dome, no loose scraps)
				float d = d0 * (d0 > 0.0 ? 1.36 + 0.5 * up : 1.0) - amp * (bil * 1.5 + n.a * 0.7 - 1.05);
				stride = max(d * 0.60, minStep * 0.30);
				if (d <= soft * 2.0)
				{
					const vec4 fn = noiseAt(np * 3.3 + 0.37 + vec3(0.0, 0.0, off.z * nk * 1.1));
					const float fine = fn.g * 0.40 + fn.b * 0.25 + fn.a * 0.35;
					d += (0.5 - fine) * 0.20 * unit;
					// torn off from below, the head last
					const float torn = sat(gone * 1.75 - 0.75 * up);
					d += torn * unit * (0.10 + 1.25 * (1.0 - bil));
					const float dens = sat(0.5 - d / soft * 0.5) * sat((tEnd - t) * 0.16);	// no hard line where it meets the ground
					stride = dens > 0.004 ? minStep * (1.15 - 0.80 * T) : max(d * 0.65, minStep * 0.25);	// fine steps at the surface: no pattern
					if (dens > 0.004)
					{
						const float ext = dens * dens * (15.0 / unit) * (1.0 - torn * 0.90) * last;
						// the light side of every billow
						const vec4 sn4 = noiseAt(np + u.sun.xyz * (8.0 * nk));
						// ... and of the whole of it, so it is round
#ifdef GX_NUKE
						const vec3 nrm = normalize(vec3(q.xy, max((q.z - f.zp) * 1.3, -0.8 * f.Rp) * mix(0.30, 1.0, inCap)) + vec3(0.0, 0.0, 0.01));
#else
						const vec3 nrm = normalize(vec3(q.xy, (q.z - 0.40 * topZ) * 0.8) + vec3(0.0, 0.0, 0.01));
#endif
						const float side0 = 0.5 + 0.5 * dot(nrm, u.sun.xyz);
						const float relief = sat(0.06 + 0.52 * side0 + (bil - sn4.r * 0.62 - sn4.g * 0.38) * 1.9 + (fine - 0.5) * 1.9);
						const float ridge = 1.0 - abs(fn.g * 2.0 - 1.0);	// thin bright veins
						const float crack = 1.0 - (bil * 0.72 + fine * 0.28);
#ifdef GX_NUKE
						const float rim = sat((q.z - f.zp) / (0.55 * f.Rp) + 0.25) * inCap;	// the crown cools first, the belly of the cap and the stem go on glowing
#else
						const float rim = ramp(0.55, 1.10, r / f.R);
#endif
						float hot = heat * (mix(0.36, 1.0, ramp(0.26, 0.70, crack)) + 0.26 * (ridge - 0.6) + 0.12 * (relief - 0.5) - 0.16 * rim);
						// the foot of the column keeps burning while it sucks the air in
						const float base = burn * (1.0 - gone) * cover * sat(1.25 - q.z / (0.7 * f.H + 26.0));
						hot = max(hot, base * (0.30 + 0.85 * ramp(0.28, 0.66, crack) + 0.22 * (ridge - 0.6)));
						// soot covers the raised billows first; the fire stays in the folds
						const float th = mix(1.12, 0.08, cover) + 0.60 * base * sat(crack * 2.6 - 0.75);
						const float soot = ramp(th - 0.13, th + 0.09, bil * 0.66 + fine * 0.34 + 0.10 * (up - 0.4)
#ifdef GX_NUKE
							+ 0.34 * rim);
#else
							+ 0.12 * rim);
#endif
						const float ember = sat(crack * 2.5 - 0.92 - 0.35 * up) * (1.0 - gone) * sat(0.45 + heat * 1.3);
						// oily smoke: a lit crown, a grey middle, folds that go to black
						const float fold = sat(1.25 - 1.15 * crack);
						const vec3 sun = mix(u.sunColor.rgb, vec3(dot(u.sunColor.rgb, vec3(0.35, 0.45, 0.2))), 0.55);
						const vec3 sky = mix(u.sky.rgb, vec3(dot(u.sky.rgb, vec3(0.3333))), 0.4);
						const float low = sat(1.0 - 1.6 * up);
						const vec3 smoke = CLOUD.c2.rgb * (sun * (0.30 + 1.50 * relief + 1.9 * relief * relief * relief) * (0.50 + 0.50 * fold) * (0.60 + 0.40 * up)
							+ sky * (0.24 + 0.50 * fold * (0.4 + 0.6 * up)))
							+ (fireLight * 0.17 + vec3(0.95, 0.36, 0.08) * (0.12 * burn * (1.0 - gone) * flicker)) * (low * low * (0.35 + 1.5 * crack));
#ifdef GX_NUKE
						// the cap shades its own belly and the stem under it
						const float shade = 1.0 - 0.55 * ramp(f.zp + 0.05 * f.Rp, f.zp - 0.55 * f.Rp, q.z) * ramp(1.50, 0.85, r / max(f.Rp, 1.0)) * cover;
						const vec3 L = mix(FuelFire(hot), smoke * shade, soot) + FuelFire(ember * 0.74) * soot;
#else
						const vec3 L = mix(FuelFire(hot), smoke, soot) + FuelFire(ember * 0.74) * soot;
#endif
						const float sT = exp(-ext * stride);
						col += T * (1.0 - sT) * L;
						T *= sT;
					}
				}
			}
			t += stride;
		}
		T = T <= 0.07 * Tin ? 0.0 : T;
	}
	col += T * (1.0 - dustT) * dustC;
	T *= dustT;

#ifdef GX_NUKE
	// the mushroom's shadow: how near the way to the sun passes the middle of its cap
	if (solid && cover > 0.01)
	{
		const vec3 toCap = vec3(0.0, 0.0, f.zp) - P;
		const float far1 = length(toCap - u.sun.xyz * dot(toCap, u.sun.xyz)) / max(f.Rp, 1.0);
		res.groundKeep *= 1.0 - 0.45 * ramp(1.15, 0.45, far1) * sat(cover * 2.0) * (1.0 - gone) * sat(dot(u.sunColor.rgb, vec3(0.35, 0.45, 0.2)) * 1.6)
			* ramp(reach, 0.55 * reach, pr);	// (a low sun throws it past the drawn box: gone before its edge)
	}
#endif
	const float r2 = 1.0 / max(f.R * f.R, 400.0);
	const float live = heat * heat * (1.0 - gone) * sat(f.R * 0.02);

	// burning ground: a wide scorched patch, cracks that go on glowing, low flames that stand up from it (level sheets, the same
	// for every pixel: no pattern)
	if (solid && scorch > 0.01 && T > 0.03 && pr < 150.0)
	{
		const vec3 gp = vec3(P.xy + off.yx, 11.0) * nk;
		const vec4 g = noiseAt(gp * 1.15);
		const vec4 g2 = noiseAt(gp * 2.7);
		const float flatness = sat(1.0 - P.z / 14.0);
		const float area = sat((138.0 - pr) / 62.0 + (g.r - 0.5) * 0.7);
		const float black = sat(area * 1.5) * (0.62 + 0.38 * g2.r) * flatness;
		res.groundKeep *= 1.0 - 0.74 * scorch * black;
		const float vein = abs(g2.a - 0.5) * 2.0;
		const float glow = sat(1.0 - vein * 6.0) * ramp(0.36, 0.66, g.g + 0.25 * area - 0.12) * area * flatness;
		col += T * glow * FuelFire(0.18 + 0.52 * sat(burn + 0.55 * scorch) * (0.75 + 0.25 * sin(clock * 3.0 + g.a * 30.0))) * scorch * 0.8;
		if (burn > 0.01)
		{
			// each flame is a tongue on a surface that leans back from its foot: fine steps, cut to what the ray can see
			const int n = 8 + int(9.0 * detail);
			const float hf = 25.0;
			float ta, tz;
			FuelLayer(O, dir, hf, 126.0, tEnd, ta, tz);
			const float dt = (tz - ta) / n;
			for (int j = 0; j < n && dt > 0.0; ++j)
			{
				const vec3 q = O + dir * (ta + (j + mix(0.5, jit, flatRay)) * dt);
				const vec4 pn = noiseAt(vec3(q.xy + off.yx, 11.0) * (nk * 1.7));
				const float pool = ramp(0.50, 0.70, pn.g * 0.40 + pn.a * 0.70) * sat((124.0 - length(q.xy)) / 50.0);	// scattered pools
				if (pool > 0.01)
				{
					const vec4 fl = noiseAt(vec3(q.xy, q.z * 0.30 - clock * 17.0) * 0.022);
					const float body = fl.r * 0.80 + fl.g * 0.42 + pool * 0.45 - 0.70 - q.z * 0.027 - 0.45 * (1.0 - burn);
					const float a = ramp(0.0, 0.40, body) * pool;
					const float sT = exp(-a * dt * 0.16);
					col += T * (1.0 - sT) * 1.25 * FuelFire(0.40 + 0.70 * sat(body * 1.5) - 0.012 * q.z);
					T *= mix(1.0, sT, 0.8);
				}
			}
		}
	}

	// the fire's own light in the air, on the ground and on everything standing there
	const vec3 C = vec3(0.0, 0.0, 0.45 * f.H);
	const float along = dot(C - O, dir) / dot(dir, dir);
	const vec3 nr = O + dir * max(along, 0.0) - C;
	const float b2 = dot(nr, nr);
	const float win = sat(1.0 - b2 / (reach * reach));
	const float vis = sat((tEnd - (along - f.R)) / (1.5 * f.R));
	col += (fireLight * (live * (0.075 * exp(-b2 * r2 * 0.9) + 0.035 / (1.0 + b2 * r2)))
		+ vec3(1.0, 0.60, 0.24) * (flash * (0.42 * exp(-b2 * r2 * 1.2) + 0.12 * win))) * (win * win * vis);
	if (solid && T > 0.02)
	{
		const float gw = sat(1.0 - dot(P, P) / (reach * reach));
		const float away = max(pr - 0.75 * f.R, 0.0) / (0.60 * f.R + 26.0);
		const float glow = gw * (live * 0.95 + flash * 0.7 + burn * 0.62 * flicker) / (1.0 + away * away);
		const float early = mist > 0.004 ? mist * gw * (0.6 * fresh / (1.0 + pow(max(pr - front, 0.0) / 28.0, 2.0)) + (crawl > 0.5 ? (1.0 - fresh) * 0.35 * flicker / (1.0 + pr * pr / (200.0 + crawl * crawl)) : 0.0)) : 0.0;
		// (raised only so far: what stands there keeps its own markings, the rest comes as orange)
		const float lift = glow + early;
		res.groundKeep *= 1.0 + 0.40 * lift / (0.50 + lift);
		// (in the dark there is little of the ground's own colour to raise)
		const float darkness = sat(1.0 - dot(u.sunColor.rgb, vec3(0.35, 0.45, 0.20)) * 1.6);
		col += T * vec3(0.150, 0.050, 0.005) * (lift * (1.0 + 3.0 * darkness));
	}
	if (burn > 0.01 && b2 < 270.0 * 270.0)	// (sparks fly within 170 of the middle, 200 up)
		col += FuelEmbers(O, dir, tEnd, 90.0 + 110.0 * cover, sat(burn * 1.5)) * (0.35 + 0.65 * T);

	// the pressure wave: a thin shell of squeezed air
	if (CLOUD.c4.w > 0.0)
	{
		const float Ra = 1.0 / CLOUD.c4.w, Ri = Ra * 0.955;
		const float strength = 0.55 * sat(1.0 - Ra / 330.0);
		const float A = dot(dir, dir), B = dot(O, dir), c0 = dot(O, O);
		const float da = B * B - A * (c0 - Ra * Ra), di = B * B - A * (c0 - Ri * Ri);
		if (da > 0.0)
		{
			const float sa = sqrt(da), si = sqrt(max(di, 0.0));
			const float outer = max(min((-B + sa) / A, tEnd) - (-B - sa) / A, 0.0);
			const float inner = di > 0.0 ? max(min((-B + si) / A, tEnd) - (-B - si) / A, 0.0) : 0.0;
			const float a = sat((outer - inner) / (0.62 * Ra)) * strength;
			col = col * (1.0 - a * 0.5) + a * 0.45 * (u.sunColor.rgb * 0.7 + u.sky.rgb * 0.5 + fireLight * 0.35);
			T *= 1.0 - 0.45 * a;
		}
	}
	res.col = col * opacity;
	res.cover = (1.0 - T) * opacity;
	res.groundKeep = mix(1.0, res.groundKeep, opacity);
	return res;
}

void main()
{
	const vec2 q = gl_FragCoord.xy;
	const MarchResult m = FuelAir(q * u.low.xy, texelFetch(uLowDepth, ivec2(q), 0).r, jitter(q), CLOUD.c1.w);
	if (m.cover <= 0.0005 && abs(m.groundKeep - 1.0) <= 0.001 && dot(m.col, vec3(1.0)) <= 0.0003)
		discard;
	// this target holds no more than full white: the brightest fire bends towards it with its colour kept, else all of it is one pale patch
	const float lum = dot(m.col, vec3(0.30, 0.59, 0.11));
	const vec3 fire = m.col * (1.0 + 0.55 * ramp(0.25, 0.9, lum));	// the hot parts hotter
	const float top = max(max(fire.r, fire.g), max(fire.b, 1e-4));
	const float knee = 0.55;
	const float bent = top <= knee ? top : knee + (1.0 - knee) * (1.0 - exp(-(top - knee) / (1.15 * (1.0 - knee))));
	const vec3 colour = mix(fire * (bent / top), min(fire, vec3(1.0)), 0.45);
	oColour = vec4(colour, (1.0 - m.cover) * m.groundKeep);
}
