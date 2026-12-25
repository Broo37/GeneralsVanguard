// Host test for GameLogic/GXLogicProbe.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\logic_probe_core_test.cpp && logic_probe_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXLogicProbe.h"

#include <cstdio>
#include <cstring>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static const long long MS = 1000000;

int main()
{
	using namespace GXLogicProbe;
	char text[320];

	// ---- a quick frame says nothing
	{
		Core core;
		reset( core );
		begin( core, 100 );
		spent( core, PART_SCRIPTS, 1 * MS );
		spent( core, PART_OBJECTS, 3 * MS );
		CHECK( total( core ) == 4 * MS );
		CHECK( !end( core, text, sizeof( text ) ) );
		CHECK( core.frames == 1 && core.slowFrames == 0 );
	}

	// ---- a slow frame gets one line: every part, the call count, the slowest call
	{
		Core core;
		reset( core );
		begin( core, 200 );
		spent( core, PART_SCRIPTS, 2 * MS );
		spent( core, PART_OBJECTS, 9 * MS );
		spent( core, PART_OBJECTS, 3 * MS );
		spent( core, PART_AI, 4 * MS + MS / 2 );
		spent( core, PART_COUNT, 50 * MS );		// no such part
		spent( core, -1, 50 * MS );
		spent( core, PART_REST, -5 );
		CHECK( called( core, 1 * MS ) );
		name( core, "TankA", "AIUpdate" );
		CHECK( called( core, 6 * MS ) );
		name( core, "TankB", "PhysicsUpdate" );
		CHECK( !called( core, 2 * MS ) );
		CHECK( end( core, text, sizeof( text ) ) );
		CHECK( strcmp( text, "tick 18.5 ms: scripts 2.0 terrain 0.0 commands 0.0 objects 12.0 ai 4.5 partition 0.0 rest 0.0; "
			"3 module calls, slowest TankB/PhysicsUpdate 6.0 ms" ) == 0 );
		CHECK( core.slowFrames == 1 );

		// the next slow frames stay quiet until LINE_GAP frames passed, but are counted
		begin( core, 201 );
		CHECK( core.calls == 0 && core.slowestNs == 0 && core.slowest[0] == 0 );
		spent( core, PART_PARTITION, 30 * MS );
		CHECK( !end( core, text, sizeof( text ) ) );
		begin( core, 200 + LINE_GAP - 1 );
		spent( core, PART_PARTITION, 30 * MS );
		CHECK( !end( core, text, sizeof( text ) ) );
		begin( core, 200 + LINE_GAP );
		spent( core, PART_PARTITION, 30 * MS );
		CHECK( end( core, text, sizeof( text ) ) );
		CHECK( strstr( text, "tick 30.0 ms:" ) == text );
		CHECK( strstr( text, "0 module calls, slowest - 0.0 ms" ) != nullptr );
		CHECK( core.slowFrames == 4 && core.frames == 4 );
	}

	// ---- the very first frame of a match may be slow and is told (frame 0 is not "a line was written")
	{
		Core core;
		reset( core );
		begin( core, 0 );
		spent( core, PART_REST, 40 * MS );
		CHECK( end( core, text, sizeof( text ) ) );
		begin( core, 5 );
		spent( core, PART_REST, 40 * MS );
		CHECK( !end( core, text, sizeof( text ) ) );
	}

	// ---- the average line, every REPORT_FRAMES frames; the window starts again
	{
		Core core;
		reset( core );
		CHECK( !report( core, text, sizeof( text ) ) );
		for( unsigned f = 1000; f < 1000 + REPORT_FRAMES; ++f )
		{
			begin( core, f );
			spent( core, PART_OBJECTS, f == 1010 ? 22 * MS : 2 * MS );
			end( core, text, sizeof( text ) );
			CHECK( !report( core, text, sizeof( text ) ) );
		}
		begin( core, 1000 + REPORT_FRAMES );
		spent( core, PART_OBJECTS, 2 * MS );
		end( core, text, sizeof( text ) );
		CHECK( report( core, text, sizeof( text ) ) );
		CHECK( strcmp( text, "logic avg 2.07 ms, worst 22.0 ms, 1 of 301 frames over 10 ms" ) == 0 );
		CHECK( core.frames == 0 && core.sumNs == 0 && core.maxNs == 0 && core.slowFrames == 0 );
		begin( core, 1000 + REPORT_FRAMES + 1 );
		spent( core, PART_OBJECTS, 2 * MS );
		end( core, text, sizeof( text ) );
		CHECK( !report( core, text, sizeof( text ) ) );
		CHECK( core.reportFrom == 1000 + REPORT_FRAMES + 1 );
	}

	// ---- a frame number that went back is a new match
	{
		Core core;
		reset( core );
		begin( core, 5000 );
		spent( core, PART_AI, 50 * MS );
		CHECK( end( core, text, sizeof( text ) ) );
		begin( core, 3 );
		CHECK( core.frames == 0 && core.sumNs == 0 && !core.anyLine );
		spent( core, PART_AI, 50 * MS );
		CHECK( end( core, text, sizeof( text ) ) );
	}

	// ---- long names are cut, never overrun; a small buffer is never overrun
	{
		Core core;
		reset( core );
		begin( core, 1 );
		char longName[300];
		memset( longName, 'x', sizeof( longName ) - 1 );
		longName[sizeof( longName ) - 1] = 0;
		CHECK( called( core, 20 * MS ) );
		name( core, longName, longName );
		CHECK( strlen( core.slowest ) == NAME_CHARS - 1 );
		name( core, nullptr, nullptr );
		CHECK( strcmp( core.slowest, "?/?" ) == 0 );
		spent( core, PART_OBJECTS, 20 * MS );
		char tiny[24];
		memset( tiny, 'z', sizeof( tiny ) );
		CHECK( end( core, tiny, sizeof( tiny ) - 4 ) );
		CHECK( strlen( tiny ) <= sizeof( tiny ) - 5 );
		CHECK( tiny[sizeof( tiny ) - 1] == 'z' );
	}

	CHECK( strcmp( partName( PART_OBJECTS ), "objects" ) == 0 );
	CHECK( strcmp( partName( 99 ), "?" ) == 0 );

	if( s_failed == 0 )
		printf( "logic_probe_core_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
