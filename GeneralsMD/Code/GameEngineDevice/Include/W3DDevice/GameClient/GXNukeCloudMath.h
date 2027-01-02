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
// a mushroom that rolls and climbs behind a wall of dust, grey smoke that drifts apart. It keeps the time
// of a big classic effect (16 s). Which effects and particle systems are meant: the plain game's are here, a mod's in its gxlists.txt
// (Common/GXPackLists.h). Plain sums only, no random numbers, no game headers: tests/gx checks them. Drawing only.

#pragma once

#include <string.h>

#include "Common/GXPackLists.h"
#include "W3DRemasterFuelAirMath.h"

namespace GXNuke
{
	using ZHRFuelAir::smooth;
	using ZHRFuelAir::rise;

	const float LIFE = 18.0f;	///< seconds until the last glow in the ground has gone (the smoke: 17)
	const float SIZE = 1.0f;	///< of a big one the list gives no size (one much bigger climbs out of the picture)

	/// The smaller ones (SmallNukes): the same mushroom, smaller and quicker. By what sets them off: how far each really reaches.
	struct Small { float size, speed; };	///< size 0 = not one; speed: how much faster than the missile's it lives
	inline Small smallOf(const char* fx)
	{
		static const struct { const char* fx; Small is; } LIST[] = {
			{ "Nuke_WeaponFX_NapalmMissileDetonation", { 0.32f, 2.4f } },	// a nuclear tank dies
			{ "WeaponFX_NukeCannon", { 0.46f, 2.0f } },						// (the plain one, and the nuclear general's MiG)
			{ "Nuke_WeaponFX_NukeCannon", { 0.56f, 1.8f } },					// (his cannon, Helix and charges)
			{ "FX_ChinaPowerPlantDeath", { 0.46f, 2.0f } },
			{ "FX_ChinaVehicleNukeCannonDeathExplosion", { 0.46f, 2.0f } },
			{ "FX_NukeGLA", { 0.80f, 1.2f } },								// a missile silo dies
			{ "FX_BaikonurNuke", { 0.80f, 1.2f } },
			{ "WeaponFX_CINEConvoyNuke", { 0.80f, 1.2f } } };
		if (const GXPackLists::Entry* e = GXPackLists::lists().find(GXPackLists::NUKE_BLASTS, fx))
		{
			float is[2] = { 0.0f, 1.0f };
			e->numbers(is, 2);
			if (e->has("Small") && is[0] > 0.0f && is[1] > 0.0f)
				return { is[0], is[1] };
			if (e->has("Big") || e->has("None"))
				return { 0.0f, 1.0f };
		}
		if (fx != nullptr)
			for (const auto& l : LIST)
				if (strcmp(fx, l.fx) == 0)
					return l.is;
		return { 0.0f, 1.0f };
	}

	/// The effect list that raises the big mushroom, two seconds after the missile hits: its size, 0 = not one. The plain game's missile
	/// plays FX_Nuke; a pack's list may name others, and make this one a smaller one or none
	inline float sizeOf(const char* fx)
	{
		const GXPackLists::Entry* e = GXPackLists::lists().find(GXPackLists::NUKE_BLASTS, fx);
		if (e != nullptr && e->has("Big"))
		{
			float size = SIZE;
			e->numbers(&size, 1);
			return size;
		}
		if (fx == nullptr || (strcmp(fx, "FX_Nuke") != 0 && strcmp(fx, "SupW_FX_Nuke") != 0) || (e != nullptr && e->has("None")) || smallOf(fx).size > 0.0f)
			return 0.0f;
		return SIZE;
	}

	/// The particle systems it takes the place of, and the orange haze of the radiation that comes half way through: it marks a deadly place,
	/// so it is only let in as the smoke goes. The effect's own blinding flash stays at first and goes as the mushroom takes over.
	enum Part { PART_NONE = 0, PART_CLOUD, PART_HAZE, PART_FLASH };
	inline float flashLeft(float b) { return 1.0f - smooth(0.8f, 2.5f, b); }	// (longer than the white ball: 1.4)
	inline float hazeLeft(float b) { return 0.10f * smooth(7.0f, 9.0f, b) + 0.90f * smooth(12.0f, 17.0f, b); }
	struct SmallPart { Part part; bool shared; };	///< shared: other explosions use that system too, so it is theirs only when it starts right with them
	/// What a pack's list says of a system; false = nothing
	inline bool listedPart(GXPackLists::Section section, const char* system, SmallPart& is)
	{
		const GXPackLists::Entry* e = GXPackLists::lists().find(section, system);
		if (e == nullptr)
			return false;
		is.shared = e->has("Shared");
		is.part = e->has("Cloud") ? PART_CLOUD : e->has("Haze") ? PART_HAZE : e->has("Flash") ? PART_FLASH : PART_NONE;
		return is.part != PART_NONE || e->has("None");
	}
	inline Part partOf(const char* system)
	{
		SmallPart listed = { PART_NONE, false };
		if (listedPart(GXPackLists::NUKE_PARTS, system, listed))
			return listed.part;
		static const struct { const char* system; Part part; } LIST[] = {	// what the plain game's FX_Nuke starts
			{ "NukeMushroomExplosion", PART_CLOUD }, { "NukeMushroomCloudRing", PART_CLOUD }, { "NukeMushroomRing", PART_CLOUD },
			{ "NukeMushroomStem", PART_CLOUD }, { "NukeRing", PART_CLOUD }, { "NukeBlastWave", PART_CLOUD }, { "NukeShockwave", PART_CLOUD },
			{ "NukeShockwaveInverted", PART_CLOUD }, { "NukeFlare", PART_FLASH }, { "NukeRadiationInitial", PART_HAZE },
			{ "RadiationFieldLarge", PART_HAZE } };	// (the glow on the ground adds up to one yellow patch: it waits with the haze)
		for (const auto& l : LIST)
			if (strcmp(system, l.system) == 0)
				return l.part;
		return PART_NONE;
	}

	/// The same for the smaller ones.
	const float SMALL_WAIT = 5.2f, SHARED_WAIT = 0.7f;	///< seconds: the last of a list's systems may start this much later
	/// What is left of the radiation's glow on the ground: it burned right over the stem. A little from the start: the place is deadly
	inline float smallHazeLeft(float b) { return 0.22f + 0.78f * smooth(9.0f, 14.0f, b); }
	inline Part endingOf(const char* ending)
	{
		if (strcmp(ending, "Flare") == 0)
			return PART_FLASH;
		static const char* const ENDINGS[] = { "MushroomExplosion", "MushroomCloudRing", "MushroomRing", "MushroomStem", "Ring", "BlastWave", "Shockwave", "ShockwaveInverted" };
		for (const char* p : ENDINGS)
			if (strcmp(ending, p) == 0)
				return PART_CLOUD;
		const GXPackLists::Entry* e = GXPackLists::lists().exact(GXPackLists::SMALL_NUKE_PARTS, ending);
		return e != nullptr && e->has("Ending") ? PART_CLOUD : PART_NONE;
	}
	inline SmallPart smallPartOf(const char* system)
	{
		SmallPart listed = { PART_NONE, false };
		if (listedPart(GXPackLists::SMALL_NUKE_PARTS, system, listed))
			return listed;
		if (strcmp(system, "RadiationFieldMedium") == 0 || strcmp(system, "RadiationFieldSmall") == 0)
			return { PART_HAZE, false };
		if (strcmp(system, "NeutronFlare") == 0)
			return { PART_FLASH, true };
		static const char* const CLOUDS[] = { "NeutronDustRingDust", "seismicDust", "UpgradeCarpetBombWave", "UpgradeCarpetBombExplosionPuff" };
		for (const char* p : CLOUDS)
			if (strcmp(system, p) == 0)
				return { PART_CLOUD, true };
		// what starts like a family and goes on with one of the endings
		static const char* const FAMILIES[] = { "NukeCannon", "NukeGLA", "NukeBaikonur", "Nuke" };
		for (const char* f : FAMILIES)
		{
			const Part part = strncmp(system, f, strlen(f)) == 0 ? endingOf(system + strlen(f)) : PART_NONE;
			if (part != PART_NONE)
				return { part, false };
		}
		for (const GXPackLists::Entry& e : GXPackLists::lists().of[GXPackLists::SMALL_NUKE_PARTS])
		{
			const Part part = e.has("Family") && GXPackLists::same(e.name.c_str(), system, e.name.size()) ? endingOf(system + e.name.size()) : PART_NONE;
			if (part != PART_NONE)
				return { part, false };
		}
		return { PART_NONE, false };
	}

	/// Fills d; false = nothing to draw. b = seconds since the blast (x its speed, a smaller one)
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
