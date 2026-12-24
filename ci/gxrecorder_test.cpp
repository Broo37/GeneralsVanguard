// Fork only: a stand-alone test of GameClient/GXRecorder.h (the flight recorder's sums: first-time lines, when its
// pictures are taken, the timing line). Not part of Generals Vanguard and never in a pull request.
// Built and run by .github/workflows/test-recorder.yml.

#define _CRT_SECURE_NO_WARNINGS		// getenv, as the game's own build has it
#include "GameClient/GXRecorder.h"

#include <cstdio>
#include <cstring>

using namespace GXRecorder;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

/// A feature's line is written the first time it happens in a match, and again in the next match.
static void first_time_lines()
{
	Core c;
	reset( c );
	tick( c, 100 );
	CHECK( first( c, "strike.soon" ) );
	CHECK( !first( c, "strike.soon" ) );
	CHECK( first( c, "strike.fired" ) );
	CHECK( !first( c, "" ) );
	CHECK( !first( c, nullptr ) );
	CHECK( first( c, "a.key.longer.than.the.room.kept.for.one.key.in.the.list" ) );
	CHECK( !first( c, "a.key.longer.than.the.room.kept.for.one.key.in.the.list" ) );
	tick( c, 101 );
	CHECK( !first( c, "strike.soon" ) );
	tick( c, 5 );		// a new match
	CHECK( first( c, "strike.soon" ) );

	// a full list goes quiet, it does not start over
	reset( c );
	char key[KEY_CHARS];
	for( int i = 0; i < MAX_KEYS; ++i )
	{
		std::snprintf( key, sizeof( key ), "k%d", i );
		CHECK( first( c, key ) );
	}
	CHECK( !first( c, "one.more" ) );
	CHECK( !first( c, "k3" ) );
}

/// A picture follows a line after a moment; not two at once, not too close together, not without end.
static void pictures()
{
	Core c;
	reset( c );
	tick( c, 1000 );
	CHECK( !shotDue( c ) );
	CHECK( wantShot( c ) );
	CHECK( !wantShot( c ) );		// one is pending
	tick( c, 1000 + SHOT_DELAY - 1 );
	CHECK( !shotDue( c ) );
	tick( c, 1000 + SHOT_DELAY );
	CHECK( shotDue( c ) );
	CHECK( !shotDue( c ) );
	CHECK( c.shots == 1 );
	CHECK( !wantShot( c ) );		// too soon after the last
	tick( c, 1000 + SHOT_DELAY + SHOT_GAP );
	CHECK( wantShot( c ) );

	reset( c );
	unsigned f = 10;
	for( int i = 0; i < MAX_SHOTS; ++i )
	{
		tick( c, f );
		CHECK( wantShot( c ) );
		f += SHOT_DELAY;
		tick( c, f );
		CHECK( shotDue( c ) );
		f += SHOT_GAP;
	}
	tick( c, f );
	CHECK( !wantShot( c ) );		// the limit for one match
	tick( c, 3 );
	CHECK( wantShot( c ) );			// a new match starts over
}

/// The timing line: mean and worst per piece, every REPORT_FRAMES, then a fresh window.
static void timing()
{
	Core c;
	reset( c );
	char line[200];
	tick( c, 50 );
	spent( c, SLOT_HUD, 1000000 );
	spent( c, SLOT_HUD, 3000000 );
	spent( c, SLOT_RINGS, 500000 );
	spent( c, 99, 500000 );
	spent( c, SLOT_SOON, -5 );
	CHECK( !report( c, line, sizeof( line ) ) );
	tick( c, 50 + REPORT_FRAMES );
	CHECK( report( c, line, sizeof( line ) ) );
	CHECK( std::strcmp( line, "hud=2.000/3.000x2 rings=0.500/0.500x1" ) == 0 );
	CHECK( !report( c, line, sizeof( line ) ) );
	tick( c, 50 + 2 * REPORT_FRAMES );
	CHECK( !report( c, line, sizeof( line ) ) );		// nothing was timed in this window
	spent( c, SLOT_NAMES, 250000 );
	tick( c, 50 + 3 * REPORT_FRAMES );
	CHECK( report( c, line, sizeof( line ) ) );
	CHECK( std::strcmp( line, "names=0.250/0.250x1" ) == 0 );

	// a small buffer is not overrun
	char tiny[12];
	spent( c, SLOT_HUD, 1000000 );
	spent( c, SLOT_RINGS, 1000000 );
	tick( c, 50 + 4 * REPORT_FRAMES );
	report( c, tiny, sizeof( tiny ) );
	CHECK( std::strlen( tiny ) < sizeof( tiny ) );
}

int main()
{
	first_time_lines();
	pictures();
	timing();
	CHECK( !on() || on() );		// GX_REC decides; either way the calls below must be safe
	note( "test.note", "x=%d", 1 );
	mark( "selected=%d", 0 );
	update( 1 );
	{ Timed t( SLOT_HUD ); }

	if( s_failed != 0 )
	{
		std::printf( "%d check(s) FAILED\n", s_failed );
		return 1;
	}
	std::printf( "GXRecorder.h: all checks passed\n" );
	return 0;
}