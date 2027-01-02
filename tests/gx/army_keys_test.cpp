// Host test for the rules of the three army keys. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\army_keys_test.cpp && army_keys_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXArmyKeys.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXArmyKeysRule;

int main()
{
	bool again = true;
	std::vector<Unit> units;
	CHECK( groups( units ).empty() );
	CHECK( next( groups( units ), units, &again ) == -1 && !again );

	// two stand together, a chain of three is one group though its ends are far apart, one stands alone
	units = { { 0, 0, false }, { 100, 0, false }, { 1000, 0, false }, { 1140, 0, false }, { 1280, 0, false }, { 5000, 5000, false } };
	std::vector<Group> all = groups( units );
	CHECK( all.size() == 3 );
	CHECK( all[0].size() == 2 && all[1].size() == 3 && all[2].size() == 1 );
	CHECK( middle( all[1], units ) == 3 );
	CHECK( middle( all[2], units ) == 5 );

	// biggest first, then the next one, then round again
	CHECK( next( all, units, &again ) == 1 && !again );
	units[2].seen = units[3].seen = units[4].seen = true;
	CHECK( next( all, units, &again ) == 0 && !again );
	units[0].seen = units[1].seen = true;
	CHECK( next( all, units, &again ) == 2 && !again );
	units[5].seen = true;
	CHECK( next( all, units, &again ) == 1 && again );

	// one newcomer does not bring a seen group back, a majority does
	units[2].seen = false;
	CHECK( seen( all[1], units ) );
	units[3].seen = false;
	CHECK( !seen( all[1], units ) );

	// the edge of LINK
	units = { { 0, 0, false }, { LINK, 0, false }, { 2 * LINK + 1, 0, false } };
	CHECK( groups( units ).size() == 2 );

	// damaged before scratched, scratched only when nobody is worse
	CHECK( hurt( {} ).empty() );
	CHECK( hurt( { 1.0f, 0.9f, 0.5f } ) == std::vector<bool>( { false, false, true } ) );
	CHECK( hurt( { 1.0f, 0.9f } ) == std::vector<bool>( { false, true } ) );
	CHECK( hurt( { 1.0f, 1.0f } ) == std::vector<bool>( { false, false } ) );
	CHECK( hurt( { HURT, 0.1f } ) == std::vector<bool>( { false, true } ) );

	CHECK( nextStance( 0, 3 ) == 1 && nextStance( 1, 3 ) == 2 && nextStance( 2, 3 ) == 0 );
	CHECK( nextStance( -1, 3 ) == 0 );		// mixed

	if (s_failed == 0)
		printf( "army_keys_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
