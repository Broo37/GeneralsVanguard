/*
**	Command & Conquer Generals Zero Hour(tm)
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

// A nuclear missile over its life as one cloud of the kind GX_FOG_KIND_NUKE (gx_fog_nuke.frag): a white flash, a fireball that lifts off,
// a mushroom that rolls and climbs behind a wall of dust, grey smoke that drifts apart. It keeps the time of Chaos's own (FX_ChappoNuke:
// 16 s). Plain sums only, no random numbers, no game headers: tests/gx checks them. Drawing only.

#pragma once

#include <string.h>

#include "W3DRemasterFuelAirMath.h"

namespace GXNuke
{
	using ZHRFuelAir::smooth;
	using ZHRFuelAir::rise;

	const float LIFE = 18.0f;	///< seconds until the last glow in the ground has gone (the smoke: 17)
	const float SIZE = 1.0f, MEGA_SIZE = 1.3f;	///< (Chaos's own climbs out of the picture: this cap stays in it)

	/// The effect list that raises the mushroom, two seconds after the missile hits: its size, 0 = not one
	inline float sizeOf(const char* fx)
	{
		if (fx == nullptr)
			return 0.0f;
		return strcmp(fx, "FX_ChappoNuke") == 0 ? SIZE : (strcmp(fx, "FX_MegaChappoNuke") == 0 ? MEGA_SIZE : 0.0f);
	}

	/// The particle systems it takes the place of (the mega missile's have the same names behind "Mega"), and the orange haze of the radiation
	/// that comes half way through: it marks a deadly place, so it is only let in as the smoke goes
	/// Chaos's own blinding flash stays at first and goes as the mushroom takes over.
	enum Part { PART_NONE = 0, PART_CLOUD, PART_HAZE, PART_FLASH };
	inline float flashLeft(float b) { return 1.0f - smooth(0.8f, 2.5f, b); }	// (longer than the white ball: 1.4)
	inline float hazeLeft(float b) { return 0.10f * smooth(7.0f, 9.0f, b) + 0.90f * smooth(12.0f, 17.0f, b); }
	inline Part partOf(const char* system)
	{
		static const char* const PARTS[] = { "NewNukeMushroomStem",
			"NewNukeMushroomCloudRing", "NewNukeMushroomRing", "NewNukeMushroomRingSlow", "NewNukeMushroomExplosion", "NewNukeShockwave", "NewNukeShockwaveInverted",
			"NukeDustShockwave", "NukeBlastWaveMidAir", "NukeBlastWaveMidAirSpherical", "NukeInitialBlastwaves" };
		if (strncmp(system, "Mega", 4) == 0)
			system += 4;
		if (strncmp(system, "NewNukeFla", 10) == 0)	// NewNukeFlash, ...GroundAligned, ...Critical, NewNukeFlare
			return PART_FLASH;
		for (const char* p : PARTS)
			if (strcmp(system, p) == 0)
				return PART_CLOUD;
		// (the glow on the ground adds up to one yellow patch: it waits with the haze)
		return strncmp(system, "PostNuclear", 11) == 0 || strcmp(system, "RadiationFieldLarge") == 0 ? PART_HAZE : PART_NONE;
	}

	/// Fills d; false = nothing to draw. b = seconds since the blast
	template <class Cloud> inline bool cloudAt(float b, float x, float y, float groundZ, float slopeX, float slopeY, float seed, float night, float size, Cloud& d)
	{
		if (b < 0.0f || b >= LIFE)
			return false;
		memset(&d, 0, sizeof(d));
		d.kind = 2;	// GX_FOG_KIND_NUKE
		// the fireball on the ground; what it leaves is drawn in to low smoke round the foot
		const float in = smooth(0.6f, 3.0f, b);	// (soon: the stem has to show between it and the cap, else they are two balls)
		const float R = (12.0f + 84.0f * rise(b, 0.22f)) * (1.0f - 0.50f * in), H = (10.0f + 56.0f * rise(b, 0.25f)) * (1.0f - 0.72f * in);
		// the cap leaves it, quick at first
		const float up = b > 0.3f ? b - 0.3f : 0.0f;
		const float zp = 18.0f + 20.0f * smooth(0.0f, 0.7f, b) + 84.0f * rise(up, 1.9f);
		const float Rp = 4.0f + 40.0f * rise(b, 0.55f) + 26.0f * smooth(1.0f, 8.0f, b);
		const float stem = (0.20f + 0.16f * smooth(0.6f, 2.6f, b)) * Rp;
		const float dustR = 84.0f + 178.0f * rise(b, 1.0f);
		const float burn = smooth(0.4f, 1.5f, b) * (1.0f - smooth(9.0f, 14.0f, b));
		d.x = x; d.y = y; d.z = groundZ;
		d.radius = (430.0f - 90.0f * smooth(0.5f, 6.0f, b)) * size;	// how far its light reaches
		d.height = 200.0f * size;	// (the shader takes the size of it all from this)
		d.shape[0] = R * 0.01f;
		d.shape[1] = H * 0.01f;
		d.shape[2] = expf(-powf(b / 6.2f, 1.7f));	// heat
		d.shape[3] = 0.34f * smooth(0.5f, 3.0f, b) + 0.62f * smooth(2.5f, 9.5f, b);	// smoke over it
		d.shape[4] = dustR * 0.01f;
		d.shape[5] = smooth(11.0f, 17.0f, b);	// torn apart
		d.shade[0] = 1.6f * expf(-b / 0.28f);	// the flash
		d.shade[1] = smooth(0.0f, 0.2f, b) * (1.0f - 0.60f * smooth(1.6f, 4.0f, b)) * (1.0f - smooth(3.5f, 7.0f, b));	// dust
		d.glow[0] = stem * 0.1f;
		d.glow[1] = zp * 0.1f;
		d.glow[2] = Rp * 0.1f;
		d.glowRadius = b < 0.62f ? 70.0f + 420.0f * b : 0.0f;	// the pressure shell
		d.slopeX = slopeX; d.slopeY = slopeY; d.glowZ = burn;
		// earth and ash, browner than burnt oil
		const float dark = 1.0f - 0.35f * night;
		d.lit[0] = 0.215f * dark; d.lit[1] = 0.196f * dark; d.lit[2] = 0.180f * dark;
		d.density = 0.85f;	// wider billows than a bomb's
		d.opacity = 1.0f;
		d.noiseScale = 58.0f;
		d.shadow = smooth(0.3f, 1.2f, b) * (1.0f - smooth(14.0f, LIFE, b));	// scorched ground
		d.scroll = -(26.0f * rise(b, 0.8f) + 21.0f * b);	// its billows climb
		d.seed = seed;
		return true;
	}
}
