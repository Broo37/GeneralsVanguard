// Fork only: a stand-alone test of GameClient/GXRingMath.h (the attack-range rings: how far a thing reaches, which
// rings that makes, how a ring is cut into points and dashes, and the GXRings.ini settings). Not part of Generals
// Vanguard and never in a pull request. Built and run by .github/workflows/test-ring-math.yml.

#include "GameClient/GXRingMath.h"

#include <cmath>
#include <cstdio>

using namespace GXRingMath;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool close( float a, float b ) { return std::fabs( a - b ) < 0.001f; }

/// A reach keeps the longest ground weapon and the longest air weapon; silly ranges are left out.
static void a_reach_keeps_the_longest_weapon()
{
	Reach r = { 0.0f, 0.0f };
	CHECK( !armed( r ) );
	take( r, true, false, 150.0f );
	take( r, true, false, 120.0f );
	take( r, false, true, 300.0f );
	CHECK( close( r.ground, 150.0f ) && close( r.air, 300.0f ) );
	take( r, true, true, 200.0f );
	CHECK( close( r.ground, 200.0f ) && close( r.air, 300.0f ) );
	take( r, true, true, 0.0f );
	take( r, true, true, -5.0f );
	take( r, true, true, MAX_SANE_RANGE );
	take( r, false, false, 999.0f );
	CHECK( close( r.ground, 200.0f ) && close( r.air, 300.0f ) );
	CHECK( armed( r ) && close( longest( r ), 300.0f ) );
}

/// The body is added to the parts a thing has, never to a part it lacks.
static void the_body_grows_only_what_is_there()
{
	const Reach groundOnly = { 100.0f, 0.0f };
	const Reach g = grown( groundOnly, 12.0f );
	CHECK( close( g.ground, 112.0f ) && close( g.air, 0.0f ) );
	const Reach both = { 100.0f, 250.0f };
	const Reach b = grown( both, 12.0f );
	CHECK( close( b.ground, 112.0f ) && close( b.air, 262.0f ) );
	const Reach none = { 0.0f, 0.0f };
	CHECK( !armed( grown( none, 40.0f ) ) );
	CHECK( close( grown( both, -3.0f ).ground, 100.0f ) );		// a negative body changes nothing
}

/// An empty bunker has no reach; the soldiers inside give it theirs, each part the longest of them.
static void soldiers_give_a_building_their_reach()
{
	Reach bunker = { 0.0f, 0.0f };
	CHECK( !armed( bunker ) );
	const Reach ranger = { 110.0f, 0.0f };
	const Reach missile = { 185.0f, 310.0f };
	merge( bunker, grown( ranger, 30.0f ) );
	CHECK( close( bunker.ground, 140.0f ) && close( bunker.air, 0.0f ) );
	merge( bunker, grown( missile, 30.0f ) );
	CHECK( close( bunker.ground, 215.0f ) && close( bunker.air, 340.0f ) );
	merge( bunker, grown( ranger, 30.0f ) );
	CHECK( close( bunker.ground, 215.0f ) && close( bunker.air, 340.0f ) );
}

/// Ground ring when it can hit the ground; air ring when that reach differs, or when air is all it has.
static void which_rings_a_reach_makes()
{
	const Reach none = { 0.0f, 0.0f };
	CHECK( !rings( none ).ground && !rings( none ).air );
	const Reach same = { 200.0f, 201.5f };
	CHECK( rings( same ).ground && !rings( same ).air );
	const Reach differs = { 200.0f, 320.0f };
	CHECK( rings( differs ).ground && rings( differs ).air );
	const Reach airOnly = { 0.0f, 320.0f };
	CHECK( !rings( airOnly ).ground && rings( airOnly ).air );
	const Reach groundOnly = { 200.0f, 0.0f };
	CHECK( rings( groundOnly ).ground && !rings( groundOnly ).air );
}

/// While placing: only the defenses whose reach comes near the new one's.
static void neighbours_while_placing()
{
	CHECK( nearEnough( 100.0f, 0.0f, 200.0f, 200.0f ) );
	CHECK( nearEnough( 0.0f, 600.0f, 200.0f, 200.0f ) );		// (200 + 200) * 1.5 = 600: still in
	CHECK( !nearEnough( 0.0f, 601.0f, 200.0f, 200.0f ) );
	CHECK( !nearEnough( 500.0f, 500.0f, 200.0f, 200.0f ) );
}

/// A solid ring has more points when it is bigger, inside what one line can hold.
static void points_of_a_solid_ring()
{
	CHECK( solidSteps( 10.0f ) == 48 );
	CHECK( solidSteps( 300.0f ) == 75 );
	CHECK( solidSteps( 2000.0f ) == MAX_POINTS - 1 );
	CHECK( solidSteps( 400.0f ) > solidSteps( 250.0f ) );
}

/// A dashed ring: dashes of about the same length whatever the size, a whole number of them, drawn as one line.
static void dashes_of_a_dashed_ring()
{
	CHECK( dashCount( 5.0f ) == MIN_DASHES );
	CHECK( dashCount( 5000.0f ) == MAX_DASHES );
	CHECK( dashCount( 300.0f ) == 29 );			// 2 * pi * 300 / 64 = 29.45
	CHECK( dashCount( 400.0f ) > dashCount( 200.0f ) );

	// every dash takes STEPS_PER_DASH steps and the biggest ring still fits one line
	CHECK( dashedSteps( MAX_DASHES ) + 1 <= MAX_POINTS );
	CHECK( dashedSteps( 29 ) == 29 * STEPS_PER_DASH );

	// along the line the picture repeats once per dash, and the ring closes on a whole repeat
	CHECK( close( dashV( 0 ), 0.0f ) );
	CHECK( close( dashV( STEPS_PER_DASH ), 1.0f ) );
	CHECK( close( dashV( dashedSteps( 29 ) ), 29.0f ) );
	CHECK( dashV( 1 ) > 0.0f && dashV( 1 ) < 1.0f );

	// the lit half of each repeat
	static_assert( LIT_STEPS * 2 == STEPS_PER_DASH, "half of every repeat is lit" );
	CHECK( dashLit( 0.0f ) && dashLit( 0.49f ) && !dashLit( 0.5f ) && !dashLit( 0.99f ) );
	CHECK( dashLit( 7.25f ) && !dashLit( 7.75f ) );
}

/// GXRings.ini: Rings = Off switches the rings off, Dashes = Pieces picks the old way to draw dashes.
static void settings_from_the_file()
{
	CHECK( settingsIn( "" ).on && !settingsIn( "" ).dashesInPieces );
	CHECK( settingsIn( nullptr ).on );
	CHECK( !settingsIn( "Rings = Off" ).on );
	CHECK( !settingsIn( "rings=off\r\n" ).on );
	CHECK( !settingsIn( "  RINGS  =  \"No\"" ).on );
	CHECK( !settingsIn( "Rings = false" ).on );
	CHECK( !settingsIn( "Rings = 0" ).on );
	CHECK( settingsIn( "Rings = On" ).on );
	CHECK( settingsIn( "Rings = anything" ).on );
	CHECK( settingsIn( "Ringside = Off" ).on );						// another key
	CHECK( settingsIn( "; Rings = Off" ).on );							// a comment
	CHECK( !settingsIn( "; note\r\nDashes = Pieces\r\nRings = Off\r\n" ).on );
	CHECK( settingsIn( "; note\r\nDashes = Pieces\r\nRings = Off\r\n" ).dashesInPieces );
	CHECK( settingsIn( "Rings = On\ndashes=pieces" ).dashesInPieces );
	CHECK( !settingsIn( "Dashes = Line" ).dashesInPieces );
	CHECK( !settingsIn( "Rings = Off\nRings = On" ).on );		// the first line of a key counts
}

/// Ctrl+Caps Lock flips the switch once per press, however long it is held.
static void the_switch_flips_once_per_press()
{
	Toggle t = { true, false };
	CHECK( !press( t, false ) && t.on );
	CHECK( press( t, true ) && !t.on );
	CHECK( !press( t, true ) && !t.on );
	CHECK( !press( t, true ) && !t.on );
	CHECK( !press( t, false ) && !t.on );
	CHECK( press( t, true ) && t.on );
}

/// Many selected things: one set of rings per kind, and never more kinds than the list holds.
static void one_ring_set_per_kind()
{
	Kinds kinds;
	kinds.count = 0;
	int a = 0, b = 0;
	CHECK( firstOfKind( kinds, &a ) );
	CHECK( !firstOfKind( kinds, &a ) );
	CHECK( firstOfKind( kinds, &b ) );
	CHECK( !firstOfKind( kinds, &b ) && !firstOfKind( kinds, &a ) );
	CHECK( kinds.count == 2 );

	static int many[MAX_KINDS + 4];
	Kinds full;
	full.count = 0;
	for( int i = 0; i < MAX_KINDS; ++i )
		CHECK( firstOfKind( full, &many[i] ) );
	CHECK( !firstOfKind( full, &many[MAX_KINDS] ) );		// the list is full: no more rings, no overflow
	CHECK( full.count == MAX_KINDS );
}

int main()
{
	a_reach_keeps_the_longest_weapon();
	the_body_grows_only_what_is_there();
	soldiers_give_a_building_their_reach();
	which_rings_a_reach_makes();
	neighbours_while_placing();
	points_of_a_solid_ring();
	dashes_of_a_dashed_ring();
	settings_from_the_file();
	the_switch_flips_once_per_press();
	one_ring_set_per_kind();

	if( s_failed != 0 )
	{
		std::printf( "%d check(s) FAILED\n", s_failed );
		return 1;
	}
	std::printf( "GXRingMath.h: all checks passed\n" );
	return 0;
}
