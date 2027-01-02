// Rules of GXGirlPlace.h: the whole faction girl stands clear of the words on screen.
#include "GameClient/GXGirlPlace.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { std::printf( "FAILED line %d: %s\n", __LINE__, #what ); ++s_failed; } } while (0)

using namespace GXGirlPlace;

static bool clear( const Box *parts, int partCount, int lift, const Box &taken )
{
	for (int p = 0; p < partCount; ++p)
	{
		Box at = parts[p];
		at.y -= lift;
		if (meets( at, taken ))
			return false;
	}
	return true;
}

int main()
{
	// 2560 x 1600: the girl stands on the 76% line (1216), her bubble left of her head, the spoken lines end on 1216 too
	const Box girl = { 2027, 964, 252, 252 };
	const Box bubble = { 1712, 985, 309, 74 };
	const Box card = { 1720, 1063, 301, 135 };		// her report, under the bubble
	const Box two[2] = { girl, bubble };
	const Box three[3] = { girl, bubble, card };
	const int gap = 12, top = 104;

	// nothing on screen: she stays
	CHECK( liftFor( two, 2, nullptr, 0, gap, top ) == 0 );

	// one row in the middle passes under the bubble and ends before the girl: nobody moves
	{
		const Box taken[1] = { { 800, 1150, 960, 66 } };
		CHECK( liftFor( two, 2, taken, 1, gap, top ) == 0 );
	}
	// the same row with her report card showing lies on the card: she stands above it with the gap
	{
		const Box taken[1] = { { 800, 1150, 960, 66 } };
		const int lift = liftFor( three, 3, taken, 1, gap, top );
		CHECK( lift == card.y + card.h - (1150 - gap) );
		CHECK( clear( three, 3, lift, taken[0] ) );
	}
	// three rows reach the bubble
	{
		const Box taken[1] = { { 486, 1030, 1588, 186 } };
		const int lift = liftFor( two, 2, taken, 1, gap, top );
		CHECK( lift > 0 );
		CHECK( clear( two, 2, lift, taken[0] ) );
		// the girl is the lowest part that met it: her feet end one gap above the words
		CHECK( girl.y - lift + girl.h + gap == taken[0].y );
	}
	// words only above her do not move her
	{
		const Box taken[1] = { { 486, 300, 1588, 116 } };
		CHECK( liftFor( two, 2, taken, 1, gap, top ) == 0 );
	}
	// words beside her group do not move her
	{
		const Box taken[1] = { { 100, 900, 1500, 300 } };
		CHECK( liftFor( two, 2, taken, 1, gap, top ) == 0 );
	}
	// two stacked blocks (a caption with the spoken lines above it): above both, whatever their order
	{
		const Box a = { 486, 1100, 1700, 116 }, b = { 600, 820, 1600, 200 };
		const Box one[2] = { a, b }, other[2] = { b, a };
		const int lift = liftFor( two, 2, one, 2, gap, top );
		CHECK( lift == liftFor( two, 2, other, 2, gap, top ) );
		CHECK( clear( two, 2, lift, a ) && clear( two, 2, lift, b ) );
	}
	// no room: as high as she may, never higher
	{
		const Box taken[1] = { { 0, 200, 2560, 1100 } };
		CHECK( liftFor( two, 2, taken, 1, gap, top ) == girl.y - top );
	}
	// an empty box is no box
	{
		const Box taken[1] = { { 486, 1000, 0, 0 } };
		CHECK( liftFor( two, 2, taken, 1, gap, top ) == 0 );
	}

	// the slide
	CHECK( ease( 0, 100, 30 ) == 30 );
	CHECK( ease( 90, 100, 30 ) == 100 );
	CHECK( ease( 100, 0, 30 ) == 70 );
	CHECK( ease( 10, 0, 30 ) == 0 );
	CHECK( ease( 50, 50, 30 ) == 50 );
	CHECK( ease( 0, 100, 0 ) == 1 );
	CHECK( stepFor( 16, 1600 ) == 32 );
	CHECK( stepFor( 0, 1600 ) == 1 );
	CHECK( stepFor( 5000, 1600 ) == stepFor( 100, 1600 ) );

	// the hold
	CHECK( stillThere( 1000, 1000 ) );
	CHECK( stillThere( 1699, 1000 ) );
	CHECK( !stillThere( 1700, 1000 ) );
	CHECK( stillThere( 5u, 0xFFFFFFF0u ) );		// the clock wrapped

	// her place in GXGirl.ini
	CHECK( placeIn( "" ) == P_RIGHT );		// no line: the right corner
	CHECK( placeIn( "Girls = On\nTips = Off\n" ) == P_RIGHT );
	CHECK( placeIn( "Place = Bar\n" ) == P_BAR );
	CHECK( placeIn( "place=\"bar\"" ) == P_BAR );
	CHECK( placeIn( "Place = 0\n" ) == P_BAR );
	CHECK( placeIn( "Place = 1\n" ) == P_RIGHT );
	CHECK( placeIn( "Girls = On\r\nPlace = Right\r\n" ) == P_RIGHT );
	CHECK( placeIn( "place=left" ) == P_LEFT );
	CHECK( placeIn( "  Place = \"Right\"\n" ) == P_RIGHT );
	CHECK( placeIn( "Place = 2\n" ) == P_LEFT );
	CHECK( placeIn( "Place = Bar\nPlace = Right\n" ) == P_BAR );		// the first line counts
	CHECK( placeIn( "Place = Left\nPlace = Bar\n" ) == P_LEFT );
	CHECK( placeIn( "Place = somewhere\n" ) == P_RIGHT );
	CHECK( placeIn( "Placement = Left\n" ) == P_RIGHT );		// another key

	// the free corner, 2560 x 1600: 1857 .. 2225 between the command bar and the unit box
	{
		const Corner c = cornerFor( 1857, 2225, 1600, 252, 8 );
		CHECK( c.fits );
		CHECK( c.girl.w == 252 && c.girl.h == 252 );
		CHECK( c.girl.y + c.girl.h == 1600 - 8 );
		CHECK( c.girl.x - c.left == c.right - (c.girl.x + c.girl.w) );		// in the middle
		// a bubble that fits is centred over her, a wide one keeps the outer edge
		CHECK( overHer( c, 200, true ) == c.girl.x + 126 - 100 );
		CHECK( overHer( c, 340, true ) + 340 <= c.right && overHer( c, 340, true ) >= c.left );
		CHECK( overHer( c, 500, true ) == c.right - 500 );
		CHECK( overHer( c, 500, false ) == c.left );
	}
	// a narrower corner: she is as wide as the room
	{
		const Corner c = cornerFor( 1000, 1216, 1080, 252, 8 );
		CHECK( c.fits && c.girl.w == 200 && c.girl.x == 1008 );
	}
	// under two thirds of her: no corner
	CHECK( !cornerFor( 1000, 1150, 1080, 252, 8 ).fits );
	{
		// something hangs over the corner's right end: she stands in the middle all the same, her words end before it
		const Corner plain = cornerFor( 1860, 2223, 1600, 252, 12 ), c = cornerFor( 1860, 2223, 1600, 252, 12, 57, 6 );
		CHECK( c.fits && c.girl.x == plain.girl.x && c.girl.w == 252 );
		CHECK( c.girl.x - 1860 == 2223 - ( c.girl.x + c.girl.w ) || c.girl.x - 1860 + 1 == 2223 - ( c.girl.x + c.girl.w ) );
		CHECK( c.left == 1866 && c.right == 2223 - 57 - 6 );
		CHECK( overHer( c, 296, true ) == c.right - 296 );		// centred over her it would reach under the crest
		CHECK( overHer( c, 200, true ) == c.girl.x + 126 - 100 );
		CHECK( overHer( c, 400, true ) == c.right - 400 );		// wider than the corner: it keeps the crest's side
		CHECK( !cornerFor( 1860, 1900, 1600, 252, 12, 57, 6 ).fits );
		CHECK( cornerFor( 1860, 2223, 1600, 252, 12, -5 ).right == plain.right );
	}
	CHECK( !cornerFor( 1000, 990, 1080, 252, 8 ).fits );

	if (s_failed == 0)
		std::printf( "girl_place_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
