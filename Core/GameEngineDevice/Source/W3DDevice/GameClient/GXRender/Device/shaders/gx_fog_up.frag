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

vec3 spread(float f)	// how much the small pixel before, at and after count, f from the middle one
{
	return vec3(0.5 * (0.5 - f) * (0.5 - f), 0.75 - f * f, 0.5 * (0.5 + f) * (0.5 + f));
}

// 3 x 3 small pixels: wide enough to even out the march's dot pattern. Only those as far away as this pixel count, so the fog
// does not bleed over a unit's edge.
void main()
{
	const float tFull = sceneT(ivec2(gl_FragCoord.xy));
	const vec2 at = gl_FragCoord.xy / u.low.xy - 0.5;
	const ivec2 mid = ivec2(floor(at + 0.5));
	const vec2 f = at - vec2(mid);
	const vec3 wx = spread(f.x), wy = spread(f.y);
	const ivec2 lim = ivec2(u.low2.yz) - 1;
	vec4 sum = vec4(0.0), nearest = vec4(0.0, 0.0, 0.0, 1.0);
	float weights = 0.0, best = 1e30;
	for (int j = 0; j < 3; ++j)
		for (int i = 0; i < 3; ++i)
		{
			const ivec2 t = clamp(mid + ivec2(i - 1, j - 1), ivec2(0), lim);
			const vec4 c = texelFetch(uLowCloud, t, 0);
			const float d = texelFetch(uLowDepth, t, 0).r;
			const float rel = min(abs(d - tFull) / max(min(d, tFull), 1.0), 1.0);
			const float w = wx[i] * wy[j] * exp(-rel * rel * 4000.0);
			sum += c * w;
			weights += w;
			if (rel < best)
			{
				best = rel;
				nearest = c;
			}
		}
	const vec4 r = weights > 0.01 ? sum / weights : nearest;
	if (abs(r.a - 1.0) <= 0.0005 && dot(r.rgb, vec3(1.0)) < 0.0003)
		discard;
	oColour = r;
}
