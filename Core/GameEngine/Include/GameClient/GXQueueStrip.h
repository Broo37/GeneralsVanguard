// GeneralsX: the strip over the radar: what the whole base is making, soonest first, one picture for a run of the same thing
// ("x3"), and a tag for what does not fit ("+7"). Order, count and places only: pure, no engine types, tested stand-alone
// (ci/gxhudlist4_test.cpp). Drawn by GXHudPicks.inl. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).

#pragma once

#include <algorithm>
#include <vector>

namespace GXQueueStrip
{

enum { CELLS = 5 };			///< pictures in the row

/// What puts one picture before another.
struct Order
{
	int left;				///< frames until its first one is ready
	bool still;			///< nobody works on it: no power to the building, no builder
	unsigned int at;		///< the building
	int place;				///< its place in that building's queue
	int cell;				///< where the caller keeps the rest
};

/// The moving ones first, the soonest first; ties by building and place, so pictures do not swap back and forth.
inline bool before( const Order &a, const Order &b )
{
	if (a.still != b.still)
		return !a.still;
	if (a.left != b.left)
		return a.left < b.left;
	if (a.at != b.at)
		return a.at < b.at;
	return a.place < b.place;
}

inline void sort( std::vector<Order> &all ) { std::sort( all.begin(), all.end(), before ); }

/// How many things wait behind the row: `runs` are the lengths in drawing order.
inline int hidden( const std::vector<int> &runs )
{
	int n = 0;
	for (size_t i = CELLS; i < runs.size(); ++i)
		n += runs[i];
	return n;
}

struct Strip
{
	int x, y, w, h;							///< the tray
	int cellW, cellH, pad;
	int cellX( int i ) const { return x + pad + i * ( cellW + pad ); }
	int cellY() const { return y + pad; }
};

/// The tray for `count` pictures, standing on `footY` against the radar's left edge; a full row is as wide as the radar.
inline Strip strip( int radarX, int radarW, int footY, int pad, int count )
{
	const int n = count < 0 ? 0 : count > CELLS ? (int)CELLS : count;
	Strip s;
	s.pad = pad;
	s.cellW = ( radarW - pad * ( CELLS + 1 ) ) / CELLS;
	s.cellH = s.cellW * 4 / 5;
	s.x = radarX;
	s.w = n * ( s.cellW + pad ) + pad;
	s.h = s.cellH + 2 * pad;
	s.y = footY - s.h;
	return s;
}

}
