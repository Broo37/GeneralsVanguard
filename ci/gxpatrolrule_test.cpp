// Checks of GameLogic/GXPatrolRule.h on its own (test-patrol-rule.yml). Not part of Generals Vanguard.

#include "GameLogic/GXPatrolRule.h"

#include <cstdio>

using namespace GXPatrolRule;

struct P { float x, y, z; };
typedef std::vector<P> Route;

static int s_failed = 0;
#define CHECK( what ) do { if (!( what )) { ++s_failed; std::printf( "line %d: %s\n", __LINE__, #what ); } } while (0)

static bool is( const Route &a, const Route &b )
{
	if (a.size() != b.size())
		return false;
	for (size_t i = 0; i < a.size(); ++i)
		if (!same( a[i], b[i] ))
			return false;
	return true;
}

int main()
{
	const P A = { 100, 100, 5 }, B = { 400, 100, 6 }, C = { 400, 400, 7 }, nearA = { 130, 130, 9 }, farA = { 140, 140, 5 };

	// which click closes it
	CHECK( closes( Route{ A, B }, A ) );
	CHECK( closes( Route{ A, B, C }, nearA ) );
	CHECK( !closes( Route{ A, B, C }, farA ) );
	CHECK( !closes( Route{ A, B, C }, B ) );
	CHECK( !closes( Route{ A, B, C }, C ) );
	CHECK( !closes( Route{ A }, A ) );
	CHECK( !closes( Route{}, A ) );
	CHECK( !closes( Route{ A, nearA }, A ) );		// leads nowhere
	CHECK( closes( Route{ A, nearA, B }, A ) );

	// the round starts at the point the unit is heading for
	CHECK( is( makeRing( Route{ A, B, C }, 0 ), Route{ A, B, C, A } ) );
	CHECK( is( makeRing( Route{ A, B, C }, 1 ), Route{ B, C, A, B } ) );
	CHECK( is( makeRing( Route{ A, B, C }, 2 ), Route{ C, A, B, C } ) );
	CHECK( is( makeRing( Route{ A, B, C }, -1 ), Route{ A, B, C, A } ) );
	CHECK( is( makeRing( Route{ A, B, C }, 3 ), Route{ A, B, C, A } ) );
	CHECK( is( makeRing( Route{ A, B }, 1 ), Route{ B, A, B } ) );
	CHECK( is( makeRing( Route{ A, B, B, C, A }, 0 ), Route{ A, B, C, A } ) );	// nothing twice in a row
	CHECK( makeRing( Route{}, 0 ).empty() );

	// what counts as a patrol
	CHECK( isRing( Route{ A, B, A } ) );
	CHECK( !isRing( Route{ A, B, C } ) );
	CHECK( !isRing( Route{ A, B, nearA } ) );
	CHECK( !isRing( Route{ A, A } ) );
	CHECK( !isRing( Route{} ) );

	// round and round, also with a point that is passed twice in one round
	for (const Route &route : { Route{ A, B }, Route{ A, B, C }, Route{ A, B, C, B } })
	{
		Route ring = makeRing( route, 1 );
		for (size_t step = 0; step < 3 * route.size(); ++step)
		{
			CHECK( isRing( ring ) );
			CHECK( ring.size() == route.size() + 1 );
			CHECK( same( ring.front(), route[( step + 1 ) % route.size()] ) );
			advance( ring );
		}
		CHECK( is( ring, makeRing( route, 1 ) ) );
	}

	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
