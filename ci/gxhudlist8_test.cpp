// Stand-alone test of GameClient/GXRankRing.h: the ring round the medal and the unit box in the gauge's place.
#include "GameClient/GXRankRing.h"
#include <cstdio>
#include <map>
#include <utility>

static int s_failed = 0;
#define CHECK( e ) do { if (!( e )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #e ); } } while (0)

using namespace GXRankRing;

int main()
{
	// the way to the next rank
	CHECK( progress( 0, 0, 800 ) == 0 && progress( 400, 0, 800 ) == 500 && progress( 799, 0, 800 ) == 998 );
	CHECK( progress( 800, 800, 1500 ) == 0 && progress( 1150, 800, 1500 ) == 500 );
	CHECK( progress( 85329, 80000, -1 ) == FULL && progress( 0, 0, 0 ) == FULL );		// the top rank
	CHECK( progress( 5, 10, 20 ) == 0 && progress( 30, 10, 20 ) == FULL && progress( 5, 20, 20 ) == 0 );
	CHECK( progress( 2000000000, 1, 2147483647 ) == 931 );		// no overflow

	for (int size = 4; size <= 80; ++size)
	{
		const int thick = size / 10 < 2 ? 2 : size / 10;
		int before = -1;
		for (int part = 0; part <= FULL; part += 125)
		{
			const std::vector<Run> runs = ring( size, thick, part );
			std::map<std::pair<int, int>, int> seen;
			int done = 0, all = 0;
			for (const Run &r : runs)
			{
				CHECK( r.w > 0 && r.x >= 0 && r.y >= 0 && r.x + r.w <= size && r.y < size && r.alpha > 0 && r.alpha <= 255 );
				for (int i = 0; i < r.w; ++i)
					CHECK( ++seen[std::make_pair( r.x + i, r.y )] == 1 );		// no spot painted twice
				all += r.w;
				done += r.done ? r.w : 0;
			}
			CHECK( done >= before && ( part != 0 || done == 0 ) && ( part != FULL || done == all ) );
			before = done;
			if (size >= 20)
				CHECK( done * 1000 >= all * ( part - 60 ) && done * 1000 <= all * ( part + 60 ) );
		}
	}
	// a quarter is the top right one
	for (const Run &r : ring( 34, 3, 250 ))
		if (r.done)
			CHECK( r.x + r.w > 17 && r.y <= 17 );
	CHECK( ring( 3, 1, 500 ).empty() && ring( 20, 0, 500 ).empty() );

	// Control Bar Pro at 1920 x 1080: the box ends at 1871, the gauge stands at 1875 to 1911
	CHECK( slide( 1871, 1875, 1911 ) == 40 && slide( 1871, 1500, 1540 ) == 0 && slide( 1871, 1871, 1871 ) == 0 );

	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
