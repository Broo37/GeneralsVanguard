// Stand-alone test of the unit box's pages and of its picture a unit (GameClient/GXPickTypes.h, PickTypes = 2).
#include "GameClient/GXPickTypes.h"
#include <cstdio>
#include <vector>

static int s_failed = 0;
#define CHECK( e ) do { if (!( e )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #e ); } } while (0)

using namespace GXPickTypes;

int main()
{
	// pages
	CHECK( pages( 0, 8 ) == 1 && pages( 8, 8 ) == 1 && pages( 9, 8 ) == 2 && pages( 17, 8 ) == 3 && pages( 5, 0 ) == 1 );
	CHECK( pageOf( -1, 3 ) == 0 && pageOf( 2, 3 ) == 2 && pageOf( 7, 3 ) == 2 && pageOf( 1, 0 ) == 0 );
	CHECK( nextPage( 0, 3 ) == 1 && nextPage( 2, 3 ) == 0 && nextPage( 0, 1 ) == 0 );
	// nine kinds fit; ten make two pages, and every kind is on exactly one of them
	CHECK( kindsPerPage( 9 ) == 9 && pages( 9, kindsPerPage( 9 ) ) == 1 );
	for (int kinds = 10; kinds <= 60; ++kinds)
	{
		const int per = kindsPerPage( kinds );
		CHECK( per == MOST - 1 && pages( kinds, per ) * per >= kinds && ( pages( kinds, per ) - 1 ) * per < kinds );
	}

	// clicks
	CHECK( click( false, false ) == ONLY_THIS && click( true, false ) == ONLY_KIND && click( false, true ) == DROP_THIS && click( true, true ) == DROP_KIND );
	CHECK( !goes( ONLY_THIS, true, true ) && goes( ONLY_THIS, false, true ) && goes( ONLY_THIS, false, false ) );
	CHECK( !goes( ONLY_KIND, true, true ) && !goes( ONLY_KIND, false, true ) && goes( ONLY_KIND, false, false ) );
	CHECK( goes( DROP_THIS, true, true ) && !goes( DROP_THIS, false, true ) && !goes( DROP_THIS, false, false ) );
	CHECK( goes( DROP_KIND, true, true ) && goes( DROP_KIND, false, true ) && !goes( DROP_KIND, false, false ) );

	// the pictures of any number of units, in boxes of small and large screens: inside, none over another, none lost
	const int boxes[][2] = { { 130, 90 }, { 180, 130 }, { 280, 220 }, { 440, 350 }, { 460, 340 }, { 700, 560 } };
	for (const int *b : boxes)
		for (int count = 1; count <= 400; ++count)
		{
			const int w = b[0], h = b[1], gap = 2, tabW = 22;
			const Units u = units( count, 100, 200, w, h, gap, tabW, 30 );
			CHECK( u.perPage() >= 1 && u.pages * u.perPage() >= count && ( u.pages - 1 ) * u.perPage() < count );
			CHECK( u.pages == 1 || u.tabW > 0 );
			CHECK( u.cols >= 3 && u.cols <= MAX_COLS );
			for (int i = 0; i < u.perPage(); ++i)
			{
				const Place p = u.cell( i );
				CHECK( p.w > 0 && p.h > 0 && p.x >= 100 + ( u.tabW > 0 ? u.tabW + gap : 0 ) && p.x + p.w <= 100 + w && p.y >= 200 && p.y + p.h <= 200 + h );
				if (i > 0)
				{
					const Place q = u.cell( i - 1 );
					CHECK( p.y >= q.y + q.h || ( p.y == q.y && p.x >= q.x + q.w ) );
				}
			}
			for (int i = 0; u.tabW > 0 && i < u.pages; ++i)
			{
				const Place t = u.tab( i );
				CHECK( t.x == 100 && t.x + t.w < u.x && ( t.h == 1 || t.y + t.h <= 200 + h ) );
			}
		}
	// the user's screen: few units large, a whole army small
	const Units few = units( 6, 0, 0, 440, 350, 2, 22, 30 ), army = units( 90, 0, 0, 440, 350, 2, 22, 30 );
	CHECK( few.cols == 4 && few.tabW == 0 && army.cols == 6 && army.pages == 3 && army.perPage() == 36 );

	std::printf( "gxhudlist9: %d checks failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
