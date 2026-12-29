// Stand-alone test of the symbols on the build tabs (GameClient/GXTabSymbols.h). It prints them too, 24 pixels high.
#include "GameClient/GXTabSymbols.h"
#include <cstdio>
#include <string>

static int s_failed = 0;
#define CHECK( e ) do { if (!( e )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #e ); } } while (0)

int main()
{
	CHECK( GXTabSymbols::picture( 0, 3 ).runs.empty() );
	for (int h = 10; h <= 48; ++h)
		for (int tab = 0; tab < GXBuildTabs::TABS; ++tab)
		{
			const GXTabSymbols::Picture p = GXTabSymbols::picture( tab, h );
			CHECK( !p.runs.empty() && p.w * 10 >= h * 9 && p.w <= h * 2 );		// broad enough to see, never broader than its tab
			std::vector<int> seen( (size_t)( p.w * h ), 0 );
			int first = h, last = -1, left = p.w, right = -1, strong = 0;
			for (const GXTabSymbols::Run &r : p.runs)
			{
				CHECK( r.w > 0 && r.x >= 0 && r.y >= 0 && r.x + r.w <= p.w && r.y < h && r.alpha > 0 && r.alpha <= 255 );
				for (int i = 0; i < r.w; ++i)
					CHECK( ++seen[(size_t)( r.y * p.w + r.x + i )] == 1 );		// no spot painted twice
				first = r.y < first ? r.y : first;
				last = r.y > last ? r.y : last;
				left = r.x < left ? r.x : left;
				right = r.x + r.w > right ? r.x + r.w : right;
				strong += r.alpha == 255 ? r.w : 0;
			}
			const int lower = tab == GXBuildTabs::VEHICLES ? h - GXTabSymbols::tall( GXTabSymbols::TANK, h ) : 0;		// the tank is the low one, on the same foot
			CHECK( first >= lower && first <= lower + 1 && last >= h - 2 && left <= 1 && right >= p.w - 2 );		// it fills its place
			CHECK( strong * 6 > h * h && p.runs.size() < 700 );
			if (h == 24)
			{
				for (int y = 0; y < h; ++y)
				{
					std::string line( (size_t)p.w, '.' );
					for (const GXTabSymbols::Run &r : p.runs)
						for (int i = 0; r.y == y && i < r.w; ++i)
							line[(size_t)( r.x + i )] = r.alpha > 200 ? '#' : r.alpha > 100 ? '+' : '-';
					std::printf( "%s\n", line.c_str() );
				}
				std::printf( "%d runs, %d wide\n", (int)p.runs.size(), p.w );
			}
		}
	std::printf( "gxhudlist10: %d checks failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
