// GeneralsX: the unit box while units of several kinds are selected: one picture a kind, with its count. How many rows and
// columns, and where each one stands: pure, no engine types, tested stand-alone (ci/gxhudlist4_test.cpp). Drawn by
// GXHudPicks.inl. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).

#pragma once

namespace GXPickTypes
{

enum { MOST = 9 };			///< pictures in the box; with more kinds the last place tells how many are left

struct Grid { int cols, rows; };

inline Grid grid( int kinds )
{
	Grid g = { 1, 1 };
	if (kinds > 6)
		g.cols = g.rows = 3;
	else if (kinds > 4)
	{
		g.cols = 3;
		g.rows = 2;
	}
	else if (kinds > 2)
		g.cols = g.rows = 2;
	else if (kinds > 1)
		g.cols = 2;
	return g;
}

struct Place { int x, y, w, h; };

/// The place of picture `i`. The box is filled to its last pixel, with `gap` between two.
inline Place place( const Grid &g, int i, int x, int y, int w, int h, int gap )
{
	const int col = i % g.cols, row = i / g.cols;
	const int x0 = x + ( w + gap ) * col / g.cols, x1 = x + ( w + gap ) * ( col + 1 ) / g.cols - gap;
	const int y0 = y + ( h + gap ) * row / g.rows, y1 = y + ( h + gap ) * ( row + 1 ) / g.rows - gap;
	const Place p = { x0, y0, x1 - x0, y1 - y0 };
	return p;
}

/// Pictures drawn for `kinds`: all of them, or MOST - 1 and a "+N".
inline int shown( int kinds ) { return kinds <= MOST ? kinds : MOST - 1; }

/// Does this unit leave the selection? A plain click keeps only the clicked kind, with Shift that kind goes.
inline bool leaves( bool sameKind, bool shift ) { return sameKind == shift; }

}
