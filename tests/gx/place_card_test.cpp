// Host test for the rules of the placement card. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\place_card_test.cpp && place_card_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXPlaceCard.h"

#include <cstdio>
#include <cwchar>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXPlaceCardRule;

int main()
{
	const Power now = { 10, 7 };
	CHECK( spare( now ) == 3 );

	const Power plant = after( now, 5 );			// a power plant
	CHECK( plant.make == 15 && plant.use == 7 && spare( plant ) == 8 );
	const Power user = after( now, -3 );			// uses all that is left
	CHECK( user.make == 10 && user.use == 10 && spare( user ) == 0 );
	const Power greedy = after( now, -5 );
	CHECK( spare( greedy ) == -2 );
	const Power same = after( now, 0 );
	CHECK( same.make == 10 && same.use == 7 );

	CHECK( powerLine( 5 ) && powerLine( -1 ) && !powerLine( 0 ) );
	CHECK( powerMood( plant ) == GOOD );
	CHECK( powerMood( user ) == WARN );
	CHECK( powerMood( greedy ) == BAD );

	wchar_t text[16];
	signedNumber( text, 16, 12 );
	CHECK( wcscmp( text, L"+12" ) == 0 );
	signedNumber( text, 16, 0 );
	CHECK( wcscmp( text, L"0" ) == 0 );
	signedNumber( text, 16, -3 );
	CHECK( wcscmp( text, L"-3" ) == 0 );

	CHECK( covers( 30.0f, 40.0f, 50.0f ) );		// on the edge
	CHECK( !covers( 30.0f, 40.0f, 49.0f ) );
	CHECK( covers( 0.0f, 0.0f, 1.0f ) );
	CHECK( !covers( 0.0f, 0.0f, 0.0f ) );			// no weapon for that kind of target
	CHECK( covers( -30.0f, -40.0f, 50.0f ) );

	const Cover none = { 0, 0 }, groundOnly = { 3, 0 }, airOnly = { 0, 1 }, both = { 2, 1 };
	CHECK( coverMood( none ) == WARN && coverMood( groundOnly ) == WARN && coverMood( airOnly ) == WARN );
	CHECK( coverMood( both ) == GOOD );
	CHECK( worst( GOOD, WARN ) == WARN && worst( BAD, WARN ) == BAD && worst( GOOD, GOOD ) == GOOD );

	State st = { true, false, { 1, 1 }, 1000 };
	CHECK( !fresh( st, 1010 ) );							// nothing counted
	st.have = true;
	CHECK( fresh( st, 1010 ) && fresh( st, 1299 ) && !fresh( st, 1300 ) );

	if( s_failed == 0 )
		printf( "place_card_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
