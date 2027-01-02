/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 0 Hour Remastered contributors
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

// 0 Hour Remastered (Fuel Air Bomb, drawing only), changed for GeneralsX: the bomb over its life as one cloud of the kind
// GX_FOG_KIND_BLAST (gx_fog_blast.frag). Plain sums only, no random numbers, no game headers: tests/gx checks them.
// Ours: a size (the MOAB is bigger) and a blast without an ignition before it (the MOAB goes off at once).

#pragma once

#include <math.h>
#include <string.h>

#include "Common/GXPackLists.h"

namespace ZHRFuelAir
{
	inline float smooth(float a, float b, float x)
	{
		const float t = (x - a) / (b - a), c = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
		return c * c * (3.0f - 2.0f * c);
	}
	inline float rise(float t, float tau) { return 1.0f - expf(-t / tau); }
	/// 1 = night, 0 = day, from the map's sun colour
	inline float nightAmount(float r, float g, float b, bool nightMap) { return nightMap ? 1.0f : 1.0f - smooth(0.25f, 0.55f, 0.3f * r + 0.59f * g + 0.11f * b); }

	const float BLAST_LIFE = 11.0f;	///< seconds from the detonation until the last glow in the scorched ground has gone (the smoke: 8.6)
	const float FRONT_START = 0.66f;	///< seconds from the ignition until the flame front leaves the middle
	const float FRONT_TIME = 0.36f;	///< and how long it takes through the mist (the detonation comes 1.0 to 1.1 s after the ignition)
	const float WAIT_IGNITE = 6.0f, WAIT_BLAST = 1.3f;	///< seconds it waits for the next step before all of it fades (a step in the fog of war is never told)

	/// The three moments: seconds since the bomb opened, since the ignition and since the detonation (negative = not yet)
	struct Times { float open, ignite, blast; };

	inline bool over(const Times& t)
	{
		if (t.blast >= 0.0f)
			return t.blast >= BLAST_LIFE;
		return t.ignite >= 0.0f ? t.ignite >= WAIT_BLAST + 1.0f : t.open >= WAIT_IGNITE + 1.0f;
	}

	/// The flame front: outwards ever faster
	inline float frontAt(float ignite)
	{
		const float x = (ignite - FRONT_START) / FRONT_TIME;
		if (x <= 0.0f)
			return 0.0f;
		const float c = x > 1.0f ? 1.0f : x;
		return 105.0f * c * c * (1.6f - 0.6f * c);
	}

	/// Before it: a spark, then thin flames feeling their way out (0..1)
	inline float crawlAt(float ignite)
	{
		if (ignite <= 0.0f)
			return 0.0f;
		const float x = ignite / FRONT_START;
		const float c = 0.07f * smooth(0.0f, 0.10f, ignite) + 0.62f * powf(x < 1.4f ? x : 1.4f, 1.7f);
		return (c < 1.0f ? c : 1.0f) * (1.0f - smooth(FRONT_START + 0.08f, FRONT_START + 0.26f, ignite));
	}

	/// What an effect list (the plain game's here, a mod's in its gxlists.txt) means for such a bomb
	enum Step { STEP_NONE = 0, STEP_OPEN, STEP_OPEN_BURNING, STEP_IGNITE, STEP_BLAST, STEP_BLAST_ALONE };	///< BURNING: lit as it opens, goes off by itself; BLAST: ends a bomb that is there; ALONE: also one of its own
	const float OWN_BLAST = 1.1f;	///< a BURNING bomb's gas is lit the moment it is let out and goes off 1.0 to 1.1 s later; its own effects are not always shown
	struct Sign { int step; bool moab; };
	inline Sign signOf(const char* fx)
	{
		static const struct { const char* name; Sign sign; } KNOWN[] = {
			{ "FX_DaisyCutterExplode", { STEP_OPEN, false } }, { "FX_DaisyCutterIgnite", { STEP_IGNITE, false } },
			{ "FX_DaisyCutterFinalExplosion", { STEP_BLAST, false } }, { "FX_MOABExplode", { STEP_OPEN, true } }, { "FX_MOABIgnite", { STEP_IGNITE, true } },
			{ "FX_MOABFinalExplosion", { STEP_BLAST, true } }, { "WeaponFX_MOAB_Blast", { STEP_BLAST_ALONE, true } } };
		static const struct { const char* word; int step; } WORDS[] = { { "Open", STEP_OPEN }, { "Burning", STEP_OPEN_BURNING }, { "Ignite", STEP_IGNITE },
			{ "Blast", STEP_BLAST }, { "BlastAlone", STEP_BLAST_ALONE }, { "None", STEP_NONE } };
		if (const GXPackLists::Entry* e = GXPackLists::lists().exact(GXPackLists::FUEL_BOMBS, fx))
			for (const auto& w : WORDS)
				if (e->has(w.word))
					return { w.step, w.step != STEP_NONE && e->has("Moab") };
		for (const auto& k : KNOWN)
			if (fx != nullptr && strcmp(fx, k.name) == 0)
				return k.sign;
		return { STEP_NONE, false };
	}

	/// The particle systems such a blast takes the place of; its gas stays until the flames have run through it
	enum Part { PART_NONE = 0, PART_FIRE, PART_OPENING, PART_GAS };	///< OPENING: many effects use it, a bomb's only at its very spot and time
	inline int partOf(const char* system)
	{
		static const char* const FIRE[] = { "DaisyExplosionScatterIgnite1", "DaisyExplosionScatterIgnite2", "DaisyFlameShockwave", "DaisyFlameShockwaveSmoke",
			"DaisyExplosion", "DaisyExplosionSmoke", "MOABMushroomStem", "MOABExplosionArms", "MOABDustWave", "MOABsparks" };
		for (const char* f : FIRE)
			if (strcmp(system, f) == 0)
				return PART_FIRE;
		// a MOAB's big flare, ring of flames and ring of light: flat pictures the ground cuts into stripes across the new fire
		static const char* const OPENING[] = { "BuggySubExplosion", "StructureTransitionLargeFlare", "NukeCannonBlastWave", "MOABRing" };
		for (const char* o : OPENING)
			if (strcmp(system, o) == 0)
				return PART_OPENING;
		static const char* const GAS[] = { "DaisyExplosionGasSpray", "DaisyExplosionScatter", "DaisyExplosionGas" };
		for (const char* g : GAS)
			if (strcmp(system, g) == 0)
				return PART_GAS;
		return PART_NONE;
	}
	/// How much of the gas is left, seconds after the ignition (negative = not lit)
	inline float gasLeft(float ignite) { return ignite < 0.0f ? 1.0f : 1.0f - smooth(FRONT_START - 0.05f, FRONT_START + 0.22f, ignite); }

	const float MOAB_SIZE = 1.15f;	///< of the fuel air bomb's

	/// Fills d; false = nothing to draw. slopeX / slopeY = the ground's rise per unit under the bomb
	template <class Cloud> inline bool cloudAt(const Times& t, float x, float y, float groundZ, float slopeX, float slopeY, float seed, float night, float size, Cloud& d)
	{
		if (over(t) || t.open < 0.0f)
			return false;
		memset(&d, 0, sizeof(d));
		d.kind = 1;	// GX_FOG_KIND_BLAST
		const float b = t.blast;
		const bool lit = b >= 0.0f;
		const float front = frontAt(t.ignite);
		float mist = smooth(0.0f, 0.7f, t.open);
		if (!lit)
			mist *= t.ignite >= 0.0f ? 1.0f - smooth(WAIT_BLAST, WAIT_BLAST + 1.0f, t.ignite) : 1.0f - smooth(WAIT_IGNITE, WAIT_IGNITE + 1.0f, t.open);
		else
			mist *= 1.0f - smooth(0.0f, 0.30f, b);
		float R = front > 9.0f ? 0.86f * front : 0.0f, H = 0.32f * R;
		float heat = 1.0f, cover = 0.0f, gone = 0.0f, flash = 0.0f, burn = 0.0f, dust = 0.0f, dustR = 0.0f, shell = 0.0f, roll = 0.3f, zp = 10.0f, Rp = 1.0f;
		float ground = crawlAt(t.ignite), scroll = 0.0f;
		if (lit)
		{
			const float out = rise(b, 0.15f), in = smooth(1.0f, 4.4f, b);
			R += (132.0f - R) * out;
			H += (52.0f - H) * rise(b, 0.20f);
			R *= (1.0f + 0.07f * smooth(0.2f, 1.4f, b)) * (1.0f - 0.64f * in);
			H *= (1.0f + 0.22f * smooth(0.2f, 1.4f, b)) * (1.0f - 0.50f * in);
			// the fire is drawn in and climbs
			Rp = (18.0f + 34.0f * smooth(0.1f, 1.6f, b) - 6.0f * in + 14.0f * smooth(4.0f, 8.0f, b)) * smooth(0.0f, 0.4f, b) + 1.0f;
			zp = 10.0f + 12.0f * smooth(0.0f, 0.3f, b) + 46.0f * smooth(0.2f, 2.0f, b) + 70.0f * smooth(1.0f, 6.0f, b);
			heat = expf(-powf(b / 3.3f, 1.8f));
			cover = 0.52f * smooth(0.0f, 1.7f, b) + 0.48f * smooth(1.4f, 5.0f, b);
			gone = smooth(4.4f, 8.6f, b);
			flash = 0.55f * expf(-b / 0.10f);
			burn = smooth(0.15f, 0.9f, b) * (1.0f - smooth(5.6f, 9.2f, b));
			dustR = 104.0f + 158.0f * rise(b, 0.46f);
			dust = smooth(0.0f, 0.12f, b) * (1.0f - 0.72f * smooth(0.7f, 1.6f, b)) * (1.0f - smooth(1.5f, 2.9f, b));
			shell = b < 0.62f ? 70.0f + 420.0f * b : 0.0f;
			// quick while the blast drives it, then rolling on
			roll = 0.3f + 1.5f * rise(b, 1.0f) * (1.0f - 0.8f * in);	// (the column has none)
			scroll = -(30.0f * rise(b, 0.8f) + 34.0f * b);
			ground = smooth(0.3f, 1.2f, b) * (1.0f - smooth(8.6f, BLAST_LIFE, b));
		}
		d.x = x; d.y = y; d.z = groundZ;
		d.radius = (430.0f - 170.0f * smooth(0.3f, 3.0f, b)) * size;	// how far its light reaches
		d.height = 200.0f * size;	// (the shader takes the size of the whole blast from it: 200 = as written here)
		d.shape[0] = R * 0.01f;
		d.shape[1] = H * 0.01f;
		d.shape[2] = heat;
		d.shape[3] = cover;
		d.shape[4] = dustR * 0.01f;
		d.shape[5] = gone;
		d.shade[0] = flash;
		d.shade[1] = dust;
		d.shade[2] = mist;
		d.churn = roll;
		d.glow[0] = front * 0.1f;
		d.glow[1] = zp * 0.1f;
		d.glow[2] = Rp * 0.1f;
		d.glowRadius = shell;
		d.slopeX = slopeX; d.slopeY = slopeY; d.glowZ = burn;
		// oily soot, nearly black
		const float dark = 1.0f - 0.35f * night;
		d.lit[0] = 0.118f * dark; d.lit[1] = 0.115f * dark; d.lit[2] = 0.114f * dark;
		// the billows are carried out with the dome and drawn in with it, half of it as growth of their own
		d.density = powf(132.0f / (R > 45.0f ? R : 45.0f), 0.55f);
		if (lit)
			d.density += (1.12f - d.density) * smooth(0.0f, 2.2f, b);
		d.opacity = !lit && t.ignite >= 0.0f ? 1.0f - smooth(WAIT_BLAST, WAIT_BLAST + 1.0f, t.ignite) : 1.0f;	// (the detonation was not seen: burns out)
		d.noiseScale = 58.0f;
		d.shadow = ground;	// the crawling flames' reach, then the scorched ground
		d.scroll = scroll;
		d.seed = seed;
		return d.opacity > 0.002f;
	}
}
