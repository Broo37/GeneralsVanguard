// Host test for what a neutral building is. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\neutral_rule_test.cpp && neutral_rule_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameLogic/GXNeutralRule.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXNeutralRule;

int main()
{
	Facts derrick;
	derrick.structure = derrick.tech = derrick.capturable = true;
	CHECK( counts( derrick ) && isTech( derrick ) );

	Facts house;
	house.structure = house.garrison = true;
	CHECK( counts( house ) && !isTech( house ) );

	Facts bunker = house;						// a side's own
	bunker.faction = true;
	CHECK( !counts( bunker ) );
	Facts platform = derrick;				// a tech building that soldiers can enter too, sold under a side's name
	platform.garrison = platform.faction = true;
	CHECK( counts( platform ) && isTech( platform ) );

	Facts statue;										// a structure nobody can use
	statue.structure = true;
	CHECK( !counts( statue ) );
	Facts sealed = derrick;
	sealed.capturable = false;
	CHECK( !counts( sealed ) && !isTech( sealed ) );
	Facts pile = house;
	pile.never = true;
	CHECK( !counts( pile ) );
	Facts truck = house;						// soldiers go in, but it drives
	truck.structure = false;
	CHECK( !counts( truck ) );
	CHECK( !counts( Facts() ) );

	printf( s_failed == 0 ? "neutral_rule_test: all OK\n" : "neutral_rule_test: %d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
