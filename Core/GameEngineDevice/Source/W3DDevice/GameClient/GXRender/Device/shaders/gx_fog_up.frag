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
#include "gx_fog_scene.glsl"

layout(set = 0, binding = 3) uniform sampler2D uLowDepth;
layout(set = 0, binding = 4) uniform sampler2D uLowCloud;
layout(location = 0) out vec4 oColour;	// blended: colour + scene x alpha

void main()
{
	const float tFull = sceneT(ivec2(gl_FragCoord.xy));
	const vec2 at = gl_FragCoord.xy / u.low.xy - 0.5;
	const ivec2 i0 = ivec2(floor(at));
	const vec2 f = at - vec2(i0);
	const ivec2 lim = ivec2(u.low2.yz) - 1;
	vec4 c[4];
	float best = 1e30, worst = 0.0;
	int bestK = 0;
	for (int k = 0; k < 4; ++k)
	{
		const ivec2 t = clamp(i0 + ivec2(k & 1, k >> 1), ivec2(0), lim);
		c[k] = texelFetch(uLowCloud, t, 0);
		const float d = texelFetch(uLowDepth, t, 0).r;
		const float rel = abs(d - tFull) / max(min(d, tFull), 1.0);
		worst = max(worst, rel);
		if (rel < best)
		{
			best = rel;
			bestK = k;
		}
	}
	const vec4 r = worst < 0.04 ? mix(mix(c[0], c[1], f.x), mix(c[2], c[3], f.x), f.y) : c[bestK];
	if (abs(r.a - 1.0) <= 0.0005 && dot(r.rgb, vec3(1.0)) < 0.0003)
		discard;
	oColour = r;
}
