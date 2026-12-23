// Fork only: a stand-alone test of GameClient/GXRankMark.h (which insignia the HUD draws for a general's rank level).
// Not part of Generals Vanguard and never in a pull request. Built and run by .github/workflows/test-rank-mark.yml
// against any branch's header.

#include "GameClient/GXRankMark.h"

#include <cstdio>

using namespace GXRankMark;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool is( Mark m, Kind k, int n ) { return m.kind == k && m.count == n; }

/// A ten-level ladder (Shockwave Chaos): stripes, bars, stars, three of each, then the top mark.
static void ten_levels_walk_the_whole_ladder()
{
	CHECK( is( mark( 1, 10 ), STRIPES, 1 ) );
	CHECK( is( mark( 2, 10 ), STRIPES, 2 ) );
	CHECK( is( mark( 3, 10 ), STRIPES, 3 ) );
	CHECK( is( mark( 4, 10 ), BARS, 1 ) );
	CHECK( is( mark( 6, 10 ), BARS, 3 ) );
	CHECK( is( mark( 7, 10 ), STARS, 1 ) );
	CHECK( is( mark( 9, 10 ), STARS, 3 ) );
	CHECK( is( mark( 10, 10 ), TOP, 3 ) );
}

/// A five-level ladder (plain Zero Hour) is spread over the same marks and ends on three stars.
static void five_levels_spread_over_the_ladder()
{
	CHECK( is( mark( 1, 5 ), STRIPES, 1 ) );
	CHECK( is( mark( 2, 5 ), STRIPES, 3 ) );
	CHECK( is( mark( 3, 5 ), BARS, 2 ) );
	CHECK( is( mark( 4, 5 ), STARS, 1 ) );
	CHECK( is( mark( 5, 5 ), STARS, 3 ) );
}

/// Odd input never draws outside the ladder: no rank is no mark, a level past the end is the last one.
static void odd_input_stays_on_the_ladder()
{
	CHECK( mark( 0, 10 ).count == 0 );
	CHECK( mark( -3, 10 ).count == 0 );
	CHECK( is( mark( 12, 10 ), TOP, 3 ) );
	CHECK( is( mark( 1, 1 ), STARS, 3 ) );
	CHECK( is( mark( 3, 0 ), STARS, 3 ) );
	CHECK( is( mark( 1, 20 ), STRIPES, 1 ) );
	CHECK( is( mark( 20, 20 ), TOP, 3 ) );
	for( int l = 1; l < 20; ++l )
	{
		const Mark a = mark( l, 20 ), b = mark( l + 1, 20 );
		CHECK( a.count >= 1 && a.count <= 3 );
		CHECK( b.kind > a.kind || ( b.kind == a.kind && b.count >= a.count ) );
	}
}

/// How many glyph slots a mark takes: stripes and bars stack into one, stars sit side by side.
static void width_in_slots()
{
	CHECK( slots( mark( 3, 10 ) ) == 1 );
	CHECK( slots( mark( 6, 10 ) ) == 1 );
	CHECK( slots( mark( 8, 10 ) ) == 2 );
	CHECK( slots( mark( 10, 10 ) ) == 3 );
	CHECK( slots( mark( 0, 10 ) ) == 0 );
}

int main()
{
	ten_levels_walk_the_whole_ladder();
	five_levels_spread_over_the_ladder();
	odd_input_stays_on_the_ladder();
	width_in_slots();
	if( s_failed == 0 )
		std::printf( "GXRankMark: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
