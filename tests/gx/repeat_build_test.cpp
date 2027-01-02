// Host test for the rules of repeat production. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\repeat_build_test.cpp && repeat_build_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXRepeatBuild.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRepeatBuild;

int main()
{
	// the click: Alt alone, the switch on, never in a network match
	CHECK( clickToggles( true, false, true, false, false ) );
	CHECK( !clickToggles( false, false, true, false, false ) );		// switched off in GXHud.ini
	CHECK( !clickToggles( true, true, true, false, false ) );			// network match
	CHECK( !clickToggles( true, false, false, false, false ) );		// a plain click orders one
	CHECK( !clickToggles( true, false, true, true, false ) );			// Shift is the batch key
	CHECK( !clickToggles( true, false, true, false, true ) );			// Ctrl too

	// the order: only the one number, and a production ID of an old replay is never it
	CHECK( orderToggles( TOGGLE, false ) );
	CHECK( !orderToggles( TOGGLE, true ) );
	CHECK( !orderToggles( 0, false ) );
	CHECK( !orderToggles( 1, false ) );
	CHECK( !orderToggles( 2147483647, false ) );
	CHECK( TOGGLE < 0 );

	// whose turn: each factory once in LOOK_EVERY frames, two neighbours never in the same frame
	int looks = 0;
	for( unsigned f = 100; f < 100 + LOOK_EVERY; ++f )
		looks += looksNow( f, 7 ) ? 1 : 0;
	CHECK( looks == 1 );
	for( unsigned f = 0; f < 64; ++f )
		CHECK( !( looksNow( f, 7 ) && looksNow( f, 8 ) ) );

	// one unit on the list
	CHECK( step( 0, true, true ) == ORDER );			// none left: one more
	CHECK( step( 1, true, true ) == WAIT );				// one is still being made
	CHECK( step( 3, true, false ) == WAIT );
	CHECK( step( 0, true, false ) == WAIT );			// no money, a full queue, no parking place: it waits
	CHECK( step( 0, false, true ) == FORGET );		// a script took the unit away
	CHECK( step( 2, false, false ) == FORGET );

	// the list
	int list[MAX_KINDS] = { 0 };
	int count = 0;
	bool on = false;
	count = toggle( list, count, 5, &on );
	CHECK( count == 1 && on && list[0] == 5 );
	count = toggle( list, count, 8, &on );
	CHECK( count == 2 && on && list[1] == 8 );
	count = toggle( list, count, 5, &on );				// again: off, the rest moves up
	CHECK( count == 1 && !on && list[0] == 8 );
	count = forget( list, count, 99 );						// not on the list: nothing happens
	CHECK( count == 1 && list[0] == 8 );
	count = forget( list, count, 8 );
	CHECK( count == 0 );
	count = forget( list, count, 8 );							// an empty list
	CHECK( count == 0 );

	// a full list takes no more, and says so
	for( int i = 0; i < MAX_KINDS; ++i )
		count = toggle( list, count, 100 + i, &on );
	CHECK( count == MAX_KINDS && on );
	count = toggle( list, count, 500, &on );
	CHECK( count == MAX_KINDS && !on );
	for( int i = 0; i < MAX_KINDS; ++i )
		CHECK( list[i] == 100 + i );
	count = toggle( list, count, 100 + MAX_KINDS - 1, &on );		// the last one off
	CHECK( count == MAX_KINDS - 1 && !on );
	count = toggle( list, count, 100, &on );										// the first one off
	CHECK( count == MAX_KINDS - 2 && !on && list[0] == 101 );

	if( s_failed == 0 )
		printf( "repeat_build_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
