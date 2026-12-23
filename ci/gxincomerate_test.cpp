// Fork only: a stand-alone test of GameClient/GXIncomeRate.h (the HUD's income figure, per second, from the engine's
// per-minute total). Not part of Generals Vanguard and never in a pull request. Built and run by
// .github/workflows/test-income-rate.yml against any branch's header.

#include "GameClient/GXIncomeRate.h"

#include <cstdio>

using namespace GXIncomeRate;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

/// A minute's income becomes tenths of a dollar per second, rounded to the nearest tenth.
static void minute_total_becomes_tenths_per_second()
{
	CHECK( tenthsPerSecond( 0 ) == 0 );
	CHECK( tenthsPerSecond( 60 ) == 10 );
	CHECK( tenthsPerSecond( 150 ) == 25 );
	CHECK( tenthsPerSecond( 11330 ) == 1888 );
	CHECK( tenthsPerSecond( 2 ) == 0 );
	CHECK( tenthsPerSecond( 3 ) == 1 );
	CHECK( tenthsPerSecond( -150 ) == -25 );
}

/// Under $100 a second the tenth is shown ("+$2.5"), so a small income does not read as zero.
static void small_rate_shows_its_tenth()
{
	CHECK( showsTenth( 25 ) );
	CHECK( whole( 25 ) == 2 );
	CHECK( tenth( 25 ) == 5 );
	CHECK( showsTenth( 0 ) );
	CHECK( showsTenth( 990 ) );
	CHECK( whole( 999 ) == 99 );
	CHECK( tenth( 999 ) == 9 );
	CHECK( showsTenth( -25 ) );
	CHECK( whole( -25 ) == 2 );
	CHECK( tenth( -25 ) == 5 );
}

/// From $100 a second up it is whole dollars, rounded ("+$189").
static void large_rate_is_whole_dollars()
{
	CHECK( !showsTenth( 1000 ) );
	CHECK( whole( 1000 ) == 100 );
	CHECK( !showsTenth( 1888 ) );
	CHECK( whole( 1888 ) == 189 );
	CHECK( whole( 1884 ) == 188 );
	CHECK( whole( -1888 ) == 189 );
}

int main()
{
	minute_total_becomes_tenths_per_second();
	small_rate_shows_its_tenth();
	large_rate_is_whole_dollars();
	if( s_failed == 0 )
		std::printf( "GXIncomeRate: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
