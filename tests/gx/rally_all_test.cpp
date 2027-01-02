// Host test for the rules of "one rally point for all factories". No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\rally_all_test.cpp && rally_all_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXRallyAll.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXRallyAll;

static Building barracks()
{
	Building b;
	b.own = b.autoRally = b.hasExit = b.barracks = true;
	return b;
}

int main()
{
	// what is a factory
	Building b = barracks();
	CHECK( isFactory( b ) );
	b.barracks = false;
	CHECK( !isFactory( b ) );				// a supply centre or a command centre: it has a rally point, but is no factory
	b.warFactory = true;
	CHECK( isFactory( b ) );
	b.warFactory = false;
	b.airfield = true;
	CHECK( isFactory( b ) );
	b = barracks();
	b.own = false;
	CHECK( !isFactory( b ) );
	b = barracks();
	b.underConstruction = true;
	CHECK( !isFactory( b ) );
	b = barracks();
	b.sold = true;
	CHECK( !isFactory( b ) );
	b = barracks();
	b.dead = true;
	CHECK( !isFactory( b ) );
	b = barracks();
	b.autoRally = false;
	CHECK( !isFactory( b ) );
	b = barracks();
	b.hasExit = false;
	CHECK( !isFactory( b ) );
	CHECK( !isFactory( Building() ) );
	b = barracks();
	b.barracks = false;
	b.factory = true;
	CHECK( isFactory( b ) );				// only FS_FACTORY: Chaos's airpads, bunkers and Advanced War Factory
	b.commandCenter = true;
	CHECK( !isFactory( b ) );				// Chaos's command centres carry FS_FACTORY too
	b.factory = false;
	b.warFactory = true;
	CHECK( !isFactory( b ) );				// a war factory that is also a command centre
	b = barracks();
	b.target = true;
	CHECK( !isFactory( b ) );				// Chaos's bunker that trains soldiers, and the rally point is on that very bunker

	// switch, Shift, network, replay, selected is a factory, factories owned
	CHECK( forAll( true, true, false, false, true, 6 ) );
	CHECK( forAll( true, true, false, false, true, 2 ) );
	CHECK( !forAll( true, true, false, false, true, 1 ) );			// only the selected one: the game's own order and line
	CHECK( !forAll( true, true, false, false, false, 6 ) );		// a supply centre is selected, or one under construction
	CHECK( !forAll( true, true, false, false, false, 0 ) );		// nothing owned
	CHECK( !forAll( false, true, false, false, true, 6 ) );		// switched off
	CHECK( !forAll( true, false, false, false, true, 6 ) );		// without Shift
	CHECK( !forAll( true, true, true, false, true, 6 ) );			// a network match
	CHECK( !forAll( true, true, false, true, true, 6 ) );			// a replay

	// three orders of one lot, one has no path: told once, after the last
	Lots lots;
	int set = -1, noPath = -1;
	lots.sent( { 11, 12, 13 }, 100.0f, 200.0f, 50 );
	CHECK( lots.result( 11, 100.0f, 200.0f, 51, true ) );
	CHECK( !lots.ran( 11, 100.0f, 200.0f, 51, &set, &noPath ) );
	CHECK( lots.result( 12, 100.0f, 200.0f, 51, false ) );
	CHECK( !lots.ran( 12, 100.0f, 200.0f, 51, &set, &noPath ) );
	CHECK( lots.result( 13, 100.0f, 200.0f, 51, true ) );
	CHECK( lots.ran( 13, 100.0f, 200.0f, 51, &set, &noPath ) );
	CHECK( set == 2 && noPath == 1 );
	CHECK( !lots.result( 11, 100.0f, 200.0f, 51, true ) );			// the lot is over: the next order tells for itself
	CHECK( !lots.ran( 11, 100.0f, 200.0f, 51, &set, &noPath ) );

	// an order that is not of the lot: another building, another spot
	lots.sent( { 11, 12 }, 1.0f, 2.0f, 60 );
	CHECK( !lots.result( 14, 1.0f, 2.0f, 60, true ) );
	CHECK( !lots.result( 11, 1.0f, 3.0f, 60, true ) );
	CHECK( !lots.ran( 11, 1.0f, 3.0f, 60, &set, &noPath ) );

	// a building that is gone when its order runs has no result, and the line still comes
	CHECK( lots.result( 11, 1.0f, 2.0f, 60, true ) );
	CHECK( !lots.ran( 11, 1.0f, 2.0f, 60, &set, &noPath ) );
	CHECK( lots.ran( 12, 1.0f, 2.0f, 60, &set, &noPath ) );
	CHECK( set == 1 && noPath == 0 );

	// several have no path; two lots before logic runs (the game is paused), also on the same spot
	lots.sent( { 11, 12 }, 1.0f, 2.0f, 70 );
	lots.sent( { 11, 12 }, 5.0f, 6.0f, 70 );
	lots.sent( { 11, 12 }, 5.0f, 6.0f, 70 );
	int told = 0;
	const float spots[3][2] = { { 1.0f, 2.0f }, { 5.0f, 6.0f }, { 5.0f, 6.0f } };
	for( const float *s : { spots[0], spots[1], spots[2] } )
		for( unsigned id : { 11u, 12u } )
		{
			CHECK( lots.result( id, s[0], s[1], 71, false ) );
			if( lots.ran( id, s[0], s[1], 71, &set, &noPath ) )
			{
				++told;
				CHECK( set == 0 && noPath == 2 );
			}
		}
	CHECK( told == 3 );

	// orders that never ran (the match ended) hold nothing back later, nor after an older save was loaded
	lots.sent( { 11, 12 }, 1.0f, 2.0f, 500 );
	CHECK( !lots.result( 11, 1.0f, 2.0f, 500 + KEEP_FRAMES + 1, true ) );
	lots.sent( { 11, 12 }, 1.0f, 2.0f, 500 );
	CHECK( !lots.result( 11, 1.0f, 2.0f, 20, true ) );

	// the line
	CHECK( line( 6, 0 ) == L"Rally point set for 6 factories" );
	CHECK( line( 5, 1 ) == L"Rally point set for 5 factories, 1 cannot reach it" );
	CHECK( line( 1, 3 ) == L"Rally point set for 1 factory, 3 cannot reach it" );
	CHECK( line( 1, 0 ) == L"Rally point set for 1 factory" );
	CHECK( line( 0, 4 ).empty() );		// none can: the game's own line

	if( s_failed == 0 )
		printf( "rally_all_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
