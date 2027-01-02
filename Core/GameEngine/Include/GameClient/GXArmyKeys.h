// GXArmyKeys.h
// GeneralsX @feature Three keys for the army (MetaEvent.cpp, CommandButtonHotKeys.ini names them):
//
//   Ctrl+A  GXIdleArmyKey  selects the next group of fighting units that stand about without an order, and looks at it
//   Ctrl+W  GXPickHurtKey  keeps only the damaged units of the selection
//   Ctrl+X  GXStanceKey    the selected units' stance: free fire, stand ground, hold fire, and round again
//
//   GXHud.ini  IdleArmyKey = 1, PickHurtKey = 1, StanceKey = 1     0 = off, that key is nobody's again
//
// The first two only change the selection; the third sends the stance chip's own order (GameLogic/GXStance.h).
// The rules here know no engine: tests/gx/army_keys_test.cpp. The code is GXArmyKeys.inl (InGameUI.cpp).

#pragma once

#include <cstddef>
#include <vector>

namespace GXArmyKeysRule
{

const float LINK = 150.0f;		///< idle units this near each other are one group
const float HURT = 0.75f;			///< below this part of its health a unit is damaged, not only scratched

struct Unit
{
	float x, y;
	bool seen;		///< the key has been at it in this round
};

typedef std::vector<size_t> Group;		///< places in the list of units

/// The groups: everyone within LINK of another one of the group belongs to it.
inline std::vector<Group> groups( const std::vector<Unit> &units )
{
	std::vector<Group> all;
	std::vector<bool> taken( units.size(), false );
	for (size_t first = 0; first < units.size(); ++first)
	{
		if (taken[first])
			continue;
		taken[first] = true;
		Group g( 1, first );
		for (size_t at = 0; at < g.size(); ++at)
		{
			const Unit from = units[g[at]];
			for (size_t i = 0; i < units.size(); ++i)
			{
				const float dx = units[i].x - from.x, dy = units[i].y - from.y;
				if (!taken[i] && dx * dx + dy * dy <= LINK * LINK)
				{
					taken[i] = true;
					g.push_back( i );
				}
			}
		}
		all.push_back( g );
	}
	return all;
}

/// Has the key been at this group? Half of it is enough: one newcomer does not bring the whole group back.
inline bool seen( const Group &g, const std::vector<Unit> &units )
{
	size_t n = 0;
	for (size_t i = 0; i < g.size(); ++i)
		n += units[g[i]].seen ? 1 : 0;
	return n * 2 >= g.size();
}

/// The next group: the biggest one the key has not been at. All seen: the biggest, and `again` is set. -1 = no group.
inline int next( const std::vector<Group> &all, const std::vector<Unit> &units, bool *again )
{
	int fresh = -1, any = -1;
	for (size_t i = 0; i < all.size(); ++i)
	{
		if (any < 0 || all[i].size() > all[(size_t)any].size())
			any = (int)i;
		if (!seen( all[i], units ) && (fresh < 0 || all[i].size() > all[(size_t)fresh].size()))
			fresh = (int)i;
	}
	*again = fresh < 0 && any >= 0;
	return fresh >= 0 ? fresh : any;
}

/// The unit in the middle of a group: the camera goes there, never to an empty spot between two halves.
inline size_t middle( const Group &g, const std::vector<Unit> &units )
{
	float x = 0.0f, y = 0.0f;
	for (size_t i = 0; i < g.size(); ++i)
	{
		x += units[g[i]].x / (float)g.size();
		y += units[g[i]].y / (float)g.size();
	}
	size_t best = g[0];
	float least = -1.0f;
	for (size_t i = 0; i < g.size(); ++i)
	{
		const float dx = units[g[i]].x - x, dy = units[g[i]].y - y, d = dx * dx + dy * dy;
		if (least < 0.0f || d < least)
		{
			least = d;
			best = g[i];
		}
	}
	return best;
}

/// Which units the damage key keeps: the damaged ones. Only scratched ones there: those.
inline std::vector<bool> hurt( const std::vector<float> &health )
{
	bool any = false;
	for (size_t i = 0; i < health.size(); ++i)
		any = any || health[i] < HURT;
	std::vector<bool> keep;
	for (size_t i = 0; i < health.size(); ++i)
		keep.push_back( health[i] < ( any ? HURT : 0.999f ) );
	return keep;
}

/// The stance after the one the chip shows (GXStanceRule: 0 .. stances - 1). A mixed selection starts at the first.
inline int nextStance( int shown, int stances )
{
	return shown < 0 ? 0 : ( shown + 1 ) % stances;
}

}	// namespace GXArmyKeysRule

// Each returns what it did, for the key trace.
extern const char *gxIdleArmy();
extern const char *gxPickHurt();
extern const char *gxNextStance();
extern bool gxIdleArmyOn();			///< the switches, read once a match
extern bool gxPickHurtOn();
extern bool gxNextStanceOn();
extern void gxArmyKeysReset();	///< the match is over
