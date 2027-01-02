// GXNeutralReturnRule.h
// GeneralsX: a destroyed neutral building (GXNeutralRule.h) can come back: a builder puts it up again, or it stands again by
// itself after a while. These are the rules (pure, tests/gx/neutral_return_test.cpp); GXNeutralReturn.inl asks the game.

#pragma once

#include <cmath>

namespace GXNeutralReturnRule
{
	/// GXHud.ini "NeutralReturn"
	enum Mode
	{
		OFF = 0,
		BUILDER = 1,				///< a builder can put it up again
		TECH_ALONE = 2,			///< and tech buildings come back by themselves
		ALL_ALONE = 3				///< and so does every neutral building
	};

	const int RETURN_SECONDS = 300;				///< after the fall, by itself
	const int RETRY_SECONDS = 3;					///< something stood there
	const int OFFER_SECONDS = 4;					///< the old one has fallen down first
	const float SAME_SPOT = 1.0f;					///< world units

	inline int mode( int v ) { return v < OFF ? OFF : v > ALL_ALONE ? ALL_ALONE : v; }
	inline int price( bool tech ) { return tech ? 1500 : 500; }
	inline int buildFrames( bool tech, int perSecond ) { return ( tech ? 30 : 15 ) * perSecond; }

	/// How solid a site looks, from `percent` built: these models have no scaffold, so it starts see-through like the picture at
	/// the mouse when you place a building, and only the finished one is solid.
	inline float siteOpacity( float percent )
	{
		return percent >= 100.0f ? 1.0f : 0.3f + 0.55f * ( percent > 0.0f ? percent : 0.0f ) / 100.0f;
	}

	/// `named`: the map's scripts know it by name; what they think of it must stay true.
	inline bool comesAlone( int mode, bool tech, bool named )
	{
		return !named && ( mode == ALL_ALONE || ( mode == TECH_ALONE && tech ) );
	}

	/// Frames since `then`, also when the counter is at its start.
	inline bool passed( unsigned now, unsigned then, int seconds, int perSecond )
	{
		return now >= then && now - then >= (unsigned)( seconds * perSecond );
	}

	/// Something on the spot.
	struct There
	{
		bool nothing = false;		///< dead, a ruin, a mine, a bush, a crate, in the air: as if it was not there
		bool fixed = false;			///< a building or another thing that cannot move
		bool before = false;		///< it stood there when the old one still did: a neighbour on a narrow street
		bool enemy = false;			///< of the one who builds
	};
	inline bool newBuilding( const There &t ) { return !t.nothing && t.fixed && !t.before; }
	/// Nobody asks a unit to step aside for a building that comes back by itself.
	inline bool blocksReturn( const There &t ) { return !t.nothing && ( !t.fixed || !t.before ); }
	/// A builder's own, allied and neutral units are sent away, as for every building.
	inline bool blocksBuilder( const There &t ) { return newBuilding( t ) || ( !t.nothing && !t.fixed && t.enemy ); }

	inline bool sameSpot( float ax, float ay, float bx, float by )
	{
		return std::fabs( ax - bx ) <= SAME_SPOT && std::fabs( ay - by ) <= SAME_SPOT;
	}

	/// Is a point, `dx` `dy` from the middle, in the footprint turned by `angle`? `minor` <= 0: it is round.
	inline bool inside( float dx, float dy, float angle, float major, float minor )
	{
		if( minor <= 0.0f )
			return dx * dx + dy * dy <= major * major;
		const float c = std::cos( angle ), s = std::sin( angle );
		return std::fabs( dx * c + dy * s ) <= major && std::fabs( dy * c - dx * s ) <= minor;
	}
}
