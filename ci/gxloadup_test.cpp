// Compiles GameClient/GXLoadUp.h alone and checks who gets which seat.
#include "GameClient/GXLoadUp.h"

#include <cstdio>

using namespace GXLoadUp;

static int s_failed = 0;
#define CHECK( c ) do { if (!( c )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #c ); } } while (0)

int main()
{
	const auto any = []( size_t, size_t ) { return true; };
	typedef std::vector<int> Seats;

	CHECK( assign( {}, { { 0, 0, 5 } }, 0, any ).empty() );
	CHECK( assign( { { 0, 0, 1 } }, {}, 0, any ) == Seats( { -1 } ) );
	// the nearest transport
	CHECK( assign( { { 0, 0, 1 } }, { { 90, 0, 5 }, { 50, 0, 5 } }, 0, any ) == Seats( { 1 } ) );
	// one seat: the nearer man has it, whoever comes first in the list
	CHECK( assign( { { 0, 0, 1 }, { 40, 0, 1 } }, { { 50, 0, 1 } }, 0, any ) == Seats( { -1, 0 } ) );
	// full: the rest take the next one
	CHECK( assign( { { 0, 0, 1 }, { 1, 0, 1 }, { 2, 0, 1 } }, { { 10, 0, 2 }, { 100, 0, 5 } }, 0, any ) == Seats( { 1, 0, 0 } ) );
	// a big one needs its seats; a small one still fits after it is refused
	CHECK( assign( { { 0, 0, 3 }, { 0, 5, 1 } }, { { 10, 0, 2 } }, 0, any ) == Seats( { -1, 0 } ) );
	// no seat size = cannot ride
	CHECK( assign( { { 0, 0, 0 } }, { { 10, 0, 2 } }, 0, any ) == Seats( { -1 } ) );
	CHECK( assign( { { 0, 0, 1 } }, { { 10, 0, -1 } }, 0, any ) == Seats( { -1 } ) );
	// reach
	CHECK( assign( { { 0, 0, 1 } }, { { 601, 0, 2 } }, WALK_REACH, any ) == Seats( { -1 } ) );
	CHECK( assign( { { 0, 0, 1 } }, { { 600, 0, 2 } }, WALK_REACH, any ) == Seats( { 0 } ) );
	CHECK( assign( { { 0, 0, 1 } }, { { 5000, 0, 2 } }, 0, any ) == Seats( { 0 } ) );
	// the game's own word on who fits
	CHECK( assign( { { 0, 0, 1 } }, { { 10, 0, 2 }, { 20, 0, 2 } }, 0, []( size_t, size_t c ) { return c == 1; } ) == Seats( { 1 } ) );

	{
		const std::vector<Rider> men = { { 0, 0, 1 }, { 100, 200, 1 }, { 900, 900, 1 } };
		const Spot s = meet( men, { 0, 0, 1 }, 0, Car{ 500, 0, 5 } );
		CHECK( s.go && s.x == 50.0f && s.y == 100.0f );
		// everyone near, or nobody: it stays
		CHECK( !meet( men, { 0, -1, -1 }, 0, Car{ 100, 0, 5 } ).go );
		CHECK( !meet( men, { -1, -1, -1 }, 0, Car{ 500, 0, 5 } ).go );
		CHECK( meet( men, { 0, -1, -1 }, 0, Car{ 101, 0, 5 } ).go );
	}

	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
