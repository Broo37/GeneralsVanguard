// GeneralsX: the build tabs over the commands (buildings, soldiers, vehicles, aircraft): build from anywhere without selecting
// the factory or the builder. Here is what needs no engine: the grid of pictures, which factory gets the next order and which
// builder goes. Pure, tested stand-alone (ci/gxhudlist7_test.cpp). Drawn by GXBuildTabs.inl. The idea is Zero Hour Reforged's
// (olcayseygan, GPL-3.0).

#pragma once

namespace GXBuildTabs
{

enum Tab { BUILDINGS, SOLDIERS, VEHICLES, AIR, TABS, NONE = -1 };

struct Spot { int x, y, w, h; };	///< w 0 = no room

/// The ears: `count` of them on the row's top edge, from its left side.
inline Spot ear( int i, int rowX, int rowY, int w, int h, int gap )
{
	const Spot s = { rowX + i * ( w + gap ), rowY - h, w, h };
	return s;
}

/// The page of pictures between the buttons on the left (their right edge `from`) and the command window's right side, from the
/// height of the first of them down to the window's foot.
inline Spot page( const Spot &command, int from, int keyY, int pad )
{
	Spot p = { from + pad, keyY - pad, 0, 0 };
	const int right = command.x + command.w - pad, foot = command.y + command.h - 1;
	if (command.w > 0 && right > p.x && foot > p.y)
	{
		p.w = right - p.x;
		p.h = foot - p.y;
	}
	return p;
}

enum { MIN_ROWS = 2, MAX_ROWS = 3 };	///< with two rows the pictures are as large as the bar's own; past three a name cannot be read

struct Grid { int cols, rows, w, h, gap; };

/// The largest pictures (5 to 4, as the game's) that all fit; more than fit in the most rows: they go on several leaves.
inline Grid grid( int count, int roomW, int roomH, int gap )
{
	Grid g = { 0, 0, 0, 0, gap };
	for (int rows = MIN_ROWS; rows <= MAX_ROWS; ++rows)
	{
		const int h = ( roomH - ( rows - 1 ) * gap ) / rows, w = h * 5 / 4;
		if (w <= 0 || roomW < w)
			continue;
		g.rows = rows;
		g.h = h;
		g.w = w;
		g.cols = ( roomW + gap ) / ( w + gap );
		if (g.cols * rows >= count)
			break;
	}
	return g;
}
inline int leaves( const Grid &g, int count )
{
	const int places = g.cols * g.rows;
	return places <= 0 || count <= places ? 1 : ( count + places - 1 ) / places;
}
/// The leaf `by` further on, round at both ends.
inline int turned( int leaf, int by, int count ) { return count <= 1 ? 0 : ( ( leaf + by ) % count + count ) % count; }
inline Spot cell( const Grid &g, int i, int x, int y )
{
	const Spot s = { x + ( i % g.cols ) * ( g.w + g.gap ), y + ( i / g.cols ) * ( g.h + g.gap ), g.w, g.h };
	return s;
}

/// A factory: when its line is done (frames), and how many more orders fit in it.
struct Maker { long long left; int room; };

/// The one that would have the next unit out first; -1 = no room anywhere. Equal lines: the first of them.
inline int soonest( const Maker *m, int count )
{
	int best = -1;
	for (int i = 0; i < count; ++i)
		if (m[i].room > 0 && ( best < 0 || m[i].left < m[best].left ))
			best = i;
	return best;
}

/// Shares `orders` of a unit that takes `frames` among the factories, one after the other to the shortest line; orders[i] goes up.
/// Returns how many found a place.
inline int share( Maker *m, int *given, int count, int orders, int frames )
{
	int placed = 0;
	for (; placed < orders; ++placed)
	{
		const int i = soonest( m, count );
		if (i < 0)
			break;
		++given[i];
		--m[i].room;
		m[i].left += frames > 0 ? frames : 0;
	}
	return placed;
}

/// How many of `wanted` the money pays for (a free unit: all).
inline int paid( int wanted, long long money, int cost )
{
	if (cost <= 0)
		return wanted;
	const long long most = money / cost;
	return most < wanted ? (int)most : wanted;
}

enum Work { FREE, OTHER, BUILDING };	///< a builder: no order / on something else (repairs, supplies, a walk) / putting something up
struct Hand { int work; float far2; };

/// The builder that goes: one without an order first, then the nearest. One that is putting something up only when `queued` (it
/// takes the new site after the one it is on). -1 = none.
inline int hand( const Hand *h, int count, bool queued )
{
	int best = -1;
	for (int i = 0; i < count; ++i)
	{
		if (h[i].work == BUILDING && !queued)
			continue;
		if (best < 0 || h[i].work < h[best].work || ( h[i].work == h[best].work && h[i].far2 < h[best].far2 ))
			best = i;
	}
	return best;
}

}	// namespace GXBuildTabs
