// Host test for the battlefield looks' second round (fire, wind, fog, shake, tracers, ragdolls: their own rules). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\battlefield_looks2_core_test.cpp && battlefield_looks2_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/RemasterCameraShake.h"
#include "../../Core/GameEngineDevice/Include/W3DDevice/GameClient/Module/W3DRemasterGlowTracersMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterGroundParticlesMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterNewFireMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterRagdollSim.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterSmokeShadowMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterSmoothShroud.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterWindDriftMath.h"
#include "../../GeneralsMD/Code/GameEngineDevice/Include/W3DDevice/GameClient/W3DRemasterWindMath.h"

#include <cstdio>
#include <vector>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static float flatGround( void *, float, float ) { return 0.0f; }

int main()
{
	// ---- camera shake
	{
		CHECK( RemasterCameraShake_Push( 3, 0.0f, 150.0f, 0.0f, 1.0f ) == 0.0f );	// strength 0 = none
		CHECK( RemasterCameraShake_Push( 3, 0.0f, 150.0f, 1.0f, 1.0f ) > RemasterCameraShake_Push( 0, 0.0f, 150.0f, 1.0f, 1.0f ) );
		CHECK( RemasterCameraShake_Push( 3, 100.0f, 150.0f, 1.0f, 1.0f ) < RemasterCameraShake_Push( 3, 0.0f, 150.0f, 1.0f, 1.0f ) );
		CHECK( RemasterCameraShake_Push( 3, 10000.0f, 150.0f, 1.0f, 1.0f ) == 0.0f );
		RemasterCameraShakeState s;
		for( int i = 0; i < 40; ++i )
			s.add( 5, 5.0f, REMASTER_SHAKE_CAP_UNITS, 100, i );
		CHECK( s.level( 100, 0.0f ) <= REMASTER_SHAKE_CAP_UNITS + 0.01f );	// forty blasts at once do not add up
		const RemasterCameraShakeOffset start = s.sample( 100, 0.0f );
		CHECK( fabsf( start.x ) + fabsf( start.y ) + fabsf( start.z ) < 1.0e-4f );	// no jump on the first frame
		CHECK( s.active( 102, 0.0f ) && !s.active( 100 + 10 * 30, 0.0f ) );	// over within ten seconds
	}

	// ---- glowing tracers
	{
		using namespace RemasterGlowTracers;
		CHECK( streakLength( 10.0f, 0.0f ) == 10.0f );	// never back past the muzzle
		CHECK( streakLength( 10.0f, 500.0f ) == 20.0f );
		CHECK( hotHalfWidth( 0.3f ) < glowHalfWidth( 0.3f ) );
		const Color red = { 1.0f, 0.1f, 0.1f }, white = { 1.0f, 1.0f, 1.0f };
		CHECK( glowColor( red ).r > 0.9f && glowColor( red ).g < 0.3f );	// a red tracer stays red
		CHECK( glowColor( white ).b < 0.6f );	// a white one glows amber
		const float a[3] = { 0, 0, 0 }, b[3] = { 10, 0, 0 }, eye[3] = { 5, -50, 50 };
		Vertex v[VERTEX_COUNT];
		CHECK( buildStreak( a, b, eye, 0.3f, 1.0f, hotColor( white ), glowColor( white ), 1.0f, v ) );
		CHECK( !buildStreak( a, b, eye, 0.3f, 1.0f, hotColor( white ), glowColor( white ), 0.0f, v ) );
		CHECK( !buildStreak( a, a, eye, 0.3f, 1.0f, hotColor( white ), glowColor( white ), 1.0f, v ) );
		unsigned short index[INDEX_COUNT];
		streakIndices( index );
		for( int i = 0; i < INDEX_COUNT; ++i )
			CHECK( index[i] < VERTEX_COUNT );
	}

	// ---- smooth fog: a flat area keeps its exact brightness, an edge never overshoots
	{
		using namespace RemasterSmoothShroud;
		const int cells = 30, tex = 32, k = pickScale( tex, tex );
		CHECK( k == 4 );
		std::vector<u8> level( cells * cells, 255 ), low( tex * tex ), high( tex * k * tex * k );
		std::vector<u16> tmp( tex * k * tex );
		buildLow( level.data(), cells, cells, 255, low.data(), tex, tex, 12 );
		soften( low.data(), tex, tex, 2, tmp.data() );
		upsample( low.data(), tex, tex, k, tmp.data(), high.data() );
		for( u8 h : high )
			if( h != 255 ) { CHECK( h == 255 ); break; }
		for( int y = 0; y < cells; ++y )
			for( int x = 0; x < cells / 2; ++x )
				level[x + y * cells] = 100;
		buildLow( level.data(), cells, cells, 100, low.data(), tex, tex, 0 );
		upsample( low.data(), tex, tex, k, tmp.data(), high.data() );
		int lo = 255, hi = 0;
		for( u8 h : high ) { if( h < lo ) lo = h; if( h > hi ) hi = h; }
		CHECK( lo >= 99 && hi <= 255 && hi > 250 );
		// photo mode: past the playable cells it is clear, and black cells out there do not darken the last playable ones
		std::vector<u8> part( cells * cells, 0 );
		for( int y = 0; y < 20; ++y )
			for( int x = 0; x < 10; ++x )
				part[x + y * cells] = 255;
		buildLow( part.data(), cells, cells, 255, low.data(), tex, tex, 30, 10, 20 );
		int dark = 0;
		for( u8 l : low ) dark += l != 255;
		CHECK( dark == 0 );
	}

	// ---- new fire: which particles get it
	{
		using namespace ZHRFire;
		CHECK( classify( "TankExplosionFlames", "EXFire01.tga", SHADER_ADDITIVE, true, 1.0f, 0.6f, 0.2f ) != KIND_NONE );
		CHECK( classify( "AnthraxFireSmall", "EXFire01.tga", SHADER_ADDITIVE, true, 1.0f, 0.6f, 0.2f ) == KIND_NONE );
		CHECK( classify( "TankExplosionFlames", "EXFire01.tga", SHADER_ADDITIVE, false, 1.0f, 0.6f, 0.2f ) == KIND_NONE );	// streaks and models stay
		for( unsigned p = 0; p < 7; ++p )
			for( float age = 0.0f; age <= 1.0f; age += 0.05f )
				CHECK( frameOf( age, p ) >= 0 && frameOf( age, p ) < FRAMES );
		float px[4];
		texel( KIND_BALL, 3, 0.0f, 0.0f, px );
		CHECK( px[0] > 0.3f );	// the middle of a young fireball is bright
		texel( KIND_BALL, 3, 0.999f, 0.999f, px );
		CHECK( px[0] < 0.01f && px[3] < 0.01f );	// and its corner is empty (no visible square)
	}

	// ---- wind: trees
	{
		using namespace ZhrWind;
		const Params p = makeParams( "maps\\alpine assault\\alpine assault.map", 50 );
		CHECK( fabsf( p.dirX * p.dirX + p.dirY * p.dirY - 1.0f ) < 0.001f );
		for( float x = -500.0f; x < 3000.0f; x += 37.0f )
			CHECK( treeSlot( p, x, x * 0.7f ) >= 1 && treeSlot( p, x, x * 0.7f ) <= TREE_SLOTS );
		for( int slot = 1; slot <= TREE_SLOTS; ++slot )
			for( float t = 0.0f; t < 60.0f; t += 0.37f )
			{
				float s[3];
				treeSlotSway( p, slot, t, s );
				CHECK( fabsf( s[0] ) < 0.5f && fabsf( s[1] ) < 0.5f && fabsf( s[2] ) < 0.5f );
			}
		const Params calm = makeParams( "maps\\alpine assault\\alpine assault.map", 0 );
		float s[3];
		treeSlotSway( calm, 4, 3.0f, s );
		CHECK( fabsf( s[0] ) + fabsf( s[1] ) + fabsf( s[2] ) < 1.0e-5f );
	}

	// ---- wind: smoke, sand
	{
		using namespace ZHRWindDrift;
		CHECK( driftDistance( 26.0f, 0.0f ) == 0.0f );	// a new puff starts at its own place
		CHECK( driftDistance( 26.0f, 3.0f ) > driftDistance( 26.0f, 1.0f ) );
		CHECK( driftDistance( 60.0f, 1000.0f ) <= MAX_DRIFT );
		CHECK( isSand( 0.75f, 0.62f, 0.45f ) && !isSand( 0.35f, 0.42f, 0.25f ) && !isSand( 0.5f, 0.5f, 0.5f ) && !isSand( 0.1f, 0.08f, 0.05f ) );
		CHECK( wispCount( 0.0f, 0 ) == 0 && wispCount( 1.0f, 0 ) > 0 && wispCount( 2.4f, 0 ) <= 2 * MAX_WISPS );
	}

	// ---- smoke shadows
	{
		using namespace ZHRSmokeShadow;
		float gx, gy;
		CHECK( project( 100.0f, 100.0f, 50.0f, 0.0f, -1000.0f, 100.0f, 2000.0f, 1.0f, gx, gy ) && gx > 100.0f && fabsf( gy - 100.0f ) < 0.01f );	// away from the sun
		CHECK( spotAlpha( 1.0f, 30.0f, 50.0f, 1.0f ) <= SPOT_ALPHA_MAX + 0.001f );
		CHECK( spotAlpha( 0.01f, 30.0f, 50.0f, 1.0f ) < 0.001f );
		CHECK( crowdShare( 0.2f ) == 1.0f );				// one plume keeps its shadow
		CHECK( crowdShare( 3.0f ) * 3.0f <= PLACE_ALPHA_MAX + 0.001f );	// a big fight never paints the ground black
		CHECK( reachOf( 0.0f, 20.0f ) == 1.0f && reachOf( 400.0f, 20.0f ) == 0.0f && reachOf( 1.0f, 0.0f ) == 0.0f );
		CHECK( spotPicture( 0.0f, 0.0f ) == 0.0f && spotPicture( 0.5f, 0.5f ) > 0.9f );
	}

	// ---- dust on the ground
	{
		using namespace RemasterGroundParticles;
		Vertex v[MAX_VERTICES];
		const auto slope = []( float x, float ) { return x * 0.5f; };
		const int n = build( 50.0f, 50.0f, 26.0f, 20.0f, 0, slope, false, 0.0f, v );
		CHECK( n > 1 && n <= MAX_CELLS );
		for( int i = 0; i < ( n + 1 ) * ( n + 1 ); ++i )
			CHECK( v[i].z >= slope( v[i].x, v[i].y ) + MIN_LIFT - 0.01f );	// never under the ground
		CHECK( build( 50.0f, 50.0f, 90.0f, 20.0f, 0, slope, false, 0.0f, v ) == 1 );	// one high in the air stays flat
		unsigned short index[MAX_INDICES];
		CHECK( indices( n, 0, index ) == n * n * 6 );
	}

	// ---- ragdolls: a standing stick man knocked over ends up lying still on the ground, in one piece
	{
		const int count = 9;
		const int parent[count] = { -1, 0, 1, 2, 2, 2, 1, 1, 6 };
		const float at[count][3] = { { 0, 0, 0 }, { 0, 0, 5 }, { 0, 0, 8 }, { 0, 0, 10 }, { 0, 3, 7 }, { 0, -3, 7 }, { 0, 1, 3 }, { 0, -1, 0.5f }, { 0, 1, 0.5f } };
		float m[count][12] = {};
		W3DRemasterRagdollSim::V3 vel[count];
		for( int i = 0; i < count; ++i )
		{
			m[i][0] = m[i][5] = m[i][10] = 1.0f;
			m[i][3] = at[i][0]; m[i][7] = at[i][1]; m[i][11] = at[i][2];
			vel[i].x = at[i][2] * 3.0f; vel[i].y = 0.0f; vel[i].z = 4.0f;
		}
		W3DRemasterRagdollSim sim;
		CHECK( sim.init( count, parent, m, vel ) );
		const W3DRemasterRagdollSim::V3 still = { 0, 0, 0 };
		for( int i = 0; i < 60 * 8; ++i )
			sim.step( 1.0f / 60.0f, 120.0f, flatGround, nullptr, -1.0e9f, still );
		CHECK( sim.asleep() );
		CHECK( sim.maxLinkError() < 0.6f );
		float top = 0.0f;
		for( int i = 1; i < count; ++i )
		{
			CHECK( sim.position( i ).z > -0.5f );
			if( sim.position( i ).z > top ) top = sim.position( i ).z;
		}
		CHECK( top < 5.0f );
		float pose[count][12];
		sim.pose( pose );
		for( int i = 1; i < count; ++i )
			for( int k = 0; k < 12; ++k )
				CHECK( pose[i][k] == pose[i][k] );
	}

	printf( s_failed ? "%d checks FAILED\n" : "battlefield looks 2: all checks passed\n", s_failed );
	return s_failed != 0;
}