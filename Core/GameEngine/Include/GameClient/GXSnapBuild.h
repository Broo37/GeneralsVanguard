// GXSnapBuild.h
// GeneralsX: a building on the cursor slides flush beside one of the player's own, and off a blocked spot to the nearest one where
// it fits. An idea of Zero Hour Reforged (olcayseygan, GPL-3.0), written anew.
//
// Here are the rules (pure, tests/gx/snap_build_test.cpp); GXSnapBuild.inl (in InGameUI.cpp) asks the game.
//
// How near the game lets two buildings stand (BuildAssistant::isLocationClearOfObjects): their boxes, each grown by its
// FactoryExtraBibWidth, may not touch, and the strip in front of a door (FactoryExitWidth deep, as wide as the building) must
// stay free of the other one. Nothing else is kept free for units.

#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace GXSnapBuild
{
	const float NEAR_BY = 20.0f;				///< a free spot moves this far at most, to stand flush
	const float ROUND = 30.0f;					///< a blocked one this far, and as much as the building's own half width
	const float SLACK = 0.5f;						///< the game's overlap test counts edges that touch
	const int TRIES = 48;								///< spots asked about in one search, at most

	/// A building: x is its front, y its side. `edge`: half its size; `room`: half the room the game keeps for it.
	struct Shape
	{
		float edgeX, edgeY;
		float roomX, roomY;
		float door;					///< how deep the strip in front of its door is, 0 = no door
	};

	struct Standing
	{
		float x, y, angle;
		Shape shape;
	};

	struct Spot
	{
		float x, y, angle;
		float dist;				///< from the mouse
		bool beside;			///< flush beside a building
	};

	enum Answer { FITS, BLOCKED, UNSEEN };

	inline bool nearer( const Spot &a, const Spot &b ) { return a.dist < b.dist; }

	/// The spots flush beside `him` no farther than `reach` from the mouse: on each of his four sides, with the middles or one pair
	/// of edges in line, and the same facing.
	inline void flush( const Standing &him, const Shape &me, float mouseX, float mouseY, float reach, std::vector<Spot> &out )
	{
		const float c = std::cos( him.angle ), s = std::sin( him.angle );
		const Shape &his = him.shape;
		const float front = std::max( his.roomX, his.door > 0.0f ? his.edgeX + his.door : 0.0f ) + me.roomX + SLACK;
		const float back = his.roomX + std::max( me.roomX, me.door > 0.0f ? me.edgeX + me.door : 0.0f ) + SLACK;
		const float side = his.roomY + me.roomY + SLACK;
		for( int line = -1; line <= 1; ++line )
		{
			const float slideX = (float)line * ( his.edgeX - me.edgeX ), slideY = (float)line * ( his.edgeY - me.edgeY );
			const float at[4][2] = { { front, slideY }, { -back, slideY }, { slideX, side }, { slideX, -side } };
			for( int i = 0; i < 4; ++i )
			{
				if( line != 0 && std::fabs( i < 2 ? slideY : slideX ) < 0.5f )
					continue;		// one size: the edges are in line already
				Spot spot;
				spot.x = him.x + c * at[i][0] - s * at[i][1];
				spot.y = him.y + s * at[i][0] + c * at[i][1];
				spot.angle = him.angle;
				spot.beside = true;
				spot.dist = std::hypot( spot.x - mouseX, spot.y - mouseY );
				if( spot.dist <= reach )
					out.push_back( spot );
			}
		}
	}

	/// How far a building may slide off a blocked spot.
	inline float reachOf( const Shape &me )
	{
		return ROUND + std::min( me.edgeX, me.edgeY );
	}

	/// Where the building goes; `mouse` is the spot under the mouse with the facing it has. `ask( spot )` is the game's word on a
	/// spot. TRUE = `out` is another spot than the mouse's. Nothing slides off ground the player cannot see: that would tell.
	template <class Ask>
	bool choose( const std::vector<Standing> &own, const Shape &me, const Spot &mouse, Ask ask, Spot &out )
	{
		const float reach = std::max( reachOf( me ), NEAR_BY );
		std::vector<Spot> spots;
		for( const Standing &him : own )
			flush( him, me, mouse.x, mouse.y, reach, spots );
		std::stable_sort( spots.begin(), spots.end(), nearer );

		int tries = 0;
		const Answer here = ask( mouse );
		if( here == UNSEEN )
			return false;
		size_t next = 0;
		for( ; next < spots.size() && spots[next].dist <= NEAR_BY && tries < TRIES / 4; ++next, ++tries )
			if( ask( spots[next] ) == FITS )
			{
				out = spots[next];
				return true;
			}
		if( here == FITS )
			return false;

		// blocked: the nearest that fits, flush beside a building or on rings round the mouse
		spots.erase( spots.begin(), spots.begin() + next );
		for( int ring = 1; ring <= 5; ++ring )
			for( int i = 0; i < 8; ++i )
			{
				const float r = reach * (float)ring / 5.0f, turn = ( (float)i + ( ring % 2 == 0 ? 0.5f : 0.0f ) ) * 0.78539816f;
				const Spot spot = { mouse.x + r * std::cos( turn ), mouse.y + r * std::sin( turn ), mouse.angle, r, false };
				spots.push_back( spot );
			}
		std::stable_sort( spots.begin(), spots.end(), nearer );
		for( const Spot &spot : spots )
		{
			if( tries++ >= TRIES )
				return false;
			if( ask( spot ) == FITS )
			{
				out = spot;
				return true;
			}
		}
		return false;
	}

	/// The player turns the building that was pressed at `press` (its angle is the facing it had there) to `angle`. Flush as it
	/// stands, its corners would be in the neighbour, so it gives way by the least that fits: straight to one of its four sides,
	/// else across. FALSE = no room near by, `out` is the spot of the press.
	template <class Ask>
	bool turned( const Spot &press, const Shape &me, float angle, Ask ask, Spot &out )
	{
		const int RINGS = 4, HALVES = 4;		// 1 + 4 * 8 + 4 questions, or 1 + 3 * 8 + 4 + 4 * 4: within TRIES
		out = press;
		out.angle = angle;
		out.dist = 0.0f;
		if( ask( out ) == FITS )
			return true;
		Spot spot = out;
		const auto stand = [&]( Spot &where, int i, float dist )		// 0..3 to his sides, 4..7 across
		{
			const float way = press.angle + (float)( i % 4 ) * 1.5707963f + ( i < 4 ? 0.0f : 0.78539816f );
			where.x = press.x + dist * std::cos( way );
			where.y = press.y + dist * std::sin( way );
			where.dist = dist;
		};
		const auto go = [&]( int i, float dist )
		{
			stand( spot, i, dist );
			return ask( spot ) == FITS;
		};
		const float ringWide = reachOf( me ) / (float)RINGS;
		for( int ring = 1; ring <= RINGS; ++ring )
		{
			bool fits[8] = {}, side = false;
			for( int i = 0; i < 4; ++i )
			{
				fits[i] = go( i, ringWide * (float)ring );
				side = side || fits[i];
			}
			for( int i = 4; i < 8 && !side; ++i )
				side = fits[i] = go( i, ringWide * (float)ring );
			if( !side )
				continue;
			out.dist = ringWide * (float)( ring + 1 );
			for( int i = 0; i < 8; ++i )
			{
				if( !fits[i] )
					continue;
				float good = ringWide * (float)ring, bad = good - ringWide;
				for( int half = 0; half < HALVES; ++half )
				{
					const float middle = ( good + bad ) * 0.5f;
					( go( i, middle ) ? good : bad ) = middle;
				}
				if( good < out.dist )
					stand( out, i, good );
			}
			return true;
		}
		return false;
	}
}
