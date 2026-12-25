// GXLoadUp.h
// GeneralsX: the load-up key: who gets into which transport. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).
//
// Pure (no engine types): ci/gxloadup_test.cpp compiles it alone. GXLoadUpKey.h gathers the units and sends the orders.

#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace GXLoadUp
{

const float WALK_REACH = 600.0f;		///< how far a soldier looks for a transport that was not selected (about a screen)
const float DRIVE_REACH = 100.0f;		///< a selected transport this near to its farthest rider stays where it is

struct Rider
{
	float x, y;
	int seats;				///< how many seats this one takes
};

struct Car
{
	float x, y;
	int free;					///< seats left
};

struct Spot
{
	float x, y;
	bool go;					///< false = stay
};

inline float distanceSquared( float ax, float ay, float bx, float by )
{
	return ( ax - bx ) * ( ax - bx ) + ( ay - by ) * ( ay - by );
}

/// For each rider the index of its car, or -1. The nearest pair is seated first, so nobody walks past a free seat to
/// give it to someone farther away. `reach` <= 0 is no limit. `fits( rider, car )` says whether that car takes that unit.
template <typename Fits>
inline std::vector<int> assign( const std::vector<Rider> &riders, std::vector<Car> cars, float reach, Fits fits )
{
	struct Pair { float d; size_t rider, car; };
	std::vector<Pair> pairs;
	for (size_t r = 0; r < riders.size(); ++r)
		for (size_t c = 0; c < cars.size(); ++c)
		{
			const float d = distanceSquared( riders[r].x, riders[r].y, cars[c].x, cars[c].y );
			if (riders[r].seats > 0 && cars[c].free >= riders[r].seats && (reach <= 0.0f || d <= reach * reach) && fits( r, c ))
				pairs.push_back( Pair{ d, r, c } );
		}
	std::stable_sort( pairs.begin(), pairs.end(), []( const Pair &a, const Pair &b ) { return a.d < b.d; } );
	std::vector<int> seat( riders.size(), -1 );
	for (const Pair &p : pairs)
	{
		if (seat[p.rider] >= 0 || cars[p.car].free < riders[p.rider].seats)
			continue;
		seat[p.rider] = (int)p.car;
		cars[p.car].free -= riders[p.rider].seats;
	}
	return seat;
}

/// Where a car goes to meet its riders: the middle of them, unless every one of them is near already.
inline Spot meet( const std::vector<Rider> &riders, const std::vector<int> &seat, int car, const Car &at )
{
	float x = 0.0f, y = 0.0f, farthest = 0.0f;
	int count = 0;
	for (size_t r = 0; r < riders.size() && r < seat.size(); ++r)
	{
		if (seat[r] != car)
			continue;
		x += riders[r].x;
		y += riders[r].y;
		farthest = (std::max)( farthest, distanceSquared( riders[r].x, riders[r].y, at.x, at.y ) );
		++count;
	}
	if (count == 0 || farthest <= DRIVE_REACH * DRIVE_REACH)
		return Spot{ at.x, at.y, false };
	return Spot{ x / (float)count, y / (float)count, true };
}

}	// namespace GXLoadUp
