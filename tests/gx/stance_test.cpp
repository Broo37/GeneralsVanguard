// Host test for the rules of the unit stances. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\stance_test.cpp && stance_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXStanceRule.h"

#include <cstdio>
#include <cwchar>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXStanceRule;

int main()
{
	CHECK( valid( FREE ) && valid( STAND ) && valid( HOLD ) );
	CHECK( !valid( -1 ) && !valid( STANCES ) && !valid( 99 ) );

	CHECK( takesTargets( FREE ) && takesTargets( STAND ) && !takesTargets( HOLD ) );
	CHECK( goesAfterAttackers( FREE ) && !goesAfterAttackers( STAND ) && !goesAfterAttackers( HOLD ) );

	CHECK( wcscmp( name( FREE ), L"Free fire" ) == 0 );
	CHECK( wcscmp( name( STAND ), L"Stand ground" ) == 0 );
	CHECK( wcscmp( name( HOLD ), L"Hold fire" ) == 0 );
	CHECK( wcscmp( shortName( HOLD ), L"HOLD FIRE" ) == 0 );

	const int none[STANCES] = { 0, 0, 0 };
	const int allFree[STANCES] = { 7, 0, 0 };
	const int allHold[STANCES] = { 0, 0, 2 };
	const int two[STANCES] = { 3, 1, 0 };
	const int three[STANCES] = { 1, 1, 1 };
	CHECK( shown( none ) == SHOW_NONE );
	CHECK( shown( allFree ) == FREE );
	CHECK( shown( allHold ) == HOLD );
	CHECK( shown( two ) == SHOW_MIXED );
	CHECK( shown( three ) == SHOW_MIXED );

	if (s_failed == 0)
		printf( "stance_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
