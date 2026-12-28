// Fork only: a stand-alone test of GameClient/GXBuildTabs.h (the three build tabs). Not part of Generals Vanguard and never in a
// pull request. Built and run by .github/workflows/test-hud-list-4.yml against any branch that has it.

#include "GameClient/GXBuildTabs.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

using namespace GXBuildTabs;

int main()
{
	// the bar at 2560 x 1600
	const Spot command = { 794, 1340, 972, 260 };
	const Spot p = page( command, 884, 1370, 10 );
	CHECK( p.x == 894 && p.y == 1360 && p.x + p.w == 1756 && p.y + p.h == 1599 );
	const Spot gone = { 0, 0, 0, 0 };
	CHECK( page( gone, 884, 1370, 10 ).w == 0 );
	for (int i = 0; i < TABS; ++i)
	{
		const Spot e = ear( i, 794, 1296, 150, 28, 4 );
		CHECK( e.y + e.h == 1296 && e.x == 794 + i * 154 );
	}
	for (int n = 1; n <= 80; ++n)
	{
		const Grid g = grid( n, p.w, p.h, 5 );
		const int all = g.cols * g.rows, l = leaves( g, n );
		CHECK( g.rows >= MIN_ROWS && g.rows <= MAX_ROWS && g.cols > 0 );
		CHECK( l * all >= n && ( l - 1 ) * all < n && ( l == 1 || g.rows == MAX_ROWS ) );
		const int places = n < all ? n : all;
		for (int i = 0; i < places; ++i)
		{
			const Spot c = cell( g, i, p.x, p.y );
			CHECK( c.x >= p.x && c.y >= p.y && c.x + c.w <= p.x + p.w && c.y + c.h <= p.y + p.h );
			if (i > 0)
			{
				const Spot b = cell( g, i - 1, p.x, p.y );
				CHECK( c.y > b.y || c.x >= b.x + b.w );
			}
		}
		if (n > 1)
			CHECK( grid( n - 1, p.w, p.h, 5 ).h >= g.h );		// more pictures never makes them larger
	}
	CHECK( grid( 8, p.w, p.h, 5 ).rows == 2 && leaves( grid( 73, p.w, p.h, 5 ), 73 ) == 4 );	// 8 x 3 on a leaf
	CHECK( grid( 5, 3, 100, 5 ).cols == 0 && leaves( grid( 5, 3, 100, 5 ), 5 ) == 1 && leaves( grid( 0, p.w, p.h, 5 ), 0 ) == 1 );
	CHECK( turned( 0, 1, 3 ) == 1 && turned( 2, 1, 3 ) == 0 && turned( 0, -1, 3 ) == 2 && turned( 0, 1, 1 ) == 0 );

	{
		Maker m[] = { { 300, 9 }, { 100, 9 }, { 100, 9 }, { 0, 0 } };
		CHECK( soonest( m, 4 ) == 1 && soonest( m, 0 ) == -1 );
		int given[4] = { 0, 0, 0, 0 };
		CHECK( share( m, given, 4, 5, 100 ) == 5 );
		CHECK( given[0] == 1 && given[1] == 2 && given[2] == 2 && given[3] == 0 );
	}
	{
		Maker m[] = { { 0, 2 }, { 900, 1 } };		// both fill up: the rest finds no place
		int given[2] = { 0, 0 };
		CHECK( share( m, given, 2, 5, 60 ) == 3 && given[0] == 2 && given[1] == 1 && soonest( m, 2 ) == -1 );
	}
	CHECK( paid( 5, 10000, 900 ) == 5 && paid( 5, 1900, 900 ) == 2 && paid( 5, 100, 900 ) == 0 && paid( 5, 0, 0 ) == 5 );
	{
		const Hand h[] = { { BUILDING, 1.0f }, { OTHER, 4.0f }, { FREE, 900.0f }, { FREE, 400.0f } };
		CHECK( hand( h, 4, false ) == 3 && hand( h, 2, false ) == 1 && hand( h, 1, false ) == -1 && hand( h, 1, true ) == 0 );
		CHECK( hand( h, 4, true ) == 3 && hand( h, 0, true ) == -1 );
	}
	std::printf( s_failed ? "%d checks FAILED\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
