// Fork only: a stand-alone test of GameClient/GXBuildClock.h, GXQueueStrip.h and GXPickTypes.h (the bar on a building that is
// being put up, the queue strip over the radar, the unit box with several kinds). Not part of Generals Vanguard and never in
// a pull request. Built and run by .github/workflows/test-hud-list-4.yml against any branch.

#include "GameClient/GXBuildClock.h"
#include "GameClient/GXPickTypes.h"
#include "GameClient/GXQueueStrip.h"

#include <cmath>
#include <cstdio>
#include <vector>

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

int main()
{
	{
		using namespace GXBuildClock;
		CHECK( framesLeft( 0.0f, 600 ) == 600 );
		CHECK( framesLeft( 50.0f, 600 ) == 300 );
		CHECK( framesLeft( 99.99f, 600 ) == 1 );
		CHECK( framesLeft( 100.0f, 600 ) == 0 );
		CHECK( framesLeft( 140.0f, 600 ) == 0 );
		CHECK( framesLeft( -50.0f, 600 ) == 600 );
		CHECK( framesLeft( NAN, 600 ) == 600 );
		CHECK( framesLeft( 10.0f, 0 ) == 0 );
		CHECK( framesLeft( 10.0f, -5 ) == 0 );
		CHECK( done( NAN ) == 0.0f );
		CHECK( barHeight( 1080, 1.0f ) == 20 );
		CHECK( barHeight( 1600, 1.0f ) == 30 );
		CHECK( barHeight( 480, 0.5f ) == 12 );
		CHECK( barHeight( 1080, NAN ) == 20 );
		for (int h = 12; h < 60; ++h)
		{
			const Bar b = bar( 400, 300, h );
			CHECK( b.x <= 400 && b.x + b.w >= 400 && b.y <= 300 && b.y + b.h >= 300 );
			CHECK( b.fillX > b.x && b.fillX + b.fillW < b.x + b.w );
			CHECK( b.fillY > b.y && b.fillY + b.fillH < b.y + b.h );
		}
		CHECK( tint( 0.0f, false ).r > tint( 1.0f, false ).r );
		CHECK( tint( 5.0f, false ).g == tint( 1.0f, false ).g );
		CHECK( tint( NAN, false ).r == tint( 0.0f, false ).r );
		CHECK( tint( 0.2f, true ).r == tint( 0.9f, true ).r );
		CHECK( key( 5, true ) != key( 5, false ) && key( 5, true ) != key( 6, false ) );
	}
	{
		using namespace GXQueueStrip;
		std::vector<Order> all;
		const Order a = { 500, false, 7, 0, 0 }, b = { 100, true, 3, 0, 1 }, c = { 200, false, 9, 1, 2 }, d = { 200, false, 4, 0, 3 };
		all.push_back( a );
		all.push_back( b );
		all.push_back( c );
		all.push_back( d );
		sort( all );
		CHECK( all[0].cell == 3 && all[1].cell == 2 && all[2].cell == 0 && all[3].cell == 1 );
		std::vector<int> runs;
		CHECK( hidden( runs ) == 0 );
		for (int i = 0; i < CELLS; ++i)
			runs.push_back( 9 );
		CHECK( hidden( runs ) == 0 );
		runs.push_back( 3 );
		runs.push_back( 1 );
		CHECK( hidden( runs ) == 4 );
		for (int w = 150; w < 900; w += 7)
			for (int n = 1; n < 9; ++n)
			{
				const Strip s = strip( 6, w, 700, 4, n );
				const int last = ( n > CELLS ? (int)CELLS : n ) - 1;
				CHECK( s.y + s.h == 700 );
				CHECK( s.x == 6 && s.w <= w );
				CHECK( s.cellX( 0 ) == s.x + s.pad );
				CHECK( s.cellX( last ) + s.cellW + s.pad == s.x + s.w );
				CHECK( s.cellY() + s.cellH < s.y + s.h );
			}
	}
	{
		using namespace GXPickTypes;
		CHECK( grid( 2 ).cols == 2 && grid( 2 ).rows == 2 );
		CHECK( grid( 4 ).cols == 2 && grid( 4 ).rows == 2 );
		CHECK( grid( 5 ).cols == 3 && grid( 5 ).rows == 3 );
		CHECK( grid( 40 ).cols == 3 && grid( 40 ).rows == 3 );
		CHECK( shown( 9 ) == 9 && shown( 10 ) == 8 );
		for (int n = 1; n <= MOST; ++n)
		{
			const Grid g = grid( n );
			CHECK( g.cols * g.rows >= n );
			for (int i = 0; i < n; ++i)
			{
				const Place p = place( g, i, 100, 50, 347, 291, 2 );
				CHECK( p.x >= 100 && p.y >= 50 && p.x + p.w <= 447 && p.y + p.h <= 341 && p.w > 0 && p.h > 0 );
				for (int j = 0; j < i; ++j)
				{
					const Place q = place( g, j, 100, 50, 347, 291, 2 );
					CHECK( p.x >= q.x + q.w || q.x >= p.x + p.w || p.y >= q.y + q.h || q.y >= p.y + p.h );
				}
			}
		}
		// a plain click: the others leave; with Shift: that kind leaves
		CHECK( !leaves( true, false ) && leaves( false, false ) );
		CHECK( leaves( true, true ) && !leaves( false, true ) );
	}
	std::printf( s_failed ? "FAILED: %d\n" : "all passed (%d failed)\n", s_failed );
	return s_failed ? 1 : 0;
}
