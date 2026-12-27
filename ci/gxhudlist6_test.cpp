// Fork only: a stand-alone test of GameClient/GXSelectKeys.h (the select buttons and the "!"). Not part of Generals Vanguard and
// never in a pull request. Built and run by .github/workflows/test-hud-list-4.yml against any branch that has it.

#include "GameClient/GXSelectKeys.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

using namespace GXSelectKeys;

int main()
{
	CHECK( face( 0, 0 ) == DARK && face( 4, 0 ) == PLAIN && face( 4, 1 ) == LIT );
	{
		const unsigned ids[] = { 3, 7, 20 };
		CHECK( next( ids, 3, 0 ) == 0 && next( ids, 3, 3 ) == 1 && next( ids, 3, 7 ) == 2 && next( ids, 3, 20 ) == 0 );
		CHECK( next( ids, 3, 5 ) == 1 );		// the last one got its order and left the list: on to the one after it
		CHECK( next( ids, 3, 900 ) == 0 && next( ids, 0, 3 ) == -1 );
	}
	{
		// the bar at 2560 x 1600
		const Spot command = { 794, 1340, 972, 260 }, options = { 812, 1370, 72, 50 }, worker = { 812, 1425, 72, 50 }, beacon = { 812, 1534, 72, 50 };
		const Spot p = column( command, options.y, 72, 50, 55, 10, 2164 );
		CHECK( p.x == 1766 && p.w == 92 && p.y == 1360 && p.y + p.h == 1600 );
		for (int i = 0; i < COLUMN; ++i)
		{
			const Spot k = columnKey( p, i, 72, 50, 55, 10 );
			CHECK( k.x >= p.x && k.x + k.w <= p.x + p.w && k.y >= p.y && k.y + k.h <= p.y + p.h && k.y == options.y + i * 55 );
		}
		CHECK( column( command, options.y, 72, 50, 55, 10, 1850 ).w == 0 );		// the unit panel is in the way
		CHECK( column( command, options.y, 72, 50, 90, 10, 2164 ).w == 0 );		// too tall
		CHECK( column( command, options.y, 72, 50, 40, 10, 2164 ).w == 0 );		// they would lie over each other
		const Spot a = alertKey( options, worker, beacon );
		CHECK( a.x == 812 && a.w == 72 && a.y == 1480 && a.y + a.h <= beacon.y );
		const Spot near_ = { 812, 1500, 72, 50 }, none = { 0, 0, 0, 0 };
		CHECK( alertKey( options, worker, near_ ).w == 0 && alertKey( options, worker, none ).w == 72 && alertKey( options, none, beacon ).w == 0 );
	}
	// every picture: something is drawn, it keeps off the edge, and the three states differ
	const int size[][2] = { { 72, 50 }, { 48, 33 }, { 36, 36 }, { 108, 75 } };
	const Rgb under = { 1, 2, 3 };
	for (int k = 0; k < KEYS; ++k)
		for (const int *s : { size[0], size[1], size[2], size[3] })
		{
			const int w = s[0], h = s[1];
			int full = 0;
			for (int y = 0; y < h; ++y)
				for (int x = 0; x < w; ++x)
				{
					const int c = cover( (Key)k, x, y, w, h );
					CHECK( c >= 0 && c <= 16 );
					CHECK( c == 0 || ( x > 1 && y > 1 && x < w - 2 && y < h - 2 ) );
					full += c == 16 ? 1 : 0;
					for (int f = 0; f < FACES; ++f)
					{
						const Rgb p = pixel( (Key)k, (Face)f, x, y, w, h, under );
						CHECK( p.r >= 0 && p.r < 256 && p.g >= 0 && p.g < 256 && p.b >= 0 && p.b < 256 );
					}
				}
			CHECK( full > w * h / 60 && full < w * h / 2 );
			CHECK( pixel( (Key)k, LIT, 0, 0, w, h, under ).b == 3 );
			CHECK( pixel( (Key)k, LIT, 4, h / 2, w, h, under ).g > pixel( (Key)k, DARK, 4, h / 2, w, h, under ).g );
		}
	// the four kinds do not look the same
	for (int a = 0; a < KEYS; ++a)
		for (int b = a + 1; b < KEYS; ++b)
		{
			int other = 0;
			for (int y = 0; y < 50; ++y)
				for (int x = 0; x < 72; ++x)
					other += cover( (Key)a, x, y, 72, 50 ) != cover( (Key)b, x, y, 72, 50 ) ? 1 : 0;
			CHECK( other > 200 );
		}
	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed != 0;
}
