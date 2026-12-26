// Compiles GameClient/GXObjectives.h alone (no engine) and checks the objective list's rules.
//   cl /nologo /std:c++20 /W4 /WX /EHsc /I <src>\Core\GameEngine\Include /Fe:gxobjectives_test.exe ci\gxobjectives_test.cpp

#include <cstdio>
#include <cwchar>

#include "GameClient/GXObjectives.h"

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while (0)

static bool is( const GXObjectives::Log &log, int index, const wchar_t *text )
{
	return index >= 0 && index < log.count && wcscmp( log.e[index].text, text ) == 0;
}

int main()
{
	using namespace GXObjectives;
	const unsigned SEC = 30;
	bool second = false;

	// what kind of caption, from the words before its colon (the maps' own spelling)
	CHECK( classify( L"MISSION OBJECTIVE: \n Eliminate all GLA forces in this region", &second ) == K_MISSION && !second );
	CHECK( classify( L"NEW MISSION OBJECTIVE: \n Destroy the Chinese Command Center", &second ) == K_MISSION && !second );
	CHECK( classify( L"Secondary Objective: \n Stop GLA Terrorists", &second ) == K_MISSION && second );
	CHECK( classify( L"First Goal: \n Collect $20,000", &second ) == K_MISSION && !second );
	CHECK( classify( L"Objectives: \n Crush \n Kill \n Destroy", &second ) == K_MISSION );
	CHECK( classify( L"HINT: \n The Toxin Tractor will kill garrisoned Infantry", &second ) == K_HINT );
	CHECK( classify( L"INCOMING TRANSMISSION: \n We need these Storage Bunkers", &second ) == K_NOTE );
	CHECK( classify( L"WARNING: \n GLA forces are attacking our base", &second ) == K_NOTE );
	CHECK( classify( L"Raining Blood [SHW]", &second ) == K_NOTE );
	CHECK( classify( L"OBJECTIVE COMPLETED: \n Destroy the GLA to the northeast", &second ) == K_COMPLETE );
	CHECK( classify( L"Objective Complete: \n 300 traitors eliminated", &second ) == K_COMPLETE );
	CHECK( classify( L"The objective is near: go", &second ) == K_NOTE );		// a sentence, not a heading
	CHECK( classify( nullptr, &second ) == K_NOTE );
	CHECK( classify( L"", nullptr ) == K_NOTE );

	// the line itself: the heading goes when it only says the kind, line breaks become blanks
	wchar_t out[TEXT];
	body( L"MISSION OBJECTIVE: \n Eliminate all GLA forces \n in this region ", out, TEXT );
	CHECK( wcscmp( out, L"Eliminate all GLA forces in this region" ) == 0 );
	body( L"HINT:\tCapture Oil Derricks", out, TEXT );
	CHECK( wcscmp( out, L"Capture Oil Derricks" ) == 0 );
	body( L"WARNING: \n GLA forces are attacking our base", out, TEXT );		// a heading that says something stays
	CHECK( wcscmp( out, L"WARNING: GLA forces are attacking our base" ) == 0 );
	body( L"INCOMING TRANSMISSION: \n We need these Storage Bunkers", out, TEXT );
	CHECK( wcscmp( out, L"We need these Storage Bunkers" ) == 0 );
	body( L"First Goal: \n Collect $20,000", out, TEXT );
	CHECK( wcscmp( out, L"First Goal: Collect $20,000" ) == 0 );
	body( L"Raining Blood [SHW]", out, TEXT );
	CHECK( wcscmp( out, L"Raining Blood [SHW]" ) == 0 );
	body( L"MISSION OBJECTIVE:", out, TEXT );
	CHECK( out[0] == 0 );
	body( nullptr, out, TEXT );
	CHECK( out[0] == 0 );
	wchar_t tiny[8];
	body( L"HINT: abcdefghijklmnop", tiny, 8 );		// too long: cut, with the dots, never past the end
	CHECK( wcslen( tiny ) == 7 && tiny[6] == L'\x2026' );

	// a mission's story
	Log log;
	reset( log );
	CHECK( log.count == 0 && !log.fresh && openCount( log ) == 0 );
	CHECK( add( log, L"MISSION OBJECTIVE: \n Destroy the Dam", 10 * SEC, SEC ) == 0 );
	CHECK( log.fresh && openCount( log ) == 1 && is( log, 0, L"Destroy the Dam" ) && log.e[0].kind == K_MISSION && !log.e[0].done );
	log.fresh = false;
	CHECK( add( log, L"HINT: \n Capture Oil Derricks to gain extra money", 20 * SEC, SEC ) == 1 );
	CHECK( add( log, L"INCOMING TRANSMISSION: \n Wave 1 has been defeated", 30 * SEC, SEC ) == 2 );
	CHECK( log.fresh && openCount( log ) == 1 && countOf( log, K_NOTE ) == 1 && countOf( log, K_HINT ) == 1 );
	// a new main objective: the earlier one is behind us
	CHECK( add( log, L"MISSION OBJECTIVE: \n Destroy the GLA base", 40 * SEC, SEC ) == 3 );
	CHECK( log.e[0].done && !log.e[3].done && openCount( log ) == 1 && countOf( log, K_MISSION ) == 2 );
	// a secondary one closes nothing and is closed by nothing
	CHECK( add( log, L"Secondary Objective: \n Save the village", 50 * SEC, SEC ) == 4 );
	CHECK( !log.e[3].done && log.e[4].secondary && openCount( log ) == 2 );
	CHECK( add( log, L"MISSION OBJECTIVE: \n Hold the bridge", 60 * SEC, SEC ) == 5 );
	CHECK( log.e[3].done && !log.e[4].done && openCount( log ) == 2 );
	// "complete" with the objective's own words ticks that one, whatever the capitals
	CHECK( add( log, L"OBJECTIVE COMPLETED: \n save the Village", 70 * SEC, SEC ) == 4 );
	CHECK( log.e[4].done && log.count == 6 && openCount( log ) == 1 );
	// "complete" with other words ticks the oldest open main one
	CHECK( add( log, L"Objective Complete: \n 300 traitors eliminated", 80 * SEC, SEC ) == 5 );
	CHECK( log.e[5].done && log.count == 6 && openCount( log ) == 0 );
	// ...and with nothing open it is kept as a done line of its own
	CHECK( add( log, L"Objective Complete: \n The convoy is safe", 90 * SEC, SEC ) == 6 );
	CHECK( log.count == 7 && log.e[6].kind == K_MISSION && log.e[6].done && is( log, 6, L"The convoy is safe" ) );

	// the same caption again: one line, its time renewed, moved to the newest place; an objective told again is open again
	const int before = log.count;
	CHECK( add( log, L"INCOMING TRANSMISSION: \n Wave 1 has been defeated", 100 * SEC, SEC ) == before - 1 );
	CHECK( log.count == before && is( log, before - 1, L"Wave 1 has been defeated" ) && log.e[before - 1].frame == 100 * SEC );
	CHECK( add( log, L"MISSION OBJECTIVE: \n Destroy the Dam", 110 * SEC, SEC ) == before - 1 );
	CHECK( log.count == before && !log.e[before - 1].done && openCount( log ) == 1 );
	// nothing to read adds nothing
	CHECK( add( log, L"HINT:", 111 * SEC, SEC ) == -1 && add( log, nullptr, 111 * SEC, SEC ) == -1 && log.count == before );

	// the order the panel shows: open ones first, then done, each newest first
	CHECK( is( log, pick( log, K_MISSION, 0 ), L"Destroy the Dam" ) );
	CHECK( is( log, pick( log, K_MISSION, 1 ), L"The convoy is safe" ) );
	CHECK( is( log, pick( log, K_MISSION, 2 ), L"Hold the bridge" ) );
	CHECK( pick( log, K_MISSION, 99 ) == -1 && pick( log, K_HINT, 1 ) == -1 );
	CHECK( is( log, pick( log, K_NOTE, 0 ), L"Wave 1 has been defeated" ) );
	CHECK( is( log, pick( log, K_HINT, 0 ), L"Capture Oil Derricks to gain extra money" ) );

	// winning ticks whatever is left
	won( log );
	CHECK( openCount( log ) == 0 );

	// where: a place the map pointed at shortly before the caption, or shortly after it
	reset( log );
	spot( log, 100.0f, 200.0f, 10 * SEC, SEC );
	CHECK( add( log, L"MISSION OBJECTIVE: \n Destroy the Dam", 10 * SEC + SPOT_BEFORE_SECONDS * SEC, SEC ) == 0 );
	CHECK( log.e[0].hasSpot && log.e[0].x == 100.0f && log.e[0].y == 200.0f );
	spot( log, 1.0f, 2.0f, 19 * SEC, SEC );		// it has its place: a later one is not its
	CHECK( log.e[0].x == 100.0f );
	CHECK( add( log, L"HINT: \n Too late for that place", 60 * SEC, SEC ) == 1 );
	CHECK( !log.e[1].hasSpot );
	spot( log, 7.0f, 8.0f, 60 * SEC + SPOT_AFTER_SECONDS * SEC, SEC );
	CHECK( log.e[1].hasSpot && log.e[1].x == 7.0f && log.e[1].y == 8.0f );
	CHECK( add( log, L"HINT: \n Nothing pointed here", 200 * SEC, SEC ) == 2 );
	spot( log, 9.0f, 9.0f, 200 * SEC + SPOT_AFTER_SECONDS * SEC + 1, SEC );
	CHECK( !log.e[2].hasSpot );
	// a saved game loaded at an earlier frame: an old place is never "shortly before"
	reset( log );
	spot( log, 5.0f, 5.0f, 500 * SEC, SEC );
	CHECK( add( log, L"HINT: \n Earlier frame", 20 * SEC, SEC ) == 0 && !log.e[0].hasSpot );

	// a full list forgets radio messages first, then hints, and never an open objective
	reset( log );
	CHECK( add( log, L"MISSION OBJECTIVE: \n Stay alive", 1, SEC ) == 0 );
	CHECK( add( log, L"HINT: \n The one hint", 2, SEC ) == 1 );
	for (int i = 0; i < MAX + 6; ++i)
	{
		wchar_t line[64];
		swprintf( line, 64, L"INCOMING TRANSMISSION: \n Wave %d", i );
		CHECK( add( log, line, 10 + (unsigned)i, SEC ) >= 0 );
	}
	CHECK( log.count == MAX && openCount( log ) == 1 && countOf( log, K_HINT ) == 1 && countOf( log, K_NOTE ) == MAX - 2 );
	CHECK( is( log, pick( log, K_NOTE, 0 ), L"Wave 29" ) && is( log, pick( log, K_MISSION, 0 ), L"Stay alive" ) );
	for (int i = 0; i < MAX + 6; ++i)
	{
		wchar_t line[64];
		swprintf( line, 64, L"MISSION OBJECTIVE: \n Goal %d", i );
		CHECK( add( log, line, 100 + (unsigned)i, SEC ) >= 0 );
	}
	CHECK( log.count == MAX && openCount( log ) == 1 && is( log, pick( log, K_MISSION, 0 ), L"Goal 29" ) );

	// her line over the list
	char said[96];
	herLine( said, sizeof( said ), "Boss", 0, 0 );
	CHECK( strcmp( said, "No orders yet, Boss. I keep the log." ) == 0 );
	herLine( said, sizeof( said ), "Boss", 1, 3 );
	CHECK( strcmp( said, "One job left, Boss. Click a line and I show you where." ) == 0 );
	herLine( said, sizeof( said ), "General", 3, 3 );
	CHECK( strcmp( said, "3 jobs open, General. Click a line and I show you where." ) == 0 );
	herLine( said, sizeof( said ), "Commander", 0, 2 );
	CHECK( strcmp( said, "All done, Commander. Nothing left on the list." ) == 0 );
	char small[8];
	herLine( small, sizeof( small ), "Commander", 0, 2 );
	CHECK( strlen( small ) == 7 );

	if (s_failed == 0)
		printf( "GXObjectives.h: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
