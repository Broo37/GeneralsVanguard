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

// 0 Hour Remastered's gas clouds, the sums: toxin and anthrax fields drawn as 3D ground fog (GXHud.ini ToxinFog). Plain C++, so
// tests/gx can check them. DRAWING ONLY: a poison field is a logic object that fires a weapon about twice a second; that
// weapon's effect starts a field particle system whose emission radius is the damage radius. Those systems are read, nothing else.
// Ours: drifting clouds, viral fields and a Toxin Tractor's sprayed ring are fog too; stream puddles inside a fog give way. The words
// and pictures only a mod has are in its gxlists.txt (Common/GXPackLists.h).

#pragma once

#include <ctype.h>
#include <math.h>
#include <string.h>

#include "Common/GXPackLists.h"

namespace ZHRGas
{
	enum Kind { KIND_NONE = 0, KIND_TOXIN, KIND_ANTHRAX, KIND_GAMMA, KIND_VIRAL, KIND_COUNT };

	/// What a gas particle system is to the fog
	enum Role
	{
		ROLE_NONE = 0,
		ROLE_FIELD,		///< a field's flat puddles: it stands still
		ROLE_RING,		///< the ring of puddles a Toxin Tractor sprays round itself: it may drive on
		ROLE_CLOUD,		///< upright clouds round something that drifts slowly
		ROLE_PUDDLE,	///< a stream's puddle: starts no fog, but is not drawn inside one
		ROLE_COUNT
	};
	struct Gas
	{
		int kind, role;
	};

	// field life (frames at 30 a second, whatever the simulation's rate)
	const int FADE_IN_FRAMES = 36;		///< the fog grows in over 1.2 s while the first puddles spread
	const int NEW_SYSTEM_GAP = 24;		///< the weapon fires every 15 frames (a few every 18 or 20); 24 without a new system = the field is gone
	const int FADE_OUT_FRAMES = 60;		///< the classic puddles fade over 2 s, so does the fog
	const int MAX_FIELDS = 96;

	const int GROUND_N = 6;				///< the ground grid under the fog: 6 x 6 heights
	const float FOG_RADIUS = 0.94f;		///< the drawn fog's radius x the field's (its soft rim then ends on the field's circle)
	inline float groundNode(int i, float fieldRadius)	///< grid node i's offset from the field's centre on one axis
	{
		const float h = 1.08f * FOG_RADIUS * fieldRadius;
		return -h + 2.0f * h * (float)i / (float)(GROUND_N - 1);
	}

	inline bool containsNoCase(const char* s, const char* what)
	{
		if (s == 0)
			return false;
		const size_t n = strlen(what);
		for (; *s != 0; ++s)
		{
			size_t i = 0;
			while (i < n && s[i] != 0 && tolower((unsigned char)s[i]) == tolower((unsigned char)what[i]))
				++i;
			if (i == n)
				return true;
		}
		return false;
	}

	/// A word in a system's name: the gas it stands for, and where it makes gas of the system
	enum { IN_FIELD = 1, IN_PUDDLE = 2, MAKES_CLOUD = 4 };
	struct Word { const char* word; int kind, at; };

	/// The gas a line of a pack's list names, KIND_NONE = none
	inline int listedKind(const GXPackLists::Entry& e)
	{
		return e.has("Viral") ? KIND_VIRAL : e.has("Gamma") ? KIND_GAMMA : e.has("Toxin") ? KIND_TOXIN : e.has("Anthrax") ? KIND_ANTHRAX : KIND_NONE;
	}

	/// Which gas a particle system is and what it does, by its name. Sprays, trails and blasts stay as they are.
	inline Gas classify(const char* name)
	{
		const Gas none = { KIND_NONE, ROLE_NONE };
		const GXPackLists::Lists& lists = GXPackLists::lists();
		if (const GXPackLists::Entry* e = lists.find(GXPackLists::GAS, name))	// the whole name
		{
			const Gas is = { listedKind(*e), e->has("Field") ? ROLE_FIELD : e->has("Ring") ? ROLE_RING : e->has("Cloud") ? ROLE_CLOUD : e->has("Puddle") ? ROLE_PUDDLE : ROLE_NONE };
			if (is.kind != KIND_NONE && is.role != ROLE_NONE)
				return is;
			if (e->has("None"))
				return none;
		}
		if (containsNoCase(name, "Fire"))
			return none;

		// its words: the plain game's, and the pack's (which may give one of ours another meaning)
		bool says[KIND_COUNT] = {};
		int at = 0;
		const auto take = [&](const Word& w)
		{
			if (!containsNoCase(name, w.word))
				return;
			says[w.kind] = true;
			at |= w.at;
		};
		static const Word WORDS[] = { { "Anthrax", KIND_ANTHRAX, IN_FIELD | IN_PUDDLE }, { "Viral", KIND_VIRAL, IN_FIELD | IN_PUDDLE }, { "Gamma", KIND_GAMMA, 0 },
			{ "Poison", KIND_NONE, IN_FIELD }, { "Toxin", KIND_NONE, IN_PUDDLE } };
		for (const Word& w : WORDS)
			if (lists.exact(GXPackLists::GAS_WORDS, w.word) == 0)
				take(w);
		for (const GXPackLists::Entry& e : lists.of[GXPackLists::GAS_WORDS])
			take({ e.name.c_str(), listedKind(e), (e.has("Field") ? IN_FIELD : 0) | (e.has("Puddle") ? IN_PUDDLE : 0) | (e.has("Cloud") ? MAKES_CLOUD : 0) });

		const bool outbreak = containsNoCase(name, "ViralOutbreak");
		Gas gas = none;
		if (containsNoCase(name, "Field"))
			gas.role = (at & IN_FIELD) ? ROLE_FIELD : ROLE_NONE;
		else if ((at & MAKES_CLOUD) || (outbreak && containsNoCase(name, "Fumes")))
			gas.role = ROLE_CLOUD;
		else if (outbreak && containsNoCase(name, "Clouds"))
			gas.role = ROLE_FIELD;
		else if (containsNoCase(name, "Puddle") && (at & IN_PUDDLE))
			gas.role = containsNoCase(name, "Large") ? ROLE_RING : ROLE_PUDDLE;
		if (gas.role == ROLE_NONE)
			return none;
		// a name that says two gases: the first of these
		gas.kind = says[KIND_VIRAL] ? KIND_VIRAL : says[KIND_GAMMA] ? KIND_GAMMA : says[KIND_TOXIN] ? KIND_TOXIN : says[KIND_ANTHRAX] ? KIND_ANTHRAX : KIND_TOXIN;
		return gas;
	}

	/// How thick the fog is drawn (0 low .. 3 thick; same cost at every level)
	struct DensityLook
	{
		float opacity;		///< x the field's fade in / out
		float density;		///< optical thickness
		float heavy;		///< how much thicker at the ground than at the top
		float seeThrough;	///< units standing in the fog show through it this much more
		float glow;			///< the glow from within
		float bottomClear;	///< the lowest units' height this much thinner than the fog above
	};
	inline DensityLook densityLook(int level)
	{
		static const DensityLook looks[4] = {
			{ 0.38f, 0.24f, 0.20f, 0.90f, 1.30f, 0.75f },
			{ 0.56f, 0.34f, 0.30f, 0.82f, 1.15f, 0.60f },
			{ 0.72f, 0.45f, 0.40f, 0.70f, 1.05f, 0.40f },
			{ 0.85f, 0.55f, 0.50f, 0.50f, 1.00f, 0.00f },
		};
		return looks[level < 0 ? 0 : (level > 3 ? 3 : level)];
	}

	inline float clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

	/// The billows' size: never larger than a large field's, so a bomb's field is not one flat sheet; a drifting cloud's a bit more
	inline float noiseScale(float radius, int role = ROLE_FIELD)
	{
		const float n = radius * 0.22f + 6.0f, most = role == ROLE_CLOUD ? 50.0f : 36.8f;
		return n > most ? most : n;
	}

	/// Is a field system at (x, y) with this radius the same field as one already followed?
	inline bool sameField(float fx, float fy, float fr, float x, float y, float r)
	{
		const float dx = fx - x, dy = fy - y;
		float tol = 0.35f * (fr < r ? fr : r);
		if (tol < 3.0f)
			tol = 3.0f;
		const float rr = fr > r ? fr - r : r - fr;
		return dx * dx + dy * dy <= tol * tol && rr <= 0.25f * (fr > r ? fr : r) + 0.5f;
	}

	const float CLOUD_ABOVE_GROUND = 40.0f;	///< a cloud higher than this hangs in the air (Nurgle's against aircraft): no ground fog

	/// How much of the way to where its newest system stands a moving field goes in so many frames: a smooth drift, not a hop
	/// at every shot; two clouds followed as one settle between them
	inline float driftShare(int role, int frames)
	{
		if (frames <= 0 || (role != ROLE_CLOUD && role != ROLE_RING))
			return 0.0f;
		return 1.0f - powf(1.0f - 1.0f / (role == ROLE_CLOUD ? 24.0f : 12.0f), (float)(frames < 300 ? frames : 300));
	}

	/// How strong the fog is (0..1): grows in, holds while new systems keep coming, then fades like the last puddles.
	/// Below 0 = the field is gone.
	inline float strength(int now, int firstFrame, int lastNewFrame)
	{
		if (now < firstFrame)
			now = firstFrame;
		const float in = clamp01((float)(now - firstFrame + 1) / (float)FADE_IN_FRAMES);
		const int quiet = now - lastNewFrame - NEW_SYSTEM_GAP;
		if (quiet <= 0)
			return in * in * (3.0f - 2.0f * in);
		if (quiet >= FADE_OUT_FRAMES)
			return -1.0f;
		const float out = 1.0f - (float)quiet / (float)FADE_OUT_FRAMES;
		const float s = in < out ? in : out;
		return s * s * (3.0f - 2.0f * s);
	}

	/// How much of a field's flat puddles is still drawn, for the strongest its fog has been: they give way while it grows in and
	/// do not come back while it fades
	inline float puddles(float strongest) { return 1.0f - clamp01(strongest); }

	/// The radius the fog is drawn with: a small field's puddle reaches half a particle past the damage circle, so its fog does too
	inline float drawRadius(float radius, float particleSize)
	{
		const float k = clamp01((40.0f - radius) / 20.0f);
		return radius + 0.5f * (particleSize > 0.0f ? particleSize : 0.0f) * k;
	}

	/// Low and heavy: tall enough for billows, low enough to keep soldiers readable
	inline float fogHeight(float radius)
	{
		const float h = radius * 0.28f;
		return h < 8.0f ? 8.0f : (h > 32.0f ? 32.0f : h);
	}
	/// The classic clouds stand a good deal higher than puddles, so does their fog
	inline float fogHeight(float radius, int role) { return fogHeight(radius) * (role == ROLE_CLOUD ? 1.35f : 1.0f); }

	/// How high the thinner bottom band reaches
	inline float clearBand(float fogH)
	{
		const float b = 0.7f * fogH;
		return b < 14.0f ? b : 14.0f;
	}

	/// The glow from within for the map's sun brightness: 0.4 on day maps, 1 on dark ones
	inline float glowForSun(float sunBrightness)
	{
		float t = clamp01((sunBrightness - 0.35f) / 0.45f);
		t = t * t * (3.0f - 2.0f * t);
		return 1.0f - 0.6f * t;
	}

	/// The game multiplies the colour key with the particle's picture. The plain game's puddles and smoke are grey; a mod's pictures may
	/// have a colour of their own (their average, the strongest part = 1): a magenta cloud can be seen purple
	inline void pictureTint(const char* picture, float out[3])
	{
		out[0] = out[1] = out[2] = 1.0f;
		for (const GXPackLists::Entry& e : GXPackLists::lists().of[GXPackLists::GAS_PICTURES])
		{
			float tint[3];
			if (!containsNoCase(picture, e.name.c_str()) || e.numbers(tint, 3) != 3)
				continue;
			for (int k = 0; k < 3; ++k)
				out[k] = tint[k];
			return;
		}
	}

	/// The fog's colour from the system's brightest colour key: the game's own hue, a little calmer, never too dark to read
	inline void fogColour(int kind, float r, float g, float b, float out[3], int role = ROLE_FIELD)
	{
		float top = r > g ? (r > b ? r : b) : (g > b ? g : b);
		if (top < 0.05f)	// no usable colour key
		{
			static const float own[KIND_COUNT][3] = { { 0, 0, 0 }, { 0.18f, 0.79f, 0.26f }, { 0.34f, 0.38f, 0.82f }, { 0.50f, 0.22f, 0.85f }, { 0.85f, 0.20f, 0.25f } };
			const int k = kind > KIND_NONE && kind < KIND_COUNT ? kind : (int)KIND_TOXIN;
			r = own[k][0];
			g = own[k][1];
			b = own[k][2];
		}
		const float grey = (r + g + b) / 3.0f;
		const float toGrey = kind == KIND_ANTHRAX ? -0.25f : 0.2f;	// beta's own blue is greyish: made a little stronger instead
		r += (grey - r) * toGrey;
		g += (grey - g) * toGrey;
		b += (grey - b) * toGrey;
		top = r > g ? (r > b ? r : b) : (g > b ? g : b);
		const float k = top > 0.0f ? (role == ROLE_CLOUD ? 0.6f : 0.85f) / top : 1.0f;	// the classic clouds are deep, puddles glow
		out[0] = clamp01(r * k);
		out[1] = clamp01(g * k);
		out[2] = clamp01(b * k);
	}
}
