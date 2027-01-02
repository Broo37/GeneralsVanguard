// Host test for the rules of the control group strip. No engine needed:
//   cl /std:c++17 /EHsc /nologo /W4 /I Core\GameEngine\Include tests\gx\group_strip_test.cpp && group_strip_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXGroupStrip.h"

#include <cstdio>

static int s_failed = 0, s_checks = 0;
#define CHECK( what ) do { ++s_checks; if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXGroupStrip;

static void order()
{
	const int want[GROUPS] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 };
	for (int i = 0; i < GROUPS; ++i)
		CHECK( groupAt( i ) == want[i] );
}

static void picture()
{
	const Kind most[3] = { { 2, 5000 }, { 7, 200 }, { 3, 900 } };
	CHECK( bestKind( most, 3 ) == 1 );
	const Kind equal[3] = { { 4, 600 }, { 4, 1400 }, { 1, 9000 } };
	CHECK( bestKind( equal, 3 ) == 1 );
	const Kind same[2] = { { 4, 600 }, { 4, 600 } };
	CHECK( bestKind( same, 2 ) == 0 );		// the first stays: the picture does not swap
	CHECK( bestKind( most, 0 ) == -1 );
}

static void health()
{
	CHECK( share( 50.0f, 200.0f ) == 250 );
	CHECK( share( 200.0f, 200.0f ) == 1000 );
	CHECK( share( 300.0f, 200.0f ) == 1000 );
	CHECK( share( -5.0f, 200.0f ) == 0 );
	CHECK( share( 0.0f, 0.0f ) == 1000 );		// nothing that could be hurt
	CHECK( healthColour( 1000 ) == GREEN && healthColour( 601 ) == GREEN );
	CHECK( healthColour( 600 ) == AMBER && healthColour( 301 ) == AMBER );
	CHECK( healthColour( 300 ) == RED && healthColour( 0 ) == RED );
	CHECK( barPixels( 1000, 80 ) == 80 && barPixels( 500, 80 ) == 40 );
	CHECK( barPixels( 1, 80 ) == 1 );				// alive: never an empty bar
}

static void fights()
{
	CHECK( recent( 1000, 1000, 90 ) && recent( 1000, 911, 90 ) );
	CHECK( !recent( 1000, 910, 90 ) );
	CHECK( !recent( 50, 0, 90 ) );					// 0 = never fired, also in the first seconds of a match
	CHECK( !recent( 50, 0xffffffffu, 90 ) );	// the body's "never hit"
	CHECK( !recent( 50, 60, 90 ) );					// a later frame is another match's
	CHECK( fight( false, false ) == CALM && fight( false, true ) == FIRING );
	CHECK( fight( true, false ) == HIT && fight( true, true ) == HIT );
	for (unsigned ms = 0; ms < 3000; ms += 7)
		CHECK( pulse( ms, 20, 130 ) >= 20 && pulse( ms, 20, 130 ) <= 130 );
	CHECK( pulse( 0, 20, 130 ) == 20 && pulse( 500, 20, 130 ) == 130 && pulse( 1000, 20, 130 ) == 20 );
}

static void selection()
{
	CHECK( mark( 5, 5, 5 ) == SELECTED );
	CHECK( mark( 5, 5, 9 ) == AMONG );		// with others
	CHECK( mark( 5, 4, 4 ) == PLAIN );
	CHECK( mark( 5, 0, 3 ) == PLAIN );
	CHECK( mark( 0, 0, 0 ) == PLAIN );		// all of them ride: nobody can be selected
}

static void clicks()
{
	CHECK( act( false, false ) == SELECT );
	CHECK( act( true, false ) == SELECT_VIEW );
	CHECK( act( false, true ) == ADD && act( true, true ) == ADD );
}

static void room()
{
	Span s = { 64, 780 };
	s = under( s, 648, 6 );
	CHECK( s.top == 654 && s.bottom == 780 );
	s = under( s, 100, 6 );
	CHECK( s.top == 654 );						// a box above it changes nothing

	const Span all = { 64, 780 };
	Span low = keepOff( all, 756, 776, 6 );		// a timer near the foot: stand on it
	CHECK( low.top == 64 && low.bottom == 750 );
	Span high = keepOff( all, 60, 120, 6 );			// messages at the top: start under them
	CHECK( high.top == 126 && high.bottom == 780 );
	Span apart = keepOff( all, 790, 820, 6 );
	CHECK( apart.top == 64 && apart.bottom == 780 );
	Span gone = keepOff( all, 0, 1080, 6 );
	CHECK( gone.bottom - gone.top <= 0 );
}

static void checkLayout( int rows, Span s, double scale )
{
	const Layout l = layout( rows, s, scale );
	CHECK( l.shown >= 0 && l.shown <= rows );
	CHECK( l.shown + l.more == rows || (l.shown == 0 && l.more == 0) );
	if (l.shown == 0 && l.more == 0)
		return;
	CHECK( l.top >= s.top );
	for (int i = 1; i < l.shown; ++i)
		CHECK( l.rowY( i ) >= l.rowY( i - 1 ) + l.rowH );
	const int end = l.more > 0 ? l.tagY() + l.tagH : l.rowY( l.shown - 1 ) + l.rowH;
	CHECK( end == s.bottom );
	if (l.more > 0 && l.shown > 0)
		CHECK( l.tagY() >= l.rowY( l.shown - 1 ) + l.rowH );
}

static void layouts()
{
	const Span big = { 64, 780 };
	Layout l = layout( 3, big, 1.0 );
	CHECK( l.rowH == 44 && l.shown == 3 && l.more == 0 );
	CHECK( l.rowY( 2 ) + l.rowH == 780 );			// built upward from the foot
	l = layout( 10, big, 1.0 );
	CHECK( l.rowH == 44 && l.shown == 10 );

	const Span half = { 400, 780 };
	l = layout( 10, half, 1.0 );							// smaller first
	CHECK( l.rowH < 44 && l.shown == 10 && l.more == 0 );

	const Span little = { 654, 780 };
	l = layout( 10, little, 1.0 );						// only then are the last ones left out
	CHECK( l.rowH == 22 && l.shown == 4 && l.more == 6 );
	l = layout( 2, little, 1.0 );
	CHECK( l.rowH == 44 && l.shown == 2 && l.more == 0 );

	const Span none = { 770, 780 };
	l = layout( 4, none, 1.0 );
	CHECK( l.shown == 0 && l.more == 0 );
	CHECK( layout( 0, big, 1.0 ).shown == 0 && layout( 0, big, 1.0 ).more == 0 );

	const double scales[4] = { 720.0 / 1080.0, 1.0, 1600.0 / 1080.0, 2.0 };
	for (double scale : scales)
		for (int rows = 1; rows <= GROUPS; ++rows)
			for (int high = -10; high < 800; high += 13)
			{
				const Span s = { 60, 60 + high };
				checkLayout( rows, s, scale );
			}
}

int main()
{
	order();
	picture();
	health();
	fights();
	selection();
	clicks();
	room();
	layouts();
	if (s_failed == 0)
		printf( "group_strip_test: all %d checks passed\n", s_checks );
	return s_failed == 0 ? 0 : 1;
}
