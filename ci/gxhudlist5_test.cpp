// Fork only: a stand-alone test of GameClient/GXPowersGrid.h and GXWeaponPictures.h (the General's powers as a block, the
// superweapon countdowns as pictures). Not part of Generals Vanguard and never in a pull request. Built and run by
// .github/workflows/test-hud-list-4.yml against any branch that has them.

#include "GameClient/GXPowersGrid.h"
#include "GameClient/GXWeaponPictures.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

int main()
{
	{
		using namespace GXPowersGrid;
		const int w = 100, h = 80, gap = 7;
		CHECK( grid( 0, w, h, gap, 1000 ).rows == 0 && grid( 0, w, h, gap, 1000 ).w == 0 && grid( 0, w, h, gap, 1000 ).h == 0 );
		CHECK( grid( -3, w, h, gap, 1000 ).h == 0 );
		CHECK( grid( 1, w, h, gap, 1000 ).w == w && grid( 1, w, h, gap, 1000 ).h == h );
		CHECK( grid( 11, w, h, gap, 1000 ).cols == 3 && grid( 11, w, h, gap, 1000 ).rows == 4 );
		CHECK( grid( 11, w, h, gap, 200 ).cols == 6 );		// two rows fit
		CHECK( grid( 22, w, h, gap, 0 ).cols == MOST_COLUMNS );		// no room at all: it ends
		for (int n = 1; n <= 22; ++n)
			for (int room = 0; room <= 900; room += 90)
			{
				const Grid g = grid( n, w, h, gap, room );
				CHECK( cellX( g, 0 ) == g.w - w && cellY( g, 0 ) == g.h - h );
				for (int i = 0; i < n; ++i)
				{
					const int x = cellX( g, i ), y = cellY( g, i );
					CHECK( x >= 0 && x + w <= g.w && y >= 0 && y + h <= g.h );		// the parent window holds it: it takes clicks
					for (int j = 0; j < i; ++j)
					{
						const int x2 = cellX( g, j ), y2 = cellY( g, j );
						CHECK( x + w <= x2 || x2 + w <= x || y + h <= y2 || y2 + h <= y );
					}
				}
			}
		{
			const int rank[] = { 0, 1, 3, 2, 3 };		// the third button's power came last, twice
			CHECK( place( rank, 5, 0 ) == 0 && place( rank, 5, 1 ) == 1 && place( rank, 5, 2 ) == 3 && place( rank, 5, 3 ) == 2 && place( rank, 5, 4 ) == 4 );
		}
		// a new power moves none of the others: same distance from the corner
		const Grid a = grid( 7, w, h, gap, 1000 ), b = grid( 10, w, h, gap, 1000 );
		for (int i = 0; i < 7; ++i)
			CHECK( a.w - cellX( a, i ) == b.w - cellX( b, i ) && a.h - cellY( a, i ) == b.h - cellY( b, i ) );
	}
	{
		using namespace GXWeaponPictures;
		CHECK( shown( 12 ) == 12 && shown( 13 ) == 11 && places( 13 ) == 12 && places( 0 ) == 0 );
		CHECK( rows( 0 ) == 0 && rows( 6 ) == 1 && rows( 7 ) == 2 && rows( 40 ) == 2 );
		CHECK( height( 0, 46, 5 ) == 0 && height( 1, 46, 5 ) == 46 && height( 7, 46, 5 ) == 97 );
		for (int n = 1; n <= 20; ++n)
			for (int i = 0; i < places( n ); ++i)
			{
				const int x = cellX( n, i, 1900, 58, 5 );
				CHECK( x + 58 <= 1900 && x >= 1900 - 6 * 63 );
				const bool last = i == places( n ) - 1 || i % ROW == ROW - 1;
				CHECK( last == ( x + 58 == 1900 ) );
				if (!last)
					CHECK( cellX( n, i + 1, 1900, 58, 5 ) == x + 63 );
				CHECK( cellY( i, 100, 46, 5 ) == 100 + ( i / ROW ) * 51 );
			}
	}
	std::printf( s_failed ? "%d FAILED\n" : "all passed\n", s_failed );
	return s_failed != 0;
}
