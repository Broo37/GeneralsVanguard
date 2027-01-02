// GXRowBuild.h
// GeneralsX: a row of base defences in one drag: Shift + press + drag puts a picture at each spot, letting go orders them all,
// the wheel sets the gap. An idea of Zero Hour Reforged (olcayseygan, GPL-3.0), written anew.
//
// Here are the rules (pure, tests/gx/row_build_test.cpp); GXRowBuild.inl (in InGameUI.cpp) asks the game and draws the
// pictures, PlaceEventTranslator.cpp sends the orders.

#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace GXRowBuild
{
	const int MOST = 12;								///< in one row
	const float GAP_STEP = 10.0f;				///< one notch of the wheel: a pathfinding cell
	const float GAP_START = 20.0f;			///< soldiers get through; a tank wants a notch or two more
	const float GAP_MOST = 200.0f;
	const float SLACK = 0.5f;						///< the game's overlap test counts edges that touch

	/// The wheel: away from the hand = wider.
	inline float gapTurned( float gap, int notches )
	{
		return std::min( std::max( gap + GAP_STEP * (float)notches, 0.0f ), GAP_MOST );
	}

	/// From one spot to the next: two boxes that face `facing` in a row that runs along `row` stand `gap` apart. `halfX` is the
	/// box's reach to the front, `halfY` to the side. Boxes clear each other as soon as they do on one of their own axes.
	inline float step( float halfX, float halfY, float facing, float row, float gap )
	{
		const float along = std::fabs( std::cos( row - facing ) ), across = std::fabs( std::sin( row - facing ) );
		const float front = along > 0.001f ? 2.0f * halfX / along : 1.0e9f;
		const float side = across > 0.001f ? 2.0f * halfY / across : 1.0e9f;
		return std::max( std::min( front, side ), 1.0f ) + gap + SLACK;
	}

	/// How many stand between the press and the mouse: the last one is the one nearest to the mouse.
	inline int count( float length, float step )
	{
		return step <= 0.0f ? 1 : std::min( (int)std::min( length / step + 0.5f, (float)MOST ), MOST - 1 ) + 1;
	}

	/// The turn from `b` to `a`, -pi to pi.
	inline float turn( float a, float b )
	{
		return std::remainder( a - b, 6.28318531f );
	}

	/// A row that starts flush beside a building and runs nearly along or square to its edge runs exactly so.
	inline float aligned( float row, float edge )
	{
		const float off = std::remainder( row - edge, 1.57079633f );
		return std::fabs( off ) <= 0.25f ? row - off : row;
	}

	/// Square to the row, on the side that looks away from the base; (awayX, awayY) goes from the base to the row. A row that
	/// runs straight at the base has no such side: then the side nearer to `before`, the facing the building had.
	inline float facing( float row, float awayX, float awayY, float before )
	{
		const float left = row + 1.57079633f, right = row - 1.57079633f;
		const float away = std::sqrt( awayX * awayX + awayY * awayY );
		const float dot = std::cos( left ) * awayX + std::sin( left ) * awayY;
		if( std::fabs( dot ) <= 0.1f * away )
			return std::fabs( turn( left, before ) ) <= std::fabs( turn( right, before ) ) ? left : right;
		return dot > 0.0f ? left : right;
	}

	/// What the money pays for, and what a limit on this kind leaves (`most` 0 = no limit).
	inline int allowed( unsigned money, int cost, unsigned most, int standing )
	{
		int n = cost > 0 ? (int)std::min( money / (unsigned)cost, (unsigned)MOST ) : MOST;
		if( most != 0 )
			n = std::min( n, std::max( (int)most - standing, 0 ) );
		return n;
	}

	/// Which spots are ordered, in the row's order: a blocked one costs nothing, the rest go until `allowed` is used up.
	inline std::vector<bool> ordered( const std::vector<bool> &legal, int allowed )
	{
		std::vector<bool> out( legal.size(), false );
		for( size_t i = 0; i < legal.size(); ++i )
			if( legal[i] && allowed > 0 )
			{
				out[i] = true;
				--allowed;
			}
		return out;
	}
}
