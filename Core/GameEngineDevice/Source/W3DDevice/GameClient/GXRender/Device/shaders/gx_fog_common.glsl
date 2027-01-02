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

// The 3D ground fog (GxFog.cpp): adapted from 0 Hour Remastered's clouds.hlsl (GPL-3.0-or-later), its fog shape only.
// 1) gx_fog_depth.frag: each small pixel takes the nearest or the farthest scene depth of the target pixels it covers (like a
// chessboard, so a unit and the ground behind it are both marched); 2) gx_fog_march.frag: every cloud, back to front, along the
// view ray up to the scene; 3) gx_fog_up.frag: over the scene, choosing the small pixels whose depth agrees.
#define CLOUD_MAX 96
#define GROUND_N 6

struct Cloud
{
	vec4 rect;		// clip space x0, y0, x1, y1 (y up)
	vec4 c0;		// position, radius
	vec4 c1;		// height, opacity, extinction per world unit at density 1, steps
	vec4 c2;		// lit colour, 1 / noise scale
	vec4 c3;		// shade colour, churn
	vec4 c4;		// glow colour, 1 / glow radius
	vec4 c5;		// glow position, ground shadow
	vec4 c6;		// noise offset, density
	vec4 c7;		// shape 0..3
	vec4 c8;		// shape 4..5, light march length, kind (1 = gx_fog_blast.frag's, 2 = gx_fog_nuke.frag's)
	vec4 boxMin, boxMax;
	vec4 terrain[9];
};

layout(set = 0, binding = 0, std140) uniform Fog
{
	vec4 lin;
	vec4 depthMap;
	vec4 k;
	vec4 camPos;	// w: the clock
	vec4 right;
	vec4 up;
	vec4 fwd;
	vec4 sun;
	vec4 sunColor;
	vec4 sky;
	vec4 ground;
	vec4 low;		// target pixels per small pixel (x, y), the shortest step, ground shadow steps
	vec4 low2;		// steps towards the sun, the small picture's width, height
	vec4 fogRect;
	Cloud clouds[CLOUD_MAX];
} u;
