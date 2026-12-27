// GeneralsX: the General's powers on the right edge as a block of three a row, standing on the General's button and growing
// up from the corner, in place of one tall column. Places only: pure, no engine types, tested stand-alone
// (ci/gxhudlist5_test.cpp). Used by ControlBar.cpp, which owns the buttons; the player HUD says where the block stands.
// The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).

#pragma once

namespace GXPowersGrid
{

enum { COLUMNS = 3, MOST_COLUMNS = 6 };

struct Grid { int cols, rows, w, h, cellW, cellH, gap; };

/// The block for `count` buttons. Wider than three only when the rows would not fit in `room`.
inline Grid grid( int count, int cellW, int cellH, int gap, int room )
{
	Grid g = { COLUMNS, 0, 0, 0, cellW, cellH, gap };
	const int n = count < 0 ? 0 : count;
	for (;; ++g.cols)
	{
		g.rows = ( n + g.cols - 1 ) / g.cols;
		g.h = g.rows > 0 ? g.rows * ( cellH + gap ) - gap : 0;
		if (g.h <= room || g.cols >= MOST_COLUMNS)
			break;
	}
	const int across = n < g.cols ? n : g.cols;
	g.w = across > 0 ? across * ( cellW + gap ) - gap : 0;
	return g;
}

/// The place of button `i` of `count`, when rank[] tells which came first: a new power goes on at the end, so the ones that
/// are there stay where the hand knows them. Two of the same rank keep their own order.
inline int place( const int *rank, int count, int i )
{
	int p = 0;
	for (int k = 0; k < count; ++k)
		if (rank[k] < rank[i] || ( rank[k] == rank[i] && k < i ))
			++p;
	return p;
}

/// Where place `i` is inside the block: 0 in the corner at the bottom right, then to the left, then the next row up.
inline int cellX( const Grid &g, int i ) { return g.w - g.cellW - ( i % g.cols ) * ( g.cellW + g.gap ); }
inline int cellY( const Grid &g, int i ) { return g.h - g.cellH - ( i / g.cols ) * ( g.cellH + g.gap ); }

}

/// ControlBar.cpp: the player HUD's word for the powers. bottom = the block stands on this line, top = as high as it may go.
void GXPowersGridAt( bool on, int bottom, int top );
