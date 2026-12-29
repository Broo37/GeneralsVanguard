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

layout(location = 0) out float oDepth;

void main()
{
	const ivec2 q = ivec2(gl_FragCoord.xy);
	const vec2 a = vec2(q) * u.low.xy;
	const ivec2 lim = textureSize(uDepth, 0) - 1;
	const ivec2 p0 = clamp(ivec2(a + u.low.xy * 0.25), ivec2(0), lim), p1 = clamp(ivec2(a + u.low.xy * 0.75), ivec2(0), lim);
	const float d0 = sceneT(p0), d1 = sceneT(ivec2(p1.x, p0.y)), d2 = sceneT(ivec2(p0.x, p1.y)), d3 = sceneT(p1);
	oDepth = ((q.x + q.y) & 1) != 0 ? min(min(d0, d1), min(d2, d3)) : max(max(d0, d1), max(d2, d3));
}
