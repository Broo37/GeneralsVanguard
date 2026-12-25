// Fork only: a stand-alone test of GameClient/GXFactoryPicture.h (the picture over a busy building). Not part of Generals
// Vanguard and never in a pull request. Built and run by .github/workflows/test-factory-picture.yml against any branch.

#include "GameClient/GXFactoryPicture.h"

#include <cmath>
#include <cstdio>
#include <cstring>

using namespace GXFactoryPicture;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool runIs( int run, const char *want ) { char t[4]; runText( run, t ); return std::strcmp( t, want ) == 0; }
static bool timeIs( int seconds, const char *want ) { char t[6]; timeText( seconds, t ); return std::strcmp( t, want ) == 0; }

int main()
{
	CHECK( pictureHeight( 1080, 1.0f ) == 40 );
	CHECK( pictureHeight( 1600, 1.0f ) == 59 );
	CHECK( pictureHeight( 1080, 0.6f ) == 24 );
	CHECK( pictureHeight( 1080, 3.0f ) == 40 );
	CHECK( pictureHeight( 1080, NAN ) == 40 );
	CHECK( pictureHeight( 480, 0.6f ) == 20 );

	// everything stays inside the frame, the foot and the middle are where they were asked for
	for (int h = 20; h <= 120; ++h)
	{
		const Layout l = layout( 500, 300, h );
		CHECK( l.frameY + l.frameH == 300 );
		CHECK( l.frameX <= 500 && l.frameX + l.frameW >= 500 );
		CHECK( l.pictureX > l.frameX && l.pictureX + l.pictureW < l.frameX + l.frameW );
		CHECK( l.pictureY > l.frameY && l.pictureY + l.pictureH < l.barY );
		CHECK( l.barY + l.barH < l.frameY + l.frameH );
		CHECK( l.barW == l.pictureW && l.barH >= 3 );
		// side by side: they do not overlap
		const int step = sideStep( true, h );
		const Layout a = layout( 500 - step, 300, h ), b = layout( 500 + step, 300, h );
		CHECK( a.frameX + a.frameW <= b.frameX );
	}
	CHECK( sideStep( false, 40 ) == 0 );

	CHECK( filled( 50, 0.0f ) == 0 );
	CHECK( filled( 50, 0.5f ) == 25 );
	CHECK( filled( 50, 1.0f ) == 50 );
	CHECK( filled( 50, 1.7f ) == 50 );
	CHECK( filled( 50, -1.0f ) == 0 );
	CHECK( filled( 50, NAN ) == 0 );

	CHECK( runIs( 0, "" ) );
	CHECK( runIs( 1, "" ) );
	CHECK( runIs( 2, "x2" ) );
	CHECK( runIs( 10, "x10" ) );
	CHECK( runIs( 150, "x99" ) );

	CHECK( secondsLeft( 0, 60 ) == 0 );
	CHECK( secondsLeft( 1, 60 ) == 1 );
	CHECK( secondsLeft( 60, 60 ) == 1 );
	CHECK( secondsLeft( 61, 60 ) == 2 );
	CHECK( secondsLeft( 61, 30 ) == 3 );
	CHECK( secondsLeft( 61, 0 ) == 0 );

	CHECK( timeIs( 0, "0:00" ) );
	CHECK( timeIs( 59, "0:59" ) );
	CHECK( timeIs( 245, "4:05" ) );
	CHECK( timeIs( 600, "10:00" ) );
	CHECK( timeIs( 99999, "99:59" ) );
	CHECK( timeIs( -5, "0:00" ) );

	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
