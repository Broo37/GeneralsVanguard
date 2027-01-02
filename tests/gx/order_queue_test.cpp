// Rules of the order queue (Common/GXOrderQueue.h).
#include "Common/GXOrderQueue.h"
#include <cstdio>

using namespace GXOrderQueue;

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	// all free: on, whatever they did
	CHECK( goesOn( 1, 1, false, 0, 360 ) );
	CHECK( goesOn( 5, 5, false, 0, 360 ) );
	// nobody left, nobody free
	CHECK( !goesOn( 0, 0, true, 999, 360 ) );
	CHECK( !goesOn( 5, 0, true, 999, 360 ) );
	// a walk: most are there, the rest gets its time and no more
	CHECK( !goesOn( 5, 3, true, 359, 360 ) );
	CHECK( goesOn( 5, 3, true, 360, 360 ) );
	CHECK( !goesOn( 5, 2, true, 999, 360 ) );
	CHECK( goesOn( 2, 1, true, 360, 360 ) );
	// a fight is never cut short
	CHECK( !goesOn( 5, 4, false, 99999, 360 ) );

	CHECK( !full( MOST_PER_UNIT - 1 ) );
	CHECK( full( MOST_PER_UNIT ) );

	if( s_failed == 0 )
		std::printf( "order_queue_test: all passed\n" );
	return s_failed != 0;
}
