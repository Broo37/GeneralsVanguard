// GeneralsX: the superweapon countdowns at the top right as pictures: the player's own first, then allies, then enemies, each
// group under its own heading, six a row, soonest first. Places only: pure, no engine types, tested stand-alone
// (ci/gxhudlist5_test.cpp). Drawn by GXHudPicks.inl. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).

#pragma once

namespace GXWeaponPictures
{

enum { ROW = 6, MOST = 12, GROUPS = 3 };		///< a row, pictures in one group, own / allies / enemies

/// Pictures drawn for `n` countdowns of a group: all of them, or MOST - 1 and a "+N" in the last place.
inline int shown( int n ) { return n <= MOST ? n : MOST - 1; }
/// Places used, the "+N" too.
inline int places( int n ) { return n <= 0 ? 0 : n <= MOST ? n : (int)MOST; }
inline int rows( int n ) { return ( places( n ) + ROW - 1 ) / ROW; }
inline int height( int n, int cellH, int gap ) { return rows( n ) > 0 ? rows( n ) * ( cellH + gap ) - gap : 0; }

/// Left edge of place `i`: read from left to right, every row ending at `right`.
inline int cellX( int n, int i, int right, int cellW, int gap )
{
	const int all = places( n ), row = i / ROW;
	const int inRow = all - row * ROW < ROW ? all - row * ROW : (int)ROW;
	return right + gap - ( inRow - i % ROW ) * ( cellW + gap );
}
inline int cellY( int i, int y, int cellH, int gap ) { return y + ( i / ROW ) * ( cellH + gap ); }

}
