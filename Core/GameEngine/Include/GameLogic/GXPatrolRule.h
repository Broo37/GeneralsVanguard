/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 GeneralsX contributors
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

// GeneralsX: patrol routes: a waypoint route (Alt + clicks) that is closed by a click on its first point again, and which
// the units then walk round and round until they get another order.
//
// The idea follows Zero Hour Reforged (olcayseygan, GPL-3.0). The code is our own.
//
// A closed route is kept in the unit's ordinary list of points, turned so that the point it is heading for is the first
// one, with that same point once more at the end. That end is what tells a patrol from any other list, so a save needs
// nothing new. Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace GXPatrolRule
{

/// How near the first point a click has to land: about the size of its marker.
const float CLOSE_ENOUGH = 50.0f;

template <class Point> bool isNear( const Point &a, const Point &b )
{
	const float dx = a.x - b.x, dy = a.y - b.y;
	return dx * dx + dy * dy <= CLOSE_ENOUGH * CLOSE_ENOUGH;
}

template <class Point> bool same( const Point &a, const Point &b )
{
	return a.x == b.x && a.y == b.y && a.z == b.z;
}

/// Does the route lead anywhere, so that it can be walked round?
template <class Point> bool canClose( const std::vector<Point> &route )
{
	for (size_t i = 1; i < route.size(); ++i)
		if (!isNear( route[i], route[0] ))
			return true;
	return false;
}

template <class Point> bool closes( const std::vector<Point> &route, const Point &click )
{
	return canClose( route ) && isNear( route[0], click );
}

/// next = the point of the route that the unit is heading for.
template <class Point> std::vector<Point> makeRing( const std::vector<Point> &route, int next )
{
	std::vector<Point> ring;
	const size_t count = route.size();
	const size_t first = next > 0 && (size_t)next < count ? (size_t)next : 0;
	for (size_t i = 0; i < count; ++i)
	{
		const Point &point = route[( first + i ) % count];
		if (ring.empty() || !same( ring.back(), point ))
			ring.push_back( point );
	}
	while (ring.size() > 1 && same( ring.back(), ring.front() ))
		ring.pop_back();
	if (!ring.empty())
		ring.push_back( Point( ring.front() ) );
	return ring;
}

template <class Point> bool isRing( const std::vector<Point> &path )
{
	return path.size() >= 3 && same( path.front(), path.back() );
}

/// The point is reached: head for the one after it.
template <class Point> void advance( std::vector<Point> &ring )
{
	ring.pop_back();
	std::rotate( ring.begin(), ring.begin() + 1, ring.end() );
	ring.push_back( Point( ring.front() ) );
}

} // namespace GXPatrolRule
