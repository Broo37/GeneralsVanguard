// The flamethrower's jet (W3DRemasterFlameJetMath.h, FlameJet in GXHud.ini): names, frame counts and the shape of the fire.
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterFlameJetMath.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace ZHRJet;

static Shot shotAt( unsigned id, float x )
{
	Shot s = {};
	s.id = id;
	s.at[0] = x;
	s.dir[0] = 1.0f;
	s.step = 10.0f;
	s.gap = (float)SHOT_FRAMES;
	s.bend = 50.0f;
	return s;
}

int main()
{
	// ---- which part of the flamethrower a particle system is
	{
		bool blue = true;
		CHECK( roleOf( "FlameThrowerTrail02", &blue ) == ROLE_JET && !blue );
		CHECK( roleOf( "FlameThrowerTrail02Upgraded", &blue ) == ROLE_JET && blue );
		CHECK( roleOf( "FlamethrowerTarget", &blue ) == ROLE_HIT && !blue );
		CHECK( roleOf( "FlamethrowerTargetUpgraded", &blue ) == ROLE_HIT && blue );
		CHECK( roleOf( "FireWallSegmentSystem", &blue ) == ROLE_WALL && !blue );
		CHECK( roleOf( "FireWallSegmentUpgradedSystem", &blue ) == ROLE_WALL && blue );
		// Chaos's white napalm and toxin flamethrowers keep their own look
		CHECK( roleOf( "FlamethrowerTargetWhite", &blue ) == ROLE_NONE );
		CHECK( roleOf( "FireWallSegmentWhiteUpgradedSystem", &blue ) == ROLE_NONE );
		CHECK( roleOf( "White_FlameThrowerTrail02", &blue ) == ROLE_NONE );
		CHECK( roleOf( "ToxinFlameThrowerTrail02", &blue ) == ROLE_NONE );
		CHECK( roleOf( nullptr, &blue ) == ROLE_NONE );
	}

	// ---- the layers Chaos hangs on the same shots
	{
		CHECK( modLayer( "ALPHA_FlameThrowerTrail01" ) && modLayer( "ALPHA_FlameThrowerSmoke02" ) );
		CHECK( modLayer( "ALPHA_BlackFlameThrowerTrail06" ) && modLayer( "ALPHA_BlackFlameThrowerSmoke01" ) );
		CHECK( !modLayer( "FlameThrowerTrail02" ) && !modLayer( "White_FlameThrowerTrail01" ) && !modLayer( "ALPHA_Other" ) && !modLayer( nullptr ) );
	}

	// ---- the same time at both tick rates
	CHECK( SHOT_FRAMES * 15 == TICKS );
	CHECK( SMOKE_FRAMES > 1.09f * (float)TICKS && SMOKE_FRAMES < 1.11f * (float)TICKS );

	// ---- the fire between two shots
	{
		Puff out[PUFFS_PER_SHOT];
		const Shot ahead = shotAt( 7, 60.0f ), behind = shotAt( 8, 30.0f ), away = shotAt( 9, -900.0f );
		const int n = jetPuffs( ahead, &behind, false, out );
		CHECK( n > 0 && n <= PUFFS_PER_SHOT );
		for( int i = 0; i < n; ++i )
			CHECK( out[i].pos[0] > 15.0f && out[i].pos[0] < 75.0f && out[i].size > 0.0f && out[i].cell < 64 );
		CHECK( jetPuffs( ahead, &away, false, out ) == 0 );	// the barrel swung round: no fire across
		for( unsigned id = 0; id < 500; ++id )	// never more than its room
			CHECK( jetPuffs( shotAt( id, (float)( id % 200 ) ), nullptr, ( id & 1 ) != 0, out ) <= PUFFS_PER_SHOT );
	}

	// ---- smoke only after a hit, and not for ever
	{
		Puff p;
		Shot s = shotAt( 4, 60.0f );
		s.end[0] = 60.0f;
		CHECK( !smokePuff( s, 0.4f * SMOKE_FRAMES, false, p ) );
		s.hit = true;
		CHECK( smokePuff( s, 0.4f * SMOKE_FRAMES, false, p ) );
		CHECK( !smokePuff( s, SMOKE_FRAMES, false, p ) );
	}

	if( s_failed == 0 )
		printf( "flame jet: all passed\n" );
	return s_failed ? 1 : 0;
}
