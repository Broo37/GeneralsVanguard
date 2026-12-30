#version 460
#extension GL_GOOGLE_include_directive : require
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

#include "gx_fog_common.glsl"

layout(set = 0, binding = 2) uniform sampler3D uNoise;
layout(set = 0, binding = 3) uniform sampler2D uLowDepth;
layout(location = 0) flat in int iCloud;
layout(location = 0) out vec4 oColour;	// premultiplied colour, what stays of the scene; blended: colour + below x alpha

float remap(float v, float lo0, float hi0, float lo1, float hi1) { return lo1 + (v - lo0) / max(hi0 - lo0, 1e-4) * (hi1 - lo1); }
float sat(float v) { return clamp(v, 0.0, 1.0); }
// a fixed pattern (no frame number: a still picture stays still)
float jitter(vec2 p) { return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715)))); }

float groundNode(int i, int j)
{
	const int g = j * GROUND_N + i;
	return u.clouds[iCloud].terrain[g >> 2][g & 3];
}

// the ground's height above the fog's foot at q (relative to the foot): the fog follows slopes and dips
float groundAt(vec2 q)
{
	const float span = 1.08 * u.clouds[iCloud].c0.w;
	const vec2 g = clamp((q / span * 0.5 + 0.5) * float(GROUND_N - 1), 0.0, float(GROUND_N) - 1.001);
	const ivec2 i = ivec2(g);
	const vec2 f = g - vec2(i);
	return mix(mix(groundNode(i.x, i.y), groundNode(i.x + 1, i.y), f.x), mix(groundNode(i.x, i.y + 1), groundNode(i.x + 1, i.y + 1), f.x), f.y);
}

// 0..1 coverage at q (relative to the foot, the ground under it at 0)
float profile(vec3 q, vec4 n)
{
	const float R = u.clouds[iCloud].c0.w, H = u.clouds[iCloud].c1.x;
	const vec4 sp = u.clouds[iCloud].c7;
	const vec2 sp2 = u.clouds[iCloud].c8.xy;
	const float warp = (n.a - 0.5) * 2.0, bump = (n.r - 0.5) * 0.8 + (n.g - 0.5) * 0.35;
	const float rough = warp * 0.22 - bump * 0.55;
	const float r = length(q.xy), h = q.z;
	const float foot = smoothstep(-0.04 * H - 2.0, 0.0, h);
	const float edgeSoft = clamp(sp.y, 0.05, 1.0), topSoft = clamp(sp.x, 0.05, 1.0);
	// a ragged rim and a lumpy top: rolling heaps instead of a flat sheet
	const float edge = 1.0 - smoothstep(1.0 - max(edgeSoft, 0.15), 1.0, r / R + rough * 0.6);
	const float topH = H * clamp(1.0 + 0.4 * warp + 0.9 * bump, 0.45, 1.5);
	const float top = 1.0 - smoothstep(1.0 - topSoft, 1.0, h / topH);
	const float vert = top * mix(1.0, exp(-1.6 * max(h / H, 0.0)), sat(sp.z));
	const float inside = 1.0 - smoothstep(0.95, 1.05, r / R);	// never past the field's circle
	// the band where units stand is thinner, so they and their health bars stay readable
	const float band = max(sp2.y, 2.0);
	return edge * vert * foot * inside * mix(1.0 - sat(sp2.x), 1.0, smoothstep(band * (1.0 / 14.0), band, h));
}

vec3 noisePoint(vec3 p)
{
	const float t = u.camPos.w * u.clouds[iCloud].c3.w;
	// the noise repeats every few billows: turned and gently bent, so a bomb's wide cloud shows no rows
	vec3 n = (p + u.clouds[iCloud].c6.xyz) * (u.clouds[iCloud].c2.w * 0.25);
	n.xy = vec2(0.829 * n.x - 0.559 * n.y, 0.559 * n.x + 0.829 * n.y);
	n.xy += 0.12 * sin(n.yx * vec2(2.3, 1.9));
	return n + vec3(0.011, -0.007, -0.017) * t;
}

vec3 onGround(vec3 p)
{
	p.z -= groundAt(p.xy - u.clouds[iCloud].c0.xy);
	return p;
}

float densityCoarse(vec3 pw)
{
	const vec3 p = onGround(pw);
	const vec4 n = textureLod(uNoise, noisePoint(p), 0.0);
	const float prof = profile(p - u.clouds[iCloud].c0.xyz, n);
	return prof <= 0.002 ? 0.0 : sat(prof * (0.55 + 0.9 * n.r)) * u.clouds[iCloud].c6.w;
}

float density(vec3 pw, out float height)
{
	const vec3 p = onGround(pw);
	height = p.z - u.clouds[iCloud].c0.z;
	const vec3 np = noisePoint(p);
	const vec4 n = textureLod(uNoise, np, 0.0);
	const float prof = profile(p - u.clouds[iCloud].c0.xyz, n);
	if (prof <= 0.002)
		return 0.0;
	const vec4 dn = textureLod(uNoise, np * 3.3 + vec3(0.0, 0.0, -0.05 * u.camPos.w * u.clouds[iCloud].c3.w), 0.0);
	const float detail = mix(dn.g, dn.b, 0.4);
	// the inside stays thick, small billows eat the edge, thin gaps show the ground
	float d = sat(prof * (0.55 + 0.9 * n.r));
	d = sat(remap(d, (1.0 - detail) * 0.45 * (1.0 - prof), 1.0, 0.0, 1.0));
	d = sat(remap(d, (1.0 - detail) * 0.35, 1.0, 0.0, 1.15));
	return d * u.clouds[iCloud].c6.w;
}

float sunDepth(vec3 p)
{
	const int n = int(u.low2.x);
	const float dl = u.clouds[iCloud].c8.z / float(n);
	float sum = 0.0;
	for (int j = 0; j < n; ++j)
		sum += densityCoarse(p + u.sun.xyz * (dl * (float(j) + 0.5)));
	return sum * dl * u.clouds[iCloud].c1.z;
}

bool boxSpan(vec3 o, vec3 d, out float t0, out float t1)
{
	const vec3 inv = 1.0 / mix(d, mix(vec3(-1e-6), vec3(1e-6), greaterThanEqual(d, vec3(0.0))), lessThanEqual(abs(d), vec3(1e-6)));
	const vec3 a = (u.clouds[iCloud].boxMin.xyz - o) * inv, b = (u.clouds[iCloud].boxMax.xyz - o) * inv;
	const vec3 lo = min(a, b), hi = max(a, b);
	t0 = max(max(lo.x, lo.y), lo.z);
	t1 = min(min(hi.x, hi.y), hi.z);
	return t1 > max(t0, 0.0);
}

float phase(float c)	// a little forward scattering, mixed with an even part
{
	const float g = 0.35;
	return mix(1.0, (1.0 - g * g) / pow(abs(1.0 + g * g - 2.0 * g * c), 1.5), 0.5);
}

void main()
{
	const vec2 q = gl_FragCoord.xy;
	const float tScene = texelFetch(uLowDepth, ivec2(q), 0).r;
	const vec2 px = q * u.low.xy;
	const vec3 D = (px.x * u.k.x + u.k.y) * u.right.xyz + (px.y * u.k.z + u.k.w) * u.up.xyz + u.fwd.xyz;
	const vec3 O = u.camPos.xyz;
	const float lenW = length(D);
	const vec3 centre = u.clouds[iCloud].c0.xyz;
	const float H = u.clouds[iCloud].c1.x, opacity = u.clouds[iCloud].c1.y, sigma = u.clouds[iCloud].c1.z;

	float T = 1.0;
	vec3 col = vec3(0.0);
	float t0, t1;
	const bool hit = boxSpan(O, D, t0, t1);
	const float tStart = max(t0, 0.5), tEnd = min(t1, tScene);
	if (hit && tEnd > tStart)
	{
		const int steps = clamp(int(ceil((tEnd - tStart) * lenW / max(H * u.low.z, 0.25))), 4, int(u.clouds[iCloud].c1.w));
		const float dt = (tEnd - tStart) / float(steps), stepW = dt * lenW, jit = jitter(q);
		const vec3 lit = u.clouds[iCloud].c2.rgb * u.sunColor.rgb * phase(dot(D / lenW, u.sun.xyz));
		const vec3 shade = u.clouds[iCloud].c3.rgb, glow = u.clouds[iCloud].c4.rgb;
		const float glowInv = u.clouds[iCloud].c4.w;
		for (int i = 0; i < steps; ++i)
		{
			const vec3 p = O + D * (tStart + (float(i) + jit) * dt);
			float height;
			const float d = density(p, height);
			if (d <= 0.003)
				continue;
			const float ext = sigma * d, sd = sunDepth(p);
			// Beer's law plus two softer octaves; the edges facing the sun a touch darker than a thin veil
			const float sunT = exp(-sd) + 0.16 * exp(-sd * 0.3) + 0.04 * exp(-sd * 0.08);
			const float powder = 1.0 - 0.5 * exp(-ext * 40.0);
			const float hf = sat(height / H);
			const vec3 amb = (u.sky.rgb * (0.4 + 0.7 * hf * hf) + u.ground.rgb * (0.3 * (1.0 - hf))) * (0.32 + 0.68 * exp(-sd * 0.45));
			vec3 L = lit * sunT * powder * 1.3 + shade * amb;
			const vec3 gv = (p - u.clouds[iCloud].c5.xyz) * glowInv;
			L += glow * (exp(-dot(gv, gv) * 2.2) * (0.4 + 0.6 * exp(-ext * 30.0)));
			const float stepT = exp(-ext * stepW);
			col += T * L * (1.0 - stepT);
			T *= stepT;
			if (T < 0.008)
			{
				T = 0.0;
				break;
			}
		}
	}
	float cover = (1.0 - T) * opacity, keep = 1.0;
	if (tScene < 1e8)
	{
		const vec3 P = O + D * tScene;
		// the ground the ray hit, in the fog's shadow; a weak sun (night) casts a weaker one
		const float amount = u.clouds[iCloud].c5.w * opacity * sat(dot(u.sunColor.rgb, vec3(0.3, 0.59, 0.11)) * 1.6);
		const int n = int(u.low.w);
		float a0, a1;
		if (n > 0 && amount > 0.0 && boxSpan(P, u.sun.xyz, a0, a1))
		{
			const float b0 = max(a0, 0.0), dl = (a1 - b0) / float(n), sj = jitter(q + 17.0);
			float sum = 0.0;
			for (int j = 0; j < n; ++j)
				sum += densityCoarse(P + u.sun.xyz * (b0 + dl * (float(j) + sj)));
			keep = mix(1.0, mix(0.4, 1.0, exp(-sum * dl * sigma * 0.6)), amount);
		}
		// a unit standing in the fog shows through it more; the ground keeps the full fog
		const float standing = P.z - centre.z - groundAt(P.xy - centre.xy);
		const float clear = 1.0 - sat(u.clouds[iCloud].c7.w) * smoothstep(3.0, 9.0, standing);
		cover *= clear;
		col *= clear;
	}
	keep *= 1.0 - cover;
	if (keep >= 0.9995 && dot(col, vec3(1.0)) <= 0.0003)
		discard;
	oColour = vec4(col * opacity, keep);
}
