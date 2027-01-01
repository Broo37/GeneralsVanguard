// GXRebuildLost.h
// GeneralsX @feature Rebuild what I lost. A building of the player's that the enemy destroys leaves a see-through blue one on its
// spot, with its price. Ctrl+R sends the free builders to put them all back, same spot and same facing, at the usual price and
// time; Ctrl+R again stops. A right click on a price tag forgets that building. Offline games only. The list is the interface's:
// it sends the orders the player's own clicks send, and it is not in a save.
// Here are the rules (pure, tests/gx/rebuild_lost_test.cpp); the rest is GXRebuildLost.inl (InGameUI.cpp, in GXSpectatorHud.inl).
// `RebuildLost = 1` in GXHud.ini, 0 = off.

#pragma once

class Object;

namespace GXRebuildLost
{

/// What goes first: power when it is short (the defences need it), then what makes builders, then defences.
enum Rank { R_POWER, R_BUILDERS, R_DEFENCE, R_REST };

constexpr int rankOf( bool makesPower, bool powerIsLow, bool makesBuilders, bool defence )
{
	return makesPower && powerIsLow ? R_POWER : makesBuilders ? R_BUILDERS : defence ? R_DEFENCE : R_REST;
}

/// One building on the list.
struct Want
{
	int rank;
	unsigned serial;		///< counts up with every loss
	int cost;
	bool can;						///< the player may build it now (what it needs stands)
	bool danger;				///< enemies near, or lost a moment ago
	bool taken;					///< a builder is on its way
};

/// The order they are built in: line[0] is the next one. Returns how many are in it.
inline int lineUp( const Want *w, int count, int *line )
{
	int n = 0;
	for (int i = 0; i < count; ++i)
	{
		if (!w[i].can || w[i].danger || w[i].taken)
			continue;
		int at = n++;
		for (; at > 0; --at)
		{
			const Want &before = w[line[at - 1]];
			if (before.rank < w[i].rank || ( before.rank == w[i].rank && before.serial < w[i].serial ))
				break;
			line[at] = line[at - 1];
		}
		line[at] = i;
	}
	return n;
}

/// `promised` is the price of those a builder walks to: it is paid when the site is put down.
constexpr bool pays( long long money, long long promised, int cost ) { return cost <= 0 || money - promised >= cost; }

/// How long a spot is left alone after the building on it was lost for the `again`th time since the list knows it.
constexpr int restSeconds( int again ) { return again <= 0 ? 8 : again >= 4 ? 120 : 30 * again; }

inline bool sameSpot( float ax, float ay, float bx, float by, float within )
{
	const float dx = ax - bx, dy = ay - by;
	return dx * dx + dy * dy < within * within;
}

/// A builder that stands idle goes. One that gathers supplies goes only while nobody else is at work for the list.
constexpr bool mayGo( bool idle, bool gathers, bool somebodyWorks ) { return idle || ( gathers && !somebodyWorks ); }

/// The nearest free builder is `freeAway` from the spot, the nearest one that is building `busyAway` (below 0 = none). TRUE = do
/// not call the free one across the map: the near one does this next.
constexpr bool betterWait( float freeAway, float busyAway ) { return freeAway > 800.0f && busyAway >= 0.0f && busyAway * 2.0f < freeAway; }

}	// namespace GXRebuildLost

extern void gxRebuildDied( const Object *obj );		///< Object::onDie: something died
extern const char *gxRebuildKey();								///< Ctrl+R; says what it did (for the key trace)
extern const char *gxRebuildKeyText();						///< MetaEvent.cpp: "Ctrl+R", empty = no key
