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

layout(push_constant) uniform Push { int whole; } pc;	// 1 = the rectangle round all fog, 0 = one rectangle per cloud
layout(location = 0) flat out int oCloud;

void main()
{
	const vec2 corners[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(0, 1), vec2(1, 0), vec2(1, 1));
	const vec2 c = corners[gl_VertexIndex % 6];
	oCloud = gl_VertexIndex / 6;
	const vec4 r = pc.whole != 0 ? u.fogRect : u.clouds[oCloud].rect;
	gl_Position = vec4(mix(r.x, r.z, c.x), -mix(r.y, r.w, c.y), 0.0, 1.0);	// Vulkan's y points down
}
