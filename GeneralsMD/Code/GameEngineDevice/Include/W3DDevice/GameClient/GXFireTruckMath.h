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

// GeneralsX: battlefield looks (FireTrucks). A bomb truck goes off as the fuel air bomb's rolling fire cloud (W3DRemasterFuelAirMath.h),
// smaller and quicker: which of Chaos's effect lists, and which of their particle systems the cloud takes the place of. The trucks
// with toxin keep their classic look: their cloud is the poison. Plain sums only, no game headers: tests/gx checks them. Drawing only.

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
			{ "WeaponFX_BombTruckDefaultBombDetonation", { 0.45f, 1.5f } },	// (a few other big bangs of Chaos borrow this list)
			{ "Demo_WeaponFX_BombTruckDefaultBombDetonation", { 0.45f, 1.5f } },
			{ "WeaponFX_BombTruckHighExplosiveBombDetonation", { 0.60f, 1.3f } },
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

	/// The systems the cloud stands for: the yellow fire ball, the fire arms and their trails, the flat rings and the puff. The flare, the dust and the
	/// flying dirt stay. shared: other explosions use that system too, so it is the truck's only when it starts right with it
	enum Part { PART_NONE = 0, PART_FIRE };
	struct TruckPart { Part part; bool shared; };
	const float OWN_WAIT = 0.5f, SHARED_WAIT = 0.25f;	///< seconds: Chaos starts the trails 0.1 s after the bang
	inline TruckPart partOf(const char* system)
	{
		static const char* const SHARED[] = { "BombTruckExplosion", "UpgradeCarpetBombWave",	// (the toxin trucks have the fire ball too)
			 "UpgradeCarpetBombExplosionPuff" };
		for (const char* p : SHARED)
			if (strcmp(system, p) == 0)
				return { PART_FIRE, true };
		if (strncmp(system, "Demo_", 5) == 0)
			system += 5;
		static const char* const OWN[] = { "BombTruckDefaultExplosionArms", "BombTruckDefaultExplosionTrailArms",
			"BombTruckHEExplosionArms", "BombTruckHEExplosionTrailArms", "BombTruckHEShockwave" };
		for (const char* p : OWN)
			if (strcmp(system, p) == 0)
				return { PART_FIRE, false };
		return { PART_NONE, false };
	}
}
