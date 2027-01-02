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

// GeneralsX: battlefield looks (FireTrucks). A bomb truck, and what else Chaos blows up with a bomb truck's effect lists (oil derricks,
// refineries, civilian buildings, a Scud Storm ...), goes off as the fuel air bomb's rolling fire cloud (W3DRemasterFuelAirMath.h), smaller
// and quicker: which lists, and which of their particle systems the cloud takes the place of. Chaos's own truck always carries toxin
// (...HighExplosiveBio...): its fire and green smoke go, the poison field on the ground stays and says it. With anthrax the blast is blue on purpose, so a player
// reads the upgrade from it: those lists keep their look. The Demolition general's truck is nuclear (GXNukeCloudMath.h).
// Plain sums only, no game headers: tests/gx checks them. Drawing only.

#pragma once

#include <string.h>

#include "W3DRemasterFuelAirMath.h"

namespace GXTruck
{
	/// size 0 = not one. Size: of the fuel air bomb's cloud (its fire is 132 wide, a truck hurts 65 to 85 around it); speed: how much faster it lives
	struct Blast { float size, speed; };
	inline Blast blastOf(const char* fx)
	{
		static const struct { const char* fx; Blast is; } LIST[] = {
			{ "WeaponFX_BombTruckHighExplosiveBioBombDetonation", { 0.60f, 1.3f } },	// the GLA bomb truck, every one of them
			{ "WeaponFX_BombTruckDefaultBombDetonation", { 0.45f, 1.5f } },	// artillery platforms, war fortresses, oil derricks ...
			{ "Demo_WeaponFX_BombTruckDefaultBombDetonation", { 0.45f, 1.5f } },
			{ "WeaponFX_BombTruckHighExplosiveBombDetonation", { 0.60f, 1.3f } },	// refineries, civilian buildings
			{ "Demo_WeaponFX_BombTruckHighExplosiveBombDetonation", { 0.60f, 1.3f } } };
		if (fx != nullptr)
			for (const auto& l : LIST)
				if (strcmp(fx, l.fx) == 0)
					return l.is;
		return { 0.0f, 1.0f };
	}

	/// Seconds of the truck's cloud, from the seconds since it went off: it opens and goes off at once
	inline ZHRFuelAir::Times timesOf(float since, float speed) { return { since * speed, -1.0f, since * speed }; }
	inline float lifeOf(float speed) { return ZHRFuelAir::BLAST_LIFE / speed; }
	inline float smooth01(float b) { return ZHRFuelAir::smooth(0.3f, 0.8f, b); }	///< the flare's way out, seconds since the blast

	/// The systems the cloud stands for. Chaos's fire balls, their smoke and the burning trails ride on the particles of carrier systems
	/// (...ExplosionArms, ...ExplosionTrailArms): those know no place of their own and start far out and seconds later (rides).
	/// The flat rings and the puff go too. The flare shines for a moment and fades (a flat picture the ground cuts off straight).
	/// The flying dirt stays.
	/// shared: other explosions use that system too, so it is the truck's only when it starts right with it
	enum Part { PART_NONE = 0, PART_FIRE, PART_FLARE };
	inline float flareLeft(float b) { return 1.0f - smooth01(b); }
	struct TruckPart { Part part; bool shared, rides; };
	const float OWN_WAIT = 0.5f, SHARED_WAIT = 0.25f;	///< seconds: Chaos starts the trails 0.1 s after the bang
	const float RIDE_WAIT = 9.0f, RIDE_REACH = 170.0f;	///< a trail flies for 250 frames and leaves smoke all the way
	inline TruckPart partOf(const char* system)
	{
		// (seismicDust: grey flat pictures in the middle of the fire, cut off straight by the ground)
		// The truck also dies as any vehicle does (FX_BuggyNewDeathExplosion): its smoke and flame are more of those flat pictures.
		// Shared means: only with a fire blast at that spot and moment, so every other vehicle keeps its explosion.
		static const char* const SHARED[] = { "UpgradeCarpetBombWave", "UpgradeCarpetBombExplosionPuff", "seismicDust",
			"BuggyNewExplosionSmoke", "BuggyNewExplosionFlameSlave", "SpectreHowitzerExplosionCloud", "SpectreHotPillarArmFlame", "SpectreHotPillarArmFlameSlave" };
		for (const char* p : SHARED)
			if (strcmp(system, p) == 0)
				return { PART_FIRE, true, false };
		if (strncmp(system, "Demo_", 5) == 0)
			system += 5;
		if (strncmp(system, "BombTruck", 9) != 0)
			return { PART_NONE, false, false };
		system += 9;
		if (strncmp(system, "Default", 7) == 0)
			system += 7;
		else if (strncmp(system, "HEBio", 5) == 0)
			system += 5;
		else if (strncmp(system, "HE", 2) == 0)
			system += 2;	// (HEAnthrax...: no part below has that name)
		else
			return { PART_NONE, false, false };
		static const char* const OWN[] = { "ExplosionArms", "ExplosionTrailArms", "Shockwave" };
		for (const char* p : OWN)
			if (strcmp(system, p) == 0)
				return { PART_FIRE, false, false };
		if (strcmp(system, "LenzFlare") == 0)
			return { PART_FLARE, false, false };
		static const char* const RIDES[] = { "Explosion", "Smoke", "ExplosionTrail", "ExplosionTrailSmoke" };
		for (const char* p : RIDES)
			if (strcmp(system, p) == 0)
				return { PART_FIRE, false, true };
		return { PART_NONE, false, false };
	}
}
