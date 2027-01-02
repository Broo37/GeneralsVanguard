// GXSendNearest.h
// GeneralsX @feature Two keys for the selected units: the soldiers take the buildings near them (Ctrl+D), the hurt ones go to
// the nearest place that can fix them (Ctrl+T). The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0), written anew.
//
// Here are the rules (pure, tests/gx/send_nearest_test.cpp); GXSendNearestKeys.h gathers the units and sends the orders.
// GXHud.ini: `FillBuildings = 0` and `FixHurtUnits = 0` switch the keys off.

#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace GXSendNearest
{

const float HOUSE_REACH = 600.0f;		///< how far a soldier looks for a building (about a screen)
const float HOUSE_CROWD = 25.0f;		///< each man already in or on his way makes a building this much "farther": they spread out
const float REPAIR_CROWD = 150.0f;	///< the same for a place that repairs: one tank at a time, so a second one near is worth the drive
const float HURT = 0.9f;						///< below this share of its health a unit counts as hurt

struct Unit
{
	float x, y;
};

struct Place
{
	float x, y;
	int room;					///< how many more it takes, -1 = no limit
	int waiting;			///< how many are there or on their way already
};

/// For each unit the index of its place, or -1. The cheapest pair goes first, then everything is weighed again, so the nearest
/// unit gets the near place. `reach` <= 0 is no limit. `fits( unit, place )` says whether the place takes that unit.
template <typename Fits>
inline std::vector<int> assign( const std::vector<Unit> &units, std::vector<Place> places, float reach, float crowd, Fits fits )
{
	std::vector<int> goes( units.size(), -1 );
	std::vector<float> away( units.size() * places.size(), -1.0f );		// -1 = never
	for (size_t u = 0; u < units.size(); ++u)
		for (size_t p = 0; p < places.size(); ++p)
		{
			const float dx = units[u].x - places[p].x, dy = units[u].y - places[p].y;
			const float d = std::sqrt( dx * dx + dy * dy );
			if ((reach <= 0.0f || d <= reach) && places[p].room != 0 && fits( u, p ))
				away[u * places.size() + p] = d;
		}
	for (;;)
	{
		float best = 0.0f;
		int unit = -1, place = -1;
		for (size_t u = 0; u < units.size(); ++u)
			for (size_t p = 0; goes[u] < 0 && p < places.size(); ++p)
			{
				const float d = away[u * places.size() + p];
				if (d < 0.0f || places[p].room == 0)
					continue;
				const float cost = d + crowd * (float)places[p].waiting;
				if (unit < 0 || cost < best)
				{
					best = cost;
					unit = (int)u;
					place = (int)p;
				}
			}
		if (unit < 0)
			return goes;
		goes[(size_t)unit] = place;
		++places[(size_t)place].waiting;
		if (places[(size_t)place].room > 0)
			--places[(size_t)place].room;
	}
}

/// Which of the units go to be fixed: the hurt ones. Only scratched ones selected: those.
inline std::vector<bool> hurt( const std::vector<float> &health )
{
	bool any = false;
	for (float h : health)
		any = any || h < HURT;
	std::vector<bool> go;
	for (float h : health)
		go.push_back( h < ( any ? HURT : 1.0f ) );
	return go;
}

}	// namespace GXSendNearest
