// Host test for the rules of the two keys that send units to the nearest building or repair. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\send_nearest_test.cpp && send_nearest_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXSendNearest.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXSendNearest;

static int count( const std::vector<int> &goes, int place )
{
	int n = 0;
	for (int g : goes)
		n += g == place ? 1 : 0;
	return n;
}

int main()
{
	const auto all = []( size_t, size_t ) { return true; };
	const std::vector<Unit> ten( 10, Unit{ 0.0f, 0.0f } );

	// one house with room for five: five go, five stay
	std::vector<int> g = assign( ten, { Place{ 100.0f, 0.0f, 5, 0 } }, HOUSE_REACH, HOUSE_CROWD, all );
	CHECK( count( g, 0 ) == 5 && count( g, -1 ) == 5 );

	// two houses about as near: they share
	g = assign( ten, { Place{ 100.0f, 0.0f, 10, 0 }, Place{ -110.0f, 0.0f, 10, 0 } }, HOUSE_REACH, HOUSE_CROWD, all );
	CHECK( count( g, 0 ) == 5 && count( g, 1 ) == 5 );

	// a far house only takes who finds no room near by
	g = assign( ten, { Place{ 50.0f, 0.0f, 8, 0 }, Place{ 500.0f, 0.0f, 8, 0 } }, HOUSE_REACH, HOUSE_CROWD, all );
	CHECK( count( g, 0 ) == 8 && count( g, 1 ) == 2 );

	// out of reach, no limit, full, nobody, nowhere
	CHECK( count( assign( ten, { Place{ 601.0f, 0.0f, 9, 0 } }, HOUSE_REACH, HOUSE_CROWD, all ), -1 ) == 10 );
	CHECK( count( assign( ten, { Place{ 9000.0f, 0.0f, -1, 0 } }, 0.0f, REPAIR_CROWD, all ), 0 ) == 10 );
	CHECK( count( assign( ten, { Place{ 1.0f, 0.0f, 0, 0 } }, 0.0f, REPAIR_CROWD, all ), -1 ) == 10 );
	CHECK( assign( {}, { Place{ 1.0f, 0.0f, 1, 0 } }, 0.0f, 0.0f, all ).empty() );
	CHECK( count( assign( ten, {}, 0.0f, 0.0f, all ), -1 ) == 10 );

	// each to what takes it: soldiers (0, 1) to the Barracks, tanks (2, 3) to the War Factory
	g = assign( { Unit{ 0, 0 }, Unit{ 10, 0 }, Unit{ 20, 0 }, Unit{ 30, 0 } }, { Place{ 0, 50, -1, 0 }, Place{ 900, 0, -1, 0 } }, 0.0f, REPAIR_CROWD,
		[]( size_t u, size_t p ) { return ( u < 2 ) == ( p == 0 ); } );
	CHECK( g[0] == 0 && g[1] == 0 && g[2] == 1 && g[3] == 1 );

	// two places that repair: the second tank takes the free one, and a line that is already there counts
	g = assign( { Unit{ 0, 0 }, Unit{ 5, 0 } }, { Place{ 100, 0, -1, 0 }, Place{ 200, 0, -1, 0 } }, 0.0f, REPAIR_CROWD, all );
	CHECK( count( g, 0 ) == 1 && count( g, 1 ) == 1 );
	g = assign( { Unit{ 0, 0 } }, { Place{ 100, 0, -1, 3 }, Place{ 200, 0, -1, 0 } }, 0.0f, REPAIR_CROWD, all );
	CHECK( g[0] == 1 );

	// who is hurt: a scratch does not pull a unit away next to one that burns, but alone it does
	CHECK( hurt( { 1.0f, 0.95f, 0.5f } ) == std::vector<bool>( { false, false, true } ) );
	CHECK( hurt( { 1.0f, 0.95f } ) == std::vector<bool>( { false, true } ) );
	CHECK( hurt( { 1.0f } ) == std::vector<bool>( { false } ) );
	CHECK( hurt( {} ).empty() );

	if (s_failed == 0)
		printf( "all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
