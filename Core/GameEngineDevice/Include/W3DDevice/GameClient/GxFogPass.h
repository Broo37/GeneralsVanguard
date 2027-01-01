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

// The native device's 3D ground fog (toxin / anthrax fields), taken with QueryInterface(IID_GxFogPass); DXVK and the GXCAP
// proxy answer E_NOINTERFACE, so on Classic the game keeps its own flat puddles. DRAWING ONLY: the simulation reads none of it.
// The look and its numbers come from 0 Hour Remastered's gas clouds (GPL-3.0-or-later); the pass is ours (GxFog.h).
#pragma once

#include <d3d8.h>
#include <stdint.h>

// {6D0C5E2B-3E6A-4B57-9A3C-7B1D0E6A4F21}
static const GUID IID_GxFogPass = { 0x6d0c5e2b, 0x3e6a, 0x4b57, { 0x9a, 0x3c, 0x7b, 0x1d, 0x0e, 0x6a, 0x4f, 0x21 } };

const uint32_t GX_FOG_MAX = 96;			// clouds in one frame
const uint32_t GX_FOG_GROUND_N = 6;		// the ground grid's side

const uint32_t GX_FOG_KIND_FOG = 0;		// ground fog
const uint32_t GX_FOG_KIND_BLAST = 1;	// a fuel air bomb or a MOAB (gx_fog_blast.frag; W3DRemasterFuelAirMath.h fills it in)
const uint32_t GX_FOG_KIND_NUKE = 2;	// a nuclear missile (gx_fog_nuke.frag; GXNukeCloudMath.h fills it in), read as a blast is

struct GxFogCloud
{
	float x, y, z;				// the fog's foot (world)
	float radius, height;
	float opacity, density;		// 0..1 / optical thickness
	float noiseScale;			// the billows' size (world units)
	float churn, shadow, seed;
	float lit[3], shade[3], glow[3];
	float glowZ, glowRadius;
	float shape[6];				// top softness, edge softness, heaviness, see-through, bottom clearing, that band's height
	float ground[GX_FOG_GROUND_N * GX_FOG_GROUND_N];	// the ground minus z over the box (x fastest)
	uint32_t kind;				// GX_FOG_KIND_*: a blast reads most of the above its own way
	float slopeX, slopeY;		// a blast: the ground's rise per unit
	float scroll;				// a blast: how far its billows have climbed
};

struct GxFogFrame
{
	uint32_t count;
	uint32_t quality;			// 0 = fast, 1 = fine
	float time;					// seconds; stands still while the game is paused
	float view[12];				// the view matrix, 3 rows of 4
	D3DMATRIX proj;				// as the device gets it
	float sunTowards[3];
	float sunColor[3], skyColor[3], groundColor[3];
	const GxFogCloud *clouds;	// read before Draw returns
};

struct IGxFogPass : public IUnknown
{
	// Starts making the noise and the shaders on a thread of its own the first time. S_OK = ready, S_FALSE = not yet, else never.
	virtual HRESULT STDMETHODCALLTYPE Prepare() = 0;
	// TRUE while there is fog to draw: the device then copies the world's depth every frame (from the next frame on).
	virtual HRESULT STDMETHODCALLTYPE Want(BOOL on) = 0;
	// Over everything drawn so far in the bound target. Needs this frame's depth copy (IGxSceneTap, GX_SCENE_DEPTH); S_FALSE
	// when that or the preparation is missing: nothing was drawn.
	virtual HRESULT STDMETHODCALLTYPE Draw(const GxFogFrame *frame) = 0;
};
