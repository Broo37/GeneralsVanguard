// Rules of GXGirlPlace.h: the whole faction girl stands clear of the words on screen.
#include "GameClient/GXGirlPlace.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { std::printf( "FAILED line %d: %s\n", __LINE__, #what ); ++s_failed; } } while (0)

using namespace GXGirlPlace;

int main()
{
	// 2560 x 1600: her group (bubble + girl) stands on the 76% line, the spoken lines end on it too
	const Box home = { 1450, 964, 830, 252 };
	const int gap = 12, top = 104;

	// nothing on screen: she stays
	CHECK( liftFor( home, nullptr, 0, gap, top ) == 0 );

	// a short line in the middle does not reach her
	{
		const Box taken[1] = { { 1000, 1150, 400, 66 } };
		CHECK( liftFor( home, taken, 1, gap, top ) == 0 );
	}
	// a long line does: she stands above it with the gap
	{
		const Box taken[1] = { { 486, 1100, 1588, 116 } };
		const int lift = liftFor( home, taken, 1, gap, top );
		CHECK( lift == home.y - (1100 - gap - home.h) );
		Box at = home;
		at.y -= lift;
		CHECK( !meets( at, taken[0] ) );
		CHECK( at.y + at.h + gap == taken[0].y );
	}
	// words only above her home do not move her
	{
		const Box taken[1] = { { 486, 300, 1588, 116 } };
		CHECK( liftFor( home, taken, 1, gap, top ) == 0 );
	}
	// words beside her (left of the bubble) do not move her
	{
		const Box taken[1] = { { 100, 1000, 1350, 200 } };
		CHECK( liftFor( home, taken, 1, gap, top ) == 0 );
	}
	// two stacked blocks (a caption with the spoken lines above it): above both, whatever their order
	{
		const Box a = { 486, 1100, 1588, 116 }, b = { 600, 820, 1500, 200 };
		const Box one[2] = { a, b }, other[2] = { b, a };
		const int lift = liftFor( home, one, 2, gap, top );
		CHECK( lift == liftFor( home, other, 2, gap, top ) );
		Box at = home;
		at.y -= lift;
		CHECK( !meets( at, a ) && !meets( at, b ) );
		CHECK( at.y + at.h + gap == b.y );
	}
	// no room: as high as she may, never higher
	{
		const Box taken[1] = { { 0, 200, 2560, 1100 } };
		CHECK( liftFor( home, taken, 1, gap, top ) == home.y - top );
	}
	// an empty box is no box
	{
		const Box taken[1] = { { 486, 1100, 0, 0 } };
		CHECK( liftFor( home, taken, 1, gap, top ) == 0 );
	}

	// the slide
	CHECK( ease( 0, 100, 30 ) == 30 );
	CHECK( ease( 90, 100, 30 ) == 100 );
	CHECK( ease( 100, 0, 30 ) == 70 );
	CHECK( ease( 10, 0, 30 ) == 0 );
	CHECK( ease( 50, 50, 30 ) == 50 );
	CHECK( ease( 0, 100, 0 ) == 1 );
	CHECK( stepFor( 16, 1600 ) == 32 );
	CHECK( stepFor( 0, 1600 ) == 1 );
	CHECK( stepFor( 5000, 1600 ) == stepFor( 100, 1600 ) );

	// the hold
	CHECK( stillThere( 1000, 1000 ) );
	CHECK( stillThere( 1699, 1000 ) );
	CHECK( !stillThere( 1700, 1000 ) );
	CHECK( stillThere( 5u, 0xFFFFFFF0u ) );		// the clock wrapped

	if (s_failed == 0)
		std::printf( "girl_place_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
