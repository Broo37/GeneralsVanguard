// Fork only: a stand-alone test of GameClient/GXOwnRowFit.h (how the player HUD's INCOME and POWER cells share their
// half of the economy row). Not part of Generals Vanguard and never in a pull request. Built and run by
// .github/workflows/test-own-row-fit.yml against any branch's header.

#include "GameClient/GXOwnRowFit.h"

#include <cstdio>

using namespace GXOwnRowFit;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

/// Both cells fit their even share: nothing moves, the long heading stays.
static void fits_evenly_is_unchanged()
{
	const Split s = split( 400, 150, 180, 140 );
	CHECK( s.first == 200 );
	CHECK( !s.shortHead );
	const Split odd = split( 401, 200, 201, 150 );
	CHECK( odd.first == 200 );
	CHECK( !odd.shortHead );
}

/// A long income figure takes room from the power cell, which still holds its long heading.
static void long_income_borrows_room()
{
	const Split s = split( 400, 230, 150, 110 );
	CHECK( !s.shortHead );
	CHECK( s.first >= 230 );
	CHECK( 400 - s.first >= 150 );
	CHECK( s.first == 240 );		// the spare 20 is shared
}

/// A long power figure borrows from the income cell the same way.
static void long_power_borrows_room()
{
	const Split s = split( 400, 120, 250, 210 );
	CHECK( !s.shortHead );
	CHECK( s.first >= 120 );
	CHECK( 400 - s.first >= 250 );
}

/// Both long: the power heading goes short ("POWER") and then both fit. The reported case: +$11,330 /MIN beside 127 / 210.
static void too_long_takes_the_short_heading()
{
	const Split s = split( 400, 250, 180, 140 );
	CHECK( s.shortHead );
	CHECK( s.first >= 250 );
	CHECK( 400 - s.first >= 140 );
	CHECK( s.first == 255 );
}

/// Exactly full with the long heading: no short heading yet.
static void exactly_full_keeps_the_long_heading()
{
	const Split s = split( 400, 250, 150, 110 );
	CHECK( !s.shortHead );
	CHECK( s.first == 250 );
}

/// Nothing fits even with the short heading: each cell gets its share by need, inside the half.
static void hopeless_is_shared_by_need()
{
	const Split s = split( 300, 250, 180, 140 );
	CHECK( s.shortHead );
	CHECK( s.first == 300 * 250 / 390 );
	CHECK( s.first > 0 && s.first < 300 );
}

static void odd_input_is_harmless()
{
	CHECK( split( 0, 100, 100, 50 ).first == 0 );
	CHECK( split( -5, 100, 100, 50 ).first == 0 );
	CHECK( split( 400, 0, 0, 0 ).first == 200 );
	CHECK( split( 400, -1, -1, -1 ).first == 200 );
}

int main()
{
	fits_evenly_is_unchanged();
	long_income_borrows_room();
	long_power_borrows_room();
	too_long_takes_the_short_heading();
	exactly_full_keeps_the_long_heading();
	hopeless_is_shared_by_need();
	odd_input_is_harmless();
	if( s_failed == 0 )
		std::printf( "all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
