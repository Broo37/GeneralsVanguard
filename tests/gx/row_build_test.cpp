// Host test for a row of base defences in one drag. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\row_build_test.cpp && row_build_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXRowBuild.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRowBuild;

static bool near_( float a, float b ) { return std::fabs( a - b ) < 0.01f; }
static const float PI_ = 3.14159265f;

/// The game's own overlap test, on the axes of two boxes with one facing.
static bool clear( float halfX, float halfY, float facing, float row, float dist )
{
	return std::fabs( dist * std::cos( row - facing ) ) > 2.0f * halfX || std::fabs( dist * std::sin( row - facing ) ) > 2.0f * halfY;
}

int main()
{
	// the wheel
	CHECK( near_( gapTurned( 20.0f, 1 ), 30.0f ) );
	CHECK( near_( gapTurned( 20.0f, -1 ), 10.0f ) );
	CHECK( near_( gapTurned( 20.0f, -5 ), 0.0f ) );
	CHECK( near_( gapTurned( 190.0f, 5 ), GAP_MOST ) );

	// the distance: a Patriot (12 each way) and a wide one, square to the row
	CHECK( near_( step( 12.0f, 12.0f, PI_ / 2, 0.0f, 0.0f ), 24.5f ) );
	CHECK( near_( step( 12.0f, 12.0f, PI_ / 2, 0.0f, 20.0f ), 44.5f ) );
	CHECK( near_( step( 10.0f, 30.0f, PI_ / 2, 0.0f, 0.0f ), 60.5f ) );		// side by side
	CHECK( near_( step( 10.0f, 30.0f, 0.0f, 0.0f, 0.0f ), 20.5f ) );				// one behind the other
	// never overlapping, whatever the angle, and never much farther than it must
	for( int row = 0; row < 360; row += 7 )
		for( int face = 0; face < 360; face += 11 )
		{
			const float r = row * PI_ / 180, f = face * PI_ / 180, s = step( 10.0f, 30.0f, f, r, 0.0f );
			CHECK( clear( 10.0f, 30.0f, f, r, s ) );
			CHECK( !clear( 10.0f, 30.0f, f, r, s - 2.0f * SLACK ) );
		}

	// how many
	CHECK( count( 0.0f, 40.0f ) == 1 );
	CHECK( count( 19.0f, 40.0f ) == 1 );		// a shaky click stays one
	CHECK( count( 21.0f, 40.0f ) == 2 );
	CHECK( count( 160.0f, 40.0f ) == 5 );
	CHECK( count( 1.0e9f, 40.0f ) == MOST );
	CHECK( count( 100.0f, 0.0f ) == 1 );

	// the facing: a row to the east, the base south of it, then north of it
	CHECK( near_( turn( facing( 0.0f, 0.0f, 100.0f, 0.0f ), PI_ / 2 ), 0.0f ) );
	CHECK( near_( turn( facing( 0.0f, 0.0f, -100.0f, 0.0f ), -PI_ / 2 ), 0.0f ) );
	CHECK( near_( turn( facing( PI_, 0.0f, 100.0f, 0.0f ), PI_ / 2 ), 0.0f ) );		// drawn the other way: the same
	CHECK( near_( turn( facing( 0.0f, 100.0f, 1.0f, -1.0f ), -PI_ / 2 ), 0.0f ) );	// straight out of the base: as it stood
	CHECK( near_( turn( facing( 0.0f, 100.0f, 1.0f, 1.0f ), PI_ / 2 ), 0.0f ) );
	CHECK( near_( turn( PI_ * 1.9f, PI_ * 0.1f ), -PI_ * 0.2f ) );

	// along a neighbour's edge: exactly, when nearly
	CHECK( near_( aligned( 0.2f, 0.0f ), 0.0f ) );
	CHECK( near_( aligned( PI_ / 2 - 0.2f, 0.0f ), PI_ / 2 ) );
	CHECK( near_( aligned( -PI_ + 0.1f, 1.0f ), -PI_ + 0.1f ) );
	CHECK( near_( aligned( 1.1f - PI_, 1.0f ), 1.0f - PI_ ) );
	CHECK( near_( aligned( PI_ / 4, 0.0f ), PI_ / 4 ) );

	// money and limits
	CHECK( allowed( 3500, 1000, 0, 0 ) == 3 );
	CHECK( allowed( 999, 1000, 0, 0 ) == 0 );
	CHECK( allowed( 4000000000u, 1, 0, 0 ) == MOST );
	CHECK( allowed( 100, 0, 0, 0 ) == MOST );
	CHECK( allowed( 90000, 1000, 5, 3 ) == 2 );
	CHECK( allowed( 90000, 1000, 5, 7 ) == 0 );

	// blocked spots cost nothing, the rest still go
	CHECK( ( ordered( { true, false, true, true, true }, 3 ) == std::vector<bool>{ true, false, true, true, false } ) );
	CHECK( ( ordered( { false, false }, 3 ) == std::vector<bool>{ false, false } ) );
	CHECK( ( ordered( { true, true }, 0 ) == std::vector<bool>{ false, false } ) );
	printf( s_failed == 0 ? "row_build_test: all OK\n" : "row_build_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
