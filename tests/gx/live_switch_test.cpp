// Host test for the table behind Options > Battle looks. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\live_switch_test.cpp && live_switch_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXLiveSwitch.h"

#include <cstdio>
#include <cstring>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXLiveSwitch;

int main()
{
	// the table is whole: every row has its words, its normal value is one of its picks, no key twice
	for (int s = 0; s < COUNT; ++s)
	{
		CHECK( ROWS[s].key != nullptr && ROWS[s].key[0] != '\0' );
		CHECK( ROWS[s].label != nullptr && ROWS[s].tip != nullptr );
		CHECK( ROWS[s].needs >= 0 && ROWS[s].needs < COUNT );
		CHECK( ROWS[ROWS[s].needs].needs == ROWS[s].needs );		// one step only: what is needed needs nothing itself
		CHECK( ROWS[s].choices >= 0 && ROWS[s].choices <= MOST_CHOICES && ROWS[s].choices != 1 );
		CHECK( valueOf( s, pickOf( s, ROWS[s].normal ) ) == ROWS[s].normal );
		for (int i = 0; i < picks( s ); ++i)
			CHECK( pickOf( s, valueOf( s, i ) ) == i );		// written and read again: the same pick
		for (int i = 0; i < ROWS[s].choices; ++i)
			CHECK( ROWS[s].choice[i].name != nullptr );
		for (int t = s + 1; t < COUNT; ++t)
			CHECK( strcmp( ROWS[s].key, ROWS[t].key ) != 0 );
	}

	// the parts hold every row once, and none of them runs into the next one of its column
	CHECK( PARTS[0].first == 0 );
	for (int p = 0; p < PART_COUNT; ++p)
	{
		const int end = p + 1 < PART_COUNT ? (int)PARTS[p + 1].first : (int)COUNT;
		CHECK( end > PARTS[p].first && PARTS[p].column >= 0 && PARTS[p].column < 3 );
		const int below = PARTS[p].line + end - PARTS[p].first;
		for (int q = 0; q < PART_COUNT; ++q)
			if (q != p && PARTS[q].column == PARTS[p].column && PARTS[q].line > PARTS[p].line)
				CHECK( below < PARTS[q].line );		// one line free for the head
		CHECK( below <= SCREEN_LINE + 3 );
	}

	// numbers somebody wrote by hand
	CHECK( pickOf( TANK_DEATHS, 2 ) == 1 );			// 2 = on, with a log
	CHECK( pickOf( TANK_DEATHS, -1 ) == 1 );
	CHECK( pickOf( SHAKE, 80 ) == 2 && pickOf( SHAKE, 5000 ) == 3 && pickOf( SHAKE, -7 ) == 0 );
	CHECK( pickOf( FOG_EDGE, 2147483647 ) == 3 && pickOf( FOG_EDGE, -2147483647 - 1 ) == 0 );
	CHECK( valueOf( SHAKE, 99 ) == 200 && valueOf( SHAKE, -1 ) == 0 );

	// a click goes round
	CHECK( nextPick( SHAKE, 0 ) == 1 && nextPick( SHAKE, 3 ) == 0 );
	CHECK( nextPick( RAIN, 2 ) == 0 );
	CHECK( nextPick( NEW_FIRE, 1 ) == 0 );
	CHECK( pickOf( AIR_MARK, 3 ) == 0 && valueOf( AIR_MARK, 3 ) == 0 );		// the launcher's order, not that of the numbers

	// grey rows
	int picked[COUNT];
	for (int s = 0; s < COUNT; ++s)
		picked[s] = 1;
	for (int s = 0; s < COUNT; ++s)
		CHECK( counts( s, picked ) );
	picked[WIND] = picked[SUBTITLES] = picked[TIP_CARD] = picked[AIR_LINES] = 0;
	CHECK( counts( WIND, picked ) && counts( SUBTITLES, picked ) && counts( TIP_CARD, picked ) );		// it can be switched on again
	CHECK( !counts( SAND, picked ) && !counts( SUBTITLES_EVA, picked ) && !counts( TIP_GIRL, picked ) && !counts( TIP_SIZE, picked ) );
	CHECK( !counts( AIR_MARK, picked ) && counts( RAIN, picked ) && counts( SUBTITLE_BOX, picked ) );

	printf( s_failed == 0 ? "all checks passed\n" : "%d checks FAILED\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
