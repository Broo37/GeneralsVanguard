// Host test for a building that slides flush beside another. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\snap_build_test.cpp && snap_build_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXSnapBuild.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXSnapBuild;

static bool near_( float a, float b ) { return std::fabs( a - b ) < 0.01f; }

static Shape box( float x, float y, float door = 0.0f )
{
	const Shape s = { x, y, x, y, door };
	return s;
}

static Spot at( float x, float y, float angle = 0.0f )
{
	const Spot s = { x, y, angle, 0.0f, false };
	return s;
}

/// The game's rule for two buildings with one facing, seen from `him`.
static bool clear( const Standing &him, const Shape &me, const Spot &spot )
{
	const float c = std::cos( him.angle ), s = std::sin( him.angle ), dx = spot.x - him.x, dy = spot.y - him.y;
	const float x = c * dx + s * dy, y = -s * dx + c * dy;
	const Shape &his = him.shape;
	const bool boxes = std::fabs( x ) > his.roomX + me.roomX || std::fabs( y ) > his.roomY + me.roomY;
	const bool hisDoor = his.door <= 0.0f || std::fabs( y ) > his.edgeY + me.roomY || x > his.edgeX + his.door + me.roomX || x < 0.0f;
	const bool myDoor = me.door <= 0.0f || std::fabs( y ) > me.edgeY + his.roomY || -x > me.edgeX + me.door + his.roomX || x > 0.0f;
	return boxes && hisDoor && myDoor;
}

int main()
{
	const Shape patriot = box( 12, 12 ), plant = box( 22, 30 ), factory = box( 53, 60, 25 );
	const Standing one = { 100, 100, 0, patriot };
	std::vector<Spot> spots;

	// two of a size: four spots, flush
	flush( one, patriot, 100, 100, 1000, spots );
	CHECK( spots.size() == 4 );
	CHECK( near_( spots[0].x, 124.5f ) && near_( spots[0].y, 100 ) );
	// out of reach: none
	spots.clear();
	flush( one, patriot, 400, 100, 50, spots );
	CHECK( spots.empty() );

	// every spot is legal by the game's rule and as near as can be, for every pair, turned or not
	const Shape shapes[] = { patriot, plant, factory, { 20, 20, 30, 30, 0 } };
	for( const Shape &his : shapes )
		for( const Shape &me : shapes )
			for( float angle = 0.0f; angle < 6.3f; angle += 0.7f )
			{
				const Standing him = { 500, 300, angle, his };
				spots.clear();
				flush( him, me, 500, 300, 1000, spots );
				CHECK( spots.size() >= 4 );
				for( const Spot &spot : spots )
				{
					CHECK( clear( him, me, spot ) );
					CHECK( near_( spot.angle, angle ) );
				}
				// and no nearer: two units toward him along the side it stands on is refused
				for( const Spot &spot : spots )
				{
					const float c = std::cos( angle ), n = std::sin( angle ), dx = spot.x - him.x, dy = spot.y - him.y;
					float x = c * dx + n * dy, y = -n * dx + c * dy;
					const bool beside = std::fabs( std::fabs( y ) - his.roomY - me.roomY - SLACK ) < 0.01f;
					( beside ? y : x ) -= ( beside ? y : x ) > 0.0f ? 2.0f : -2.0f;
					CHECK( !clear( him, me, at( him.x + c * x - n * y, him.y + n * x + c * y ) ) );
				}
			}

	// edges in line beside a bigger one: the small one's outer edge is on his
	spots.clear();
	flush( Standing{ 0, 0, 0, plant }, patriot, 0, 0, 1000, spots );
	CHECK( spots.size() == 12 );
	for( const Spot &spot : spots )
		if( spot.x > 30.0f )
			CHECK( near_( spot.y, 0 ) || near_( std::fabs( spot.y ) + 12, 30 ) );

	// a door: its strip stays free in front, and only there
	spots.clear();
	flush( Standing{ 0, 0, 0, factory }, patriot, 0, 0, 1000, spots );
	float front = 0, back = 0;
	for( const Spot &spot : spots )
	{
		front = std::max( front, spot.x );
		back = std::min( back, spot.x );
	}
	CHECK( near_( front, 53 + 25 + 12 + SLACK ) );
	CHECK( near_( back, -( 53 + 12 + SLACK ) ) );

	// choosing
	const std::vector<Standing> own( 1, one );
	int asked = 0;
	const auto game = [&]( const Spot &spot ) { ++asked; return clear( one, patriot, spot ) ? FITS : BLOCKED; };
	Spot out = at( 0, 0 );
	CHECK( choose( own, patriot, at( 135, 103, 1.0f ), game, out ) );		// near: flush, and facing as he does
	CHECK( near_( out.x, 124.5f ) && near_( out.y, 100 ) && near_( out.angle, 0 ) && out.beside );
	CHECK( !choose( own, patriot, at( 160, 100 ), game, out ) );						// far enough: stays at the mouse
	CHECK( choose( own, patriot, at( 112, 101 ), game, out ) );							// on top of him: beside him
	CHECK( near_( out.x, 124.5f ) );
	CHECK( !choose( std::vector<Standing>(), patriot, at( 135, 103 ), game, out ) );

	// something else blocks the ground: the nearest free spot, with the facing it had
	const auto rock = []( const Spot &spot ) { return std::hypot( spot.x, spot.y ) > 20.0f ? FITS : BLOCKED; };
	CHECK( choose( std::vector<Standing>(), patriot, at( 5, 0, 1.0f ), rock, out ) );
	CHECK( out.dist < 17.0f && std::hypot( out.x, out.y ) > 20.0f && near_( out.angle, 1.0f ) && !out.beside );

	// nowhere: it gives up, after a bounded number of questions; on unseen ground at once
	asked = 0;
	CHECK( !choose( own, patriot, at( 112, 101 ), [&]( const Spot & ) { ++asked; return BLOCKED; }, out ) );
	CHECK( asked <= TRIES + 1 );
	asked = 0;
	CHECK( !choose( own, patriot, at( 112, 101 ), [&]( const Spot & ) { ++asked; return UNSEEN; }, out ) );
	CHECK( asked == 1 );

	// turned on its spot beside the plant: it stays while it fits, else it gives way by the least there is, straight off the plant
	const Standing big = { 200, 100, 0.5f, plant };
	const auto turning = [&]( const Spot &spot )		// two boxes, each with its own facing (the edges of both are tried)
	{
		const float corner[4][2] = { { 1, 1 }, { 1, -1 }, { -1, -1 }, { -1, 1 } };
		for( int axis = 0; axis < 4; ++axis )
		{
			const float facing = ( axis < 2 ? big.angle : spot.angle ) + ( axis % 2 == 0 ? 0.0f : 1.5707963f );
			const float ax = std::cos( facing ), ay = std::sin( facing );
			float low[2] = { 1e9f, 1e9f }, high[2] = { -1e9f, -1e9f };
			for( int i = 0; i < 8; ++i )
			{
				const bool his = i < 4;
				const Shape &shape = his ? big.shape : patriot;
				const float turn = his ? big.angle : spot.angle, c = std::cos( turn ), s = std::sin( turn );
				const float x = corner[i % 4][0] * shape.roomX, y = corner[i % 4][1] * shape.roomY;
				const float at_ = ( ( his ? big.x : spot.x ) + c * x - s * y ) * ax + ( ( his ? big.y : spot.y ) + s * x + c * y ) * ay;
				low[i / 4] = std::min( low[i / 4], at_ );
				high[i / 4] = std::max( high[i / 4], at_ );
			}
			if( low[0] > high[1] || low[1] > high[0] )
				return FITS;
		}
		return BLOCKED;
	};
	spots.clear();
	flush( big, patriot, big.x, big.y, 1000, spots );
	for( const Spot &flushSpot : spots )
	{
		CHECK( turned( flushSpot, patriot, big.angle, turning, out ) && near_( out.x, flushSpot.x ) && near_( out.y, flushSpot.y ) );
		float last = 0.0f;
		for( float turn = 0.0f; turn < 6.3f; turn += 0.05f )
		{
			asked = 0;
			CHECK( turned( flushSpot, patriot, big.angle + turn, [&]( const Spot &spot ) { ++asked; return turning( spot ); }, out ) );
			CHECK( turning( out ) == FITS && near_( out.angle, big.angle + turn ) && asked <= TRIES );
			const float moved = std::hypot( out.x - flushSpot.x, out.y - flushSpot.y );
			CHECK( moved < 12.0f * 0.4143f + 1.0f );				// no more than its corner sticks out
			CHECK( std::fabs( moved - last ) < 1.5f );			// and no jumps while it turns
			last = moved;
		}
	}
	// no room at all: it stays, and the game says no
	asked = 0;
	CHECK( !turned( spots[0], patriot, 1.0f, [&]( const Spot & ) { ++asked; return BLOCKED; }, out ) );
	CHECK( near_( out.x, spots[0].x ) && near_( out.y, spots[0].y ) && near_( out.angle, 1.0f ) && asked <= TRIES );

	printf( s_failed == 0 ? "snap_build_test: all OK\n" : "snap_build_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
