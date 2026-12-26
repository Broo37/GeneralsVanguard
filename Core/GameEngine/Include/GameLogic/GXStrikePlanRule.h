// GXStrikePlanRule.h
// GeneralsX @feature Strike plan: which targets come first and how the jets share them. The sharing is after PilotAssist by
// Shakbobi (github.com/Shakbobi/PilotAssist, GPL-3.0), SplitStrike.cpp, where the player marks the targets.
// Pure (no engine types): ci/gxstrikeplanrule_test.cpp compiles it alone. GXStrikePlan.h has the rest.

#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace GXStrikePlanRule
{

constexpr int MOST_TARGETS = 40;					///< in one order
constexpr int MOST_SHOTS = 100;						///< a bigger magazine is a gunship's, which circles and makes no pass
constexpr int GUN_SHOTS = 10;							///< a bigger magazine is a gun's
constexpr float GUN_MISSES = 1.5f;				///< as many shots as it takes when all hit; a target that dies sooner ends them
constexpr float LEAST_DAMAGE = 1.0f;			///< not more than this is a weapon that only aims or draws

struct Jet { int ammo; float x, y; };
struct Target { float x, y, health; };
struct Leg { int target, shots; };

typedef std::vector<std::vector<float>> Damage;		///< of one shot, [jet][target], 0 = cannot
typedef std::vector<std::vector<Leg>> Plan;				///< [jet], in the order it flies them

/// A weapon with a magazine that is filled at the base.
inline bool weaponCounts( int clip, bool reloadsAtBase, float damage )
{
	return reloadsAtBase && clip >= 1 && clip <= MOST_SHOTS && damage > LEAST_DAMAGE;
}

/// What to count on from one shot. Missiles and bombs find their target, a gun on a jet misses a part.
inline float counted( float damage, int clip )
{
	return damage > LEAST_DAMAGE ? (clip > GUN_SHOTS ? damage / GUN_MISSES : damage) : 0.0f;
}

/// Shots that bring this health to nothing.
inline int shotsFor( float health, float damage )
{
	if (!(health > 0.0f) || !(damage > 0.0f))
		return 0;
	const float shots = std::ceil( health / damage - 0.001f );
	return shots < 1.0f ? 1 : shots > 9999.0f ? 9999 : (int)shots;
}

/// Lower goes first. `fights`: a vehicle, an aircraft or a building with a weapon.
inline int rank( bool pointedAt, bool shootsAtAircraft, bool fights, bool soldier )
{
	return pointedAt ? 0 : shootsAtAircraft ? 1 : fights ? 2 : soldier ? 3 : 4;
}

struct Found { int rank; float distSqr; unsigned id; };

inline bool before( const Found &a, const Found &b )
{
	if (a.rank != b.rank)
		return a.rank < b.rank;
	return a.distSqr != b.distSqr ? a.distSqr < b.distSqr : a.id < b.id;
}

namespace detail
{

struct State
{
	std::vector<int> left;									///< shots not given away
	std::vector<Jet> at;										///< where each jet is when it starts its next target
	Plan plan;
};

inline float distSqr( const Jet &jet, const Target &target )
{
	const float dx = jet.x - target.x, dy = jet.y - target.y;
	return dx * dx + dy * dy;
}

/// Gives this target its shots, as far as they go.
inline void give( State &s, const std::vector<Target> &targets, const Damage &damage, size_t t )
{
	float health = targets[t].health;
	while (health > 0.0f)
	{
		// alone: the jet with the fewest targets so far, the nearest of those. Nobody: the one that hurts it most gives all it has
		int best = -1;
		bool bestAlone = false;
		float bestDist = 0.0f, bestHurt = 0.0f;
		for (size_t j = 0; j < s.left.size(); ++j)
		{
			const float each = damage[j][t];
			if (s.left[j] <= 0 || !(each > 0.0f))
				continue;
			const bool alone = shotsFor( health, each ) <= s.left[j];
			const float dist = distSqr( s.at[j], targets[t] ), hurt = each * (float)s.left[j];
			bool better = best < 0 || (alone && !bestAlone);
			if (!better && alone == bestAlone)
			{
				const size_t legs = s.plan[j].size(), bestLegs = s.plan[(size_t)best].size();
				if (alone)
					better = legs != bestLegs ? legs < bestLegs : dist < bestDist;
				else
					better = hurt != bestHurt ? hurt > bestHurt : dist < bestDist;
			}
			if (better)
			{
				best = (int)j;
				bestAlone = alone;
				bestDist = dist;
				bestHurt = hurt;
			}
		}
		if (best < 0)
			return;
		const size_t b = (size_t)best;
		const int shots = bestAlone ? shotsFor( health, damage[b][t] ) : s.left[b];
		const Leg leg = { (int)t, shots };
		s.plan[b].push_back( leg );
		s.left[b] -= shots;
		s.at[b].x = targets[t].x;
		s.at[b].y = targets[t].y;
		health = bestAlone ? 0.0f : health - damage[b][t] * (float)shots;
	}
}

}	// namespace detail

/// Shares the targets, the most wanted first. One that the shots left cannot destroy is passed over; what is left in the end
/// goes on those. The first is never passed over.
inline Plan share( const std::vector<Jet> &jets, const std::vector<Target> &targets, const Damage &damage )
{
	detail::State s;
	s.at = jets;
	s.plan.resize( jets.size() );
	for (const Jet &jet : jets)
		s.left.push_back( jet.ammo );

	std::vector<size_t> passedOver;
	for (size_t t = 0; t < targets.size(); ++t)
	{
		float could = 0.0f;
		for (size_t j = 0; j < jets.size(); ++j)
			could += damage[j][t] * (float)s.left[j];
		if (t == 0 || could >= targets[t].health)
			detail::give( s, targets, damage, t );
		else
			passedOver.push_back( t );
	}
	for (const size_t t : passedOver)
		detail::give( s, targets, damage, t );
	return s.plan;
}

}	// namespace GXStrikePlanRule
