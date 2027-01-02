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

// W3DRemasterBigBlast.h. Follows a bomb by its effect lists as 0 Hour Remastered does (its W3DRemasterFuelAir.cpp), with Chaos's own
// lists: there the parachute opens the bomb (FX_FuelAirBombExplosion) and the MOAB goes off at once (WeaponFX_MOAB_Blast).
// Ours: the nuclear missile's mushroom (BigNukes, GXNukeCloudMath.h) and the smaller nukes' (SmallNukes), a switch each.
// And a bomb truck's fire cloud (FireTrucks, GXFireTruckMath.h): the fuel air bomb's, smaller, at once.

#include <math.h>
#include <unordered_map>
#include <vector>

#include "Common/GlobalData.h"
#include "Common/NameKeyGenerator.h"
#include "GameClient/FXList.h"
#include "GameClient/GXBattlefieldLooks.h"
#include "GameClient/ParticleSys.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/TerrainLogic.h"
#include "W3DDevice/GameClient/GXFireTruckMath.h"
#include "W3DDevice/GameClient/GXNukeCloudMath.h"
#include "W3DDevice/GameClient/GxFogPass.h"
#include "W3DDevice/GameClient/W3DRemasterBigBlast.h"
#include "W3DDevice/GameClient/W3DRemasterFuelAirMath.h"

namespace
{
	const float SAME_BOMB = 60.0f;		///< the gas falls a little between a bomb's effects
	const float FIRE_REACH = 340.0f;	///< a bomb's particles are never further from its middle
	const float HIGHEST = 120.0f;		///< a bomb that goes off higher above the ground keeps its classic look
	const float HIGHEST_NUKE = 200.0f;	///< Chaos lets the missile's gas go off up to 110 above the ground or a roof
	const int PART_NUKE = 100;			///< + GXNuke::Part, beside ZHRFuelAir::Part
	const int PART_SMALL = 200, PART_SHARED = 300;	///< the same for a smaller nuke's (GXNuke::smallPartOf)
	const int PART_TRUCK = 400, PART_TRUCK_SHARED = 500, PART_TRUCK_RIDES = 600;	///< a bomb truck's (GXTruck::partOf)
	enum { BOMBS = 1, NUKES = 2, SMALL = 4, TRUCKS = 8 };	///< what is switched on
	const size_t MOST = 8, MOST_SMALL = 16, MOST_TRUCKS = 8;	///< more at once stay classic
	const float SAME_TRUCK = 14.0f;		///< x its size: two trucks this near in a third of a second are one cloud
	const float HIGHEST_TRUCK = 40.0f;	///< one that goes off on a bridge or in the air keeps its classic look
	const float SAME_SPOT = 5.0f;		///< a smaller nuke's systems start right where it went off
	const float SAME_BLAST = 25.0f;		///< x its size: two smaller nukes this near in a third of a second are one; the bombs of a carpet are not
	const float HIGHEST_SMALL = 40.0f;	///< one that goes off in the air, on a roof or a bridge keeps its classic look
	const float ANOTHER_GAME = 5.0f;	///< seconds the clock never jumps in one game

	struct Bomb
	{
		float x, y, z, slopeX, slopeY, seed;
		float open, ignite, blast;	///< logic frames; < 0 = not yet
		unsigned int id;
		float nuke;					///< a nuclear missile's size, 0 = a bomb
		float speed;				///< how fast a nuke lives
		bool little;
		float truck;				///< a bomb truck's size, 0 = not one (speed: how fast it lives)
		bool moab, ownClock;		///< ownClock: goes off OWN_BLAST after its ignition when nothing told it to
	};
	std::vector<Bomb> s_bombs;

	struct Origin { float x, y, frame, lit; unsigned int id; bool nuke; float speed = 1.0f; bool little = false; bool bare = false; bool truck = false; };	///< bare: no room for its cloud in this frame; id 0 = a smaller nuke that stays classic; where a cloud was: what its systems leave behind stays hidden; lit: the frame its gas caught fire, < 0 = not yet
	std::vector<Origin> s_origins;
	struct Owned { UnsignedInt start; unsigned int origin; };	///< origin: 0 = none of ours
	std::unordered_map<UnsignedInt, Owned> s_owned;	///< by system id; only the systems partOf names
	std::unordered_map<const ParticleSystemTemplate*, int> s_parts;	///< templates live as long as the game
	struct Meaning { ZHRFuelAir::Sign sign; float nuke; GXNuke::Small little; GXTruck::Blast truck; };
	std::unordered_map<UnsignedInt, Meaning> s_signs;	///< by effect list

	int s_mode = -1;
	float s_now = 0.0f;
	bool s_drawn = false;
	unsigned int s_total = 0;

	float distance2(float ax, float ay, float bx, float by) { return (ax - bx) * (ax - bx) + (ay - by) * (ay - by); }
	float seconds(float frames) { return frames / (float)LOGICFRAMES_PER_SECOND; }

	void checkGame()	///< the clock went back or jumped ahead: another game
	{
		const float now = (float)TheGameLogic->getFrame();
		if (now + 2.0f < s_now || seconds(now - s_now) > ANOTHER_GAME)
		{
			s_bombs.clear();
			s_origins.clear();
			s_owned.clear();
		}
		s_now = now;
	}

	float slopeAt(float x0, float y0, float x1, float y1, float across)
	{
		const float s = (TheTerrainLogic->getGroundHeight(x1, y1) - TheTerrainLogic->getGroundHeight(x0, y0)) / across;
		return s < -0.25f ? -0.25f : (s > 0.25f ? 0.25f : s);
	}

	size_t count(bool little, bool truck)
	{
		size_t n = 0;
		for (const Bomb& b : s_bombs)
			n += b.little == little && (b.truck > 0.0f) == truck ? 1 : 0;
		return n;
	}

	Bomb* start(const Coord3D& pos, bool moab, float nuke = 0.0f, float speed = 1.0f, bool little = false, float truck = 0.0f)
	{
		const float ground = TheTerrainLogic->getGroundHeight(pos.x, pos.y), reach = little ? 80.0f * nuke : truck > 0.0f ? 80.0f * truck : 80.0f;
		if (count(little, truck > 0.0f) >= (little ? MOST_SMALL : truck > 0.0f ? MOST_TRUCKS : MOST)
			|| pos.z - ground > (little ? HIGHEST_SMALL : truck > 0.0f ? HIGHEST_TRUCK : nuke > 0.0f ? HIGHEST_NUKE : HIGHEST))
			return nullptr;
		Bomb b;
		b.x = pos.x;
		b.y = pos.y;
		b.z = ground;
		b.slopeX = slopeAt(pos.x - reach, pos.y, pos.x + reach, pos.y, 2.0f * reach);
		b.slopeY = slopeAt(pos.x, pos.y - reach, pos.x, pos.y + reach, 2.0f * reach);
		b.seed = fmodf(fabsf(pos.x * 0.37f + pos.y * 0.73f), 1000.0f);
		b.open = s_now;
		b.ignite = b.blast = -1.0f;
		b.moab = moab;
		b.nuke = nuke;
		b.speed = speed;
		b.little = little;
		b.truck = truck;
		b.ownClock = false;
		b.id = ++s_total;
		s_bombs.push_back(b);
		s_origins.push_back({ pos.x, pos.y, s_now, -1.0f, b.id, nuke > 0.0f, speed, little, false, truck > 0.0f });
		if (s_total <= 12)
			gxLooksLog("BigBlasts: %u: %s at %.0f,%.0f, frame %.0f", s_total, truck > 0.0f ? "fire blast" : little ? "small nuke" : nuke > 0.0f ? "nuclear missile" : moab ? "MOAB" : "fuel air bomb", b.x, b.y, s_now);
		return &s_bombs.back();
	}

	/// The nearest bomb that has not gone off, burning already or not yet
	Bomb* waiting(const Coord3D& pos, bool lit)
	{
		Bomb* best = nullptr;
		float bestDist = SAME_BOMB * SAME_BOMB;
		for (Bomb& b : s_bombs)
		{
			const float d = distance2(b.x, b.y, pos.x, pos.y);
			if (d < bestDist && b.truck <= 0.0f && b.blast < 0.0f && (b.ignite >= 0.0f) == lit)
			{
				best = &b;
				bestDist = d;
			}
		}
		return best;
	}

	bool justGone(const Coord3D& pos)	///< a bomb may end with two effect lists at once
	{
		for (const Bomb& b : s_bombs)
			if (b.nuke <= 0.0f && b.truck <= 0.0f && b.blast >= 0.0f && seconds(s_now - b.blast) < 0.2f && distance2(b.x, b.y, pos.x, pos.y) < SAME_BOMB * SAME_BOMB)
				return true;
		return false;
	}

	void startSmall(const Coord3D& pos, const GXNuke::Small& is)
	{
		for (Bomb& b : s_bombs)
			if (b.little && seconds(s_now - b.blast) < 0.34f && distance2(b.x, b.y, pos.x, pos.y) < SAME_BLAST * SAME_BLAST * b.nuke * b.nuke)
			{
				if (is.size > b.nuke)
				{
					b.nuke = is.size;
					b.speed = is.speed;
					for (Origin& o : s_origins)
						if (o.id == b.id)
							o.speed = is.speed;
				}
				s_origins.push_back({ pos.x, pos.y, s_now, -1.0f, b.id, true, b.speed, true });	// (its systems go too)
				return;
			}
		if (Bomb* b = start(pos, false, is.size, is.speed, true))
			b->blast = s_now;
		else
			s_origins.push_back({ pos.x, pos.y, s_now, -1.0f, 0, true, is.speed, true });
	}

	void startTruck(const Coord3D& pos, const GXTruck::Blast& is)
	{
		for (Bomb& b : s_bombs)
			if (b.truck > 0.0f && seconds(s_now - b.blast) < 0.34f && distance2(b.x, b.y, pos.x, pos.y) < SAME_TRUCK * SAME_TRUCK * b.truck * b.truck)
			{
				if (is.size > b.truck)
				{
					b.truck = is.size;
					b.speed = is.speed;
					for (Origin& o : s_origins)
						if (o.id == b.id)
							o.speed = is.speed;
				}
				s_origins.push_back({ pos.x, pos.y, s_now, -1.0f, b.id, false, b.speed, false, false, true });	// (its systems go too)
				return;
			}
		if (Bomb* b = start(pos, false, 0.0f, is.speed, false, is.size))
			b->blast = s_now;
		else
			s_origins.push_back({ pos.x, pos.y, s_now, -1.0f, 0, false, is.speed, false, false, true });	// (id 0: this one stays classic)
	}

	void effectShown(UnsignedInt nameKey, Real, Int, const Coord3D* pos)	///< FXList: only where the watching player can see it
	{
		auto it = s_signs.find(nameKey);
		if (it == s_signs.end())
		{
			if (TheNameKeyGenerator == nullptr)
				return;
			const AsciiString name = TheNameKeyGenerator->keyToName((NameKeyType)nameKey);
			Meaning m = { { ZHRFuelAir::STEP_NONE, false }, 0.0f, { 0.0f, 1.0f }, { 0.0f, 1.0f } };
			if (s_mode & BOMBS)
				m.sign = ZHRFuelAir::signOf(name.str());
			if (s_mode & NUKES)
				m.nuke = GXNuke::sizeOf(name.str());
			if (s_mode & SMALL)
				m.little = GXNuke::smallOf(name.str());
			if (s_mode & TRUCKS)
				m.truck = GXTruck::blastOf(name.str());
			it = s_signs.emplace(nameKey, m).first;
		}
		const ZHRFuelAir::Sign sign = it->second.sign;
		const float nuke = it->second.nuke;
		const GXNuke::Small little = it->second.little;
		const GXTruck::Blast truck = it->second.truck;
		if ((sign.step == ZHRFuelAir::STEP_NONE && nuke <= 0.0f && little.size <= 0.0f && truck.size <= 0.0f) || pos == nullptr || TheGameLogic == nullptr || TheTerrainLogic == nullptr)
			return;
		checkGame();
		if (little.size > 0.0f)
		{
			startSmall(*pos, little);
			return;
		}
		if (truck.size > 0.0f)
		{
			startTruck(*pos, truck);
			return;
		}
		if (nuke > 0.0f)
		{
			if (Bomb* b = start(*pos, false, nuke))
				b->blast = s_now;
			return;
		}
		if (sign.step == ZHRFuelAir::STEP_OPEN || sign.step == ZHRFuelAir::STEP_OPEN_BURNING)
		{
			Bomb* opened = start(*pos, sign.moab);
			if (opened != nullptr && sign.step == ZHRFuelAir::STEP_OPEN_BURNING)
			{
				opened->ignite = s_now;
				opened->ownClock = true;
			}
			return;
		}
		if (sign.step == ZHRFuelAir::STEP_IGNITE)
		{
			if (waiting(*pos, true) != nullptr)
				return;	// it burns already
			Bomb* bomb = waiting(*pos, false);
			if (bomb == nullptr)
				bomb = start(*pos, sign.moab);	// its opening was not seen
			if (bomb != nullptr)
				bomb->ignite = s_now;
			return;
		}
		Bomb* bomb = waiting(*pos, true);
		if (bomb == nullptr)
			bomb = waiting(*pos, false);
		if (bomb == nullptr && sign.step == ZHRFuelAir::STEP_BLAST_ALONE && !justGone(*pos))
			bomb = start(*pos, sign.moab);
		if (bomb != nullptr)
			bomb->blast = s_now;
	}

	/// The last bomb truck before it at that spot; 0 = none, or one that stays classic
	unsigned int truckAt(const Coord3D& pos, const GXTruck::TruckPart& part, UnsignedInt born)
	{
		const float wait = part.rides ? GXTruck::RIDE_WAIT : part.shared ? GXTruck::SHARED_WAIT : GXTruck::OWN_WAIT;
		const float reach = part.rides ? GXTruck::RIDE_REACH : SAME_SPOT;
		const Origin* last = nullptr;
		for (const Origin& o : s_origins)
			if (o.truck && (float)born + 1.0f >= o.frame && seconds((float)born - o.frame) < wait
				&& distance2(o.x, o.y, pos.x, pos.y) < reach * reach && (last == nullptr || o.frame >= last->frame))
				last = &o;
		return last != nullptr ? last->id : 0;
	}

	unsigned int originAt(const Coord3D& pos, int part, UnsignedInt born)	///< 0 = none
	{
		if (part >= PART_TRUCK)
			return truckAt(pos, { GXTruck::PART_FIRE, part >= PART_TRUCK_SHARED && part < PART_TRUCK_RIDES, part >= PART_TRUCK_RIDES }, born);	// (a flare waits as a fire does)
		if (part > PART_NUKE)
		{
			// The last one before it at that spot. (The missile's hit, two seconds earlier, uses some of the same systems: those stay.)
			const bool little = part > PART_SMALL;
			const float reach = little ? SAME_SPOT : 50.0f;
			const bool haze = part == PART_SMALL + (int)GXNuke::PART_HAZE;	// (the radiation makes a new one all the time)
			const float wait = !little ? 1e9f : haze ? GXNuke::LIFE : (part > PART_SHARED ? GXNuke::SHARED_WAIT : GXNuke::SMALL_WAIT);
			const Origin* last = nullptr;
			for (const Origin& o : s_origins)
				if (o.nuke && o.little == little && (float)born + 1.0f >= o.frame && seconds((float)born - o.frame) * (haze ? o.speed : 1.0f) < wait
					&& distance2(o.x, o.y, pos.x, pos.y) < reach * reach && (last == nullptr || o.frame >= last->frame))
					last = &o;
			return last != nullptr ? last->id : 0;
		}
		if (part == ZHRFuelAir::PART_OPENING)
		{
			for (const Bomb& b : s_bombs)
				if (b.nuke <= 0.0f && b.truck <= 0.0f && s_now - b.open < (float)LOGICFRAMES_PER_SECOND && distance2(b.x, b.y, pos.x, pos.y) < 1.0f)
					return b.id;
			return 0;
		}
		unsigned int best = 0;
		float bestDist = FIRE_REACH * FIRE_REACH;
		for (const Origin& o : s_origins)
			if (!o.nuke && !o.truck && distance2(o.x, o.y, pos.x, pos.y) < bestDist)
			{
				best = o.id;
				bestDist = distance2(o.x, o.y, pos.x, pos.y);
			}
		return best;
	}
}

bool W3DRemasterBigBlast_On()
{
	if (s_mode < 0)
	{
		if (TheGlobalData == nullptr)
			return false;
		s_mode = 0;
		if (!TheGlobalData->m_headless)
			s_mode = (gxLooksSetting("BigBlasts", 0) > 0 ? BOMBS : 0) | (gxLooksSetting("BigNukes", 0) > 0 ? NUKES : 0) | (gxLooksSetting("SmallNukes", 0) > 0 ? SMALL : 0)
				| (gxLooksSetting("FireTrucks", 0) > 0 ? TRUCKS : 0);
		gxLooksLog("BigNukes: %s", (s_mode & NUKES) == 0 ? "off" : "on (a nuclear missile raises a 3D mushroom; Native renderer only)");
		gxLooksLog("SmallNukes: %s", (s_mode & SMALL) == 0 ? "off" : "on (Nuke Cannon shells and other smaller nukes raise a little 3D mushroom; Native renderer only)");
		gxLooksLog("FireTrucks: %s", (s_mode & TRUCKS) == 0 ? "off" : "on (a bomb truck, oil derricks and some buildings go up as a rolling 3D fire cloud; Native renderer only)");
		gxLooksLog("BigBlasts: %s", (s_mode & BOMBS) == 0 ? "off" : "on (fuel air bombs and MOABs are one 3D cloud; Native renderer only)");
		if (s_mode != 0)
			FXList::s_gxBigBlastHook = effectShown;
	}
	return s_mode != 0;
}

unsigned int W3DRemasterBigBlast_Clouds(GxFogCloud* out, unsigned int room, bool& alive)
{
	alive = false;
	if (s_mode <= 0 || TheGameLogic == nullptr || (s_bombs.empty() && s_origins.empty()))
		return 0;
	checkGame();
	const RGBColor& sun = TheGlobalData->m_terrainDiffuse[0];
	const float night = ZHRFuelAir::nightAmount(sun.red, sun.green, sun.blue, TheGlobalData->m_timeOfDay == TIME_OF_DAY_NIGHT);
	const auto since = [](float frame) { return frame < 0.0f ? -1.0f : seconds(s_now - frame); };
	unsigned int n = 0;
	const auto roomFor = [&n, room](const Bomb& b)	// (the toxin fields can fill the room: then the classic look is all there is)
	{
		const bool is = n < room;
		for (Origin& o : s_origins)
			if (o.id == b.id)
				o.bare = !is;
		return is;
	};
	for (size_t i = 0; i < s_bombs.size(); )
	{
		Bomb& b = s_bombs[i];
		if (b.nuke > 0.0f)
		{
			const float age = since(b.blast) * b.speed;
			if (age >= GXNuke::LIFE)
			{
				s_bombs[i] = s_bombs.back();
				s_bombs.pop_back();
				continue;
			}
			if (roomFor(b) && GXNuke::cloudAt(age, b.x, b.y, b.z, b.slopeX, b.slopeY, b.seed, night, b.nuke, out[n]))
				++n;
			++i;
			continue;
		}
		if (b.truck > 0.0f)
		{
			const ZHRFuelAir::Times t = GXTruck::timesOf(since(b.blast), b.speed);
			if (ZHRFuelAir::over(t))
			{
				s_bombs[i] = s_bombs.back();
				s_bombs.pop_back();
				continue;
			}
			if (roomFor(b) && ZHRFuelAir::cloudAt(t, b.x, b.y, b.z, b.slopeX, b.slopeY, b.seed, night, b.truck, out[n]))
				++n;
			++i;
			continue;
		}
		if (b.ownClock && b.blast < 0.0f && seconds(s_now - b.ignite) >= ZHRFuelAir::OWN_BLAST)
			b.blast = s_now;
		if (b.ignite >= 0.0f || b.blast >= 0.0f)
			for (Origin& o : s_origins)
				if (o.id == b.id && o.lit < 0.0f)
					o.lit = b.ignite >= 0.0f ? b.ignite : b.blast - ZHRFuelAir::OWN_BLAST * (float)LOGICFRAMES_PER_SECOND;
		const ZHRFuelAir::Times t = { since(b.open), since(b.ignite), since(b.blast) };
		if (ZHRFuelAir::over(t))
		{
			s_bombs[i] = s_bombs.back();
			s_bombs.pop_back();
			continue;
		}
		if (roomFor(b) && ZHRFuelAir::cloudAt(t, b.x, b.y, b.z, b.slopeX, b.slopeY, b.seed, night, b.moab ? ZHRFuelAir::MOAB_SIZE : 1.0f, out[n]))
			++n;
		++i;
	}
	for (size_t i = 0; i < s_origins.size(); )
	{
		if (seconds(s_now - s_origins[i].frame) > (s_origins[i].truck ? GXTruck::lifeOf(s_origins[i].speed) + 4.0f : s_origins[i].little ? GXNuke::LIFE / s_origins[i].speed + 10.0f : s_origins[i].nuke ? GXNuke::LIFE + 8.0f : ZHRFuelAir::BLAST_LIFE + 4.0f))	// the last smoke of its systems has gone
		{
			s_origins[i] = s_origins.back();
			s_origins.pop_back();
		}
		else
			++i;
	}
	if (s_origins.empty())
		s_owned.clear();
	alive = !s_bombs.empty();
	return n;
}

/// PROBE: on or off while the game runs (the bombs go on)
static bool s_probeOff = false;
bool W3DRemasterBigBlast_ProbeOff() { return s_probeOff; }
void W3DRemasterBigBlast_Probe(int mode) { s_probeOff = mode == 0; }

void W3DRemasterBigBlast_Drawn(bool drawn)
{
	s_drawn = drawn && !s_probeOff;
}

float W3DRemasterBigBlast_Shows(ParticleSystem* sys)
{
	{	// PROBE, never merge: XX_HIDE=name,name hides those particle systems everywhere
		static const char* hide = getenv("XX_HIDE");
		if (hide != nullptr && sys->getTemplate() != nullptr)
		{
			const char* nm = sys->getTemplate()->getName().str();
			const size_t len = strlen(nm);
			for (const char* at = strstr(hide, nm); at != nullptr; at = strstr(at + 1, nm))
				if ((at == hide || at[-1] == ',') && (at[len] == 0 || at[len] == ','))
					return 0.0f;
		}
	}
	const ParticleSystemTemplate* tmpl = s_origins.empty() ? nullptr : sys->getTemplate();
	if (tmpl == nullptr)
		return 1.0f;
	auto part = s_parts.find(tmpl);
	if (part == s_parts.end())
	{
		const char* name = tmpl->getName().str();
		const GXNuke::Part big = GXNuke::partOf(name);
		const GXNuke::SmallPart little = (s_mode & SMALL) ? GXNuke::smallPartOf(name) : GXNuke::SmallPart{ GXNuke::PART_NONE, false };
		int is = big != GXNuke::PART_NONE ? PART_NUKE + (int)big : little.part != GXNuke::PART_NONE ? (little.shared ? PART_SHARED : PART_SMALL) + (int)little.part : ZHRFuelAir::partOf(name);
		const GXTruck::TruckPart truck = (s_mode & TRUCKS) ? GXTruck::partOf(name) : GXTruck::TruckPart{ GXTruck::PART_NONE, false };
		if (is == ZHRFuelAir::PART_NONE && truck.part != GXTruck::PART_NONE)
			is = (truck.rides ? PART_TRUCK_RIDES : truck.shared ? PART_TRUCK_SHARED : PART_TRUCK) + (int)truck.part;
		part = s_parts.emplace(tmpl, is).first;
	}
	if (part->second == ZHRFuelAir::PART_NONE)
		return 1.0f;
	const UnsignedInt id = (UnsignedInt)sys->getSystemID(), born = sys->getStartFrame();
	auto own = s_owned.find(id);
	if (own == s_owned.end() || own->second.start != born)
	{
		// one that rides on another system's particle does not know its own place: its particles do
		Coord3D pos;
		sys->getPosition(&pos);
		const bool rides = part->second >= PART_TRUCK_RIDES;
		Particle* first = (part->second != ZHRFuelAir::PART_OPENING && part->second < PART_NUKE) || rides ? sys->getFirstParticle() : nullptr;
		if (first != nullptr)
			pos = *first->getPosition();
		else if (rides)
			return 1.0f;	// (nothing of it to see yet: ask again when it has a particle)
		Owned o = { born, originAt(pos, part->second, born) };
		if (o.origin == 0 && part->second > PART_SMALL && ZHRFuelAir::partOf(tmpl->getName().str()) == ZHRFuelAir::PART_OPENING)
			o.origin = originAt(pos, ZHRFuelAir::PART_OPENING, born);	// (a fuel air bomb opens with a Nuke Cannon's blast wave)
		if (o.origin == 0 && (s_mode & TRUCKS) && part->second > PART_SMALL && part->second < PART_TRUCK)	// (a smaller nuke's list has the truck's puff too)
		{
			const GXTruck::TruckPart truck = GXTruck::partOf(tmpl->getName().str());
			if (truck.part != GXTruck::PART_NONE)
				o.origin = truckAt(pos, truck, born);
		}
		own = s_owned.insert_or_assign(id, o).first;
	}
	if (own->second.origin == 0 || !s_drawn)
		return 1.0f;
	for (const Origin& o : s_origins)
		if (o.id == own->second.origin && o.bare)
			return 1.0f;
	if (part->second == ZHRFuelAir::PART_GAS)
		for (const Origin& o : s_origins)
			if (o.id == own->second.origin)
				return ZHRFuelAir::gasLeft(o.lit < 0.0f ? -1.0f : seconds(s_now - o.lit));
	if (part->second >= PART_TRUCK && part->second % 100 == (int)GXTruck::PART_FLARE)
	{
		for (const Origin& o : s_origins)
			if (o.id == own->second.origin)
				return GXTruck::flareLeft(seconds(s_now - o.frame));
		return 0.0f;
	}
	const bool nukes = part->second > PART_NUKE && part->second < PART_TRUCK, flash = nukes && part->second % 100 == (int)GXNuke::PART_FLASH;
	if (flash || (nukes && part->second % 100 == (int)GXNuke::PART_HAZE))	// (the haze outlives the smoke)
	{
		for (const Origin& o : s_origins)
			if (o.id == own->second.origin)
				return flash ? GXNuke::flashLeft(seconds(s_now - o.frame) * o.speed) : o.little ? GXNuke::smallHazeLeft(seconds(s_now - o.frame) * o.speed) : GXNuke::hazeLeft(seconds(s_now - o.frame));
		return flash ? 0.0f : 1.0f;
	}
	return 0.0f;
}
