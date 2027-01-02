// Host test for the layout of the subtitle box. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\subtitle_box_test.cpp && subtitle_box_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXSubtitleBox.h"

#include <cstdio>
#include <cwchar>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXSubtitleBoxRule;

int main()
{
	CHECK( wcscmp( tagWords( EVA ), L"EVA" ) == 0 );
	CHECK( wcscmp( tagWords( RADIO ), L"RADIO" ) == 0 );
	CHECK( wcscmp( tagWords( CAPTION ), L"TRANSMISSION" ) == 0 );
	CHECK( accent( EVA ).b > accent( EVA ).r );
	CHECK( accent( RADIO ).r > accent( RADIO ).b );

	CHECK( faded( 255, 220 ) == 220 );
	CHECK( faded( 0, 220 ) == 0 );
	CHECK( faded( 128, 255 ) == 128 );
	CHECK( faded( -5, 255 ) == 0 );
	CHECK( faded( 900, 100 ) == 100 );

	CHECK( tagPx( 24 ) == 16 );
	CHECK( tagPx( 6 ) == 9 );
	CHECK( tagHeight( 24 ) == 26 );

	// the body round a text
	const Box b = around( 100, 200, 300, 40, 20 );
	CHECK( b.x == 80 && b.y == 190 && b.w == 340 && b.h == 60 );

	// the parts
	const Plate p = plate( b, 20, 50 );
	CHECK( p.bar.x == b.x && p.bar.y == b.y && p.bar.h == b.h && p.bar.w == 4 );
	CHECK( p.tag.x == b.x && p.tag.y + p.tag.h == b.y );
	CHECK( p.tag.w == 50 + tagPx( 20 ) );
	CHECK( p.cornerH.x + p.cornerH.w == b.x + b.w && p.cornerH.y + p.cornerH.h == b.y + b.h );
	CHECK( p.cornerV.x + p.cornerV.w == b.x + b.w && p.cornerV.y + p.cornerV.h == b.y + b.h );
	CHECK( p.cornerH.w == 10 && p.cornerV.h == 10 );

	// a small line still gets a bar that shows
	CHECK( plate( b, 4, 10 ).bar.w == 2 );
	// a tiny body: the corner mark does not leave it
	const Box tiny = { 0, 40, 3, 3 };
	const Plate t = plate( tiny, 40, 10 );
	CHECK( t.cornerH.x >= tiny.x && t.cornerV.y >= tiny.y );

	// the caption's plate near the screen's left edge
	const Box off = { -12, 50, 100, 40 };
	const Box on = onScreenLeft( off );
	CHECK( on.x == 0 && on.w == 88 && on.y == 50 && on.h == 40 );
	const Box in = { 5, 50, 100, 40 };
	CHECK( onScreenLeft( in ).x == 5 && onScreenLeft( in ).w == 100 );

	// the caption's colour: its own, unless that is white or grey
	CHECK( captionTint( 255, 255, 255 ).g == 214 && captionTint( 255, 255, 255 ).r == 112 );
	CHECK( captionTint( 128, 128, 128 ).g == 214 );
	CHECK( captionTint( 255, 220, 0 ).r == 255 && captionTint( 255, 220, 0 ).b == 0 );

	// spoken lines keep off the caption's plate
	const Box cap = { 0, 800, 900, 160 };
	CHECK( clearOf( cap, 400, 900, 1600, 200 ) == 600 );		// would lie on it: above it
	CHECK( clearOf( cap, 1000, 900, 600, 200 ) == 900 );		// beside it
	CHECK( clearOf( cap, 400, 500, 1600, 200 ) == 500 );		// already above it
	CHECK( clearOf( cap, 400, 1000, 1600, 200 ) == 1000 );	// below it

	if (s_failed == 0)
		printf( "subtitle_box_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
