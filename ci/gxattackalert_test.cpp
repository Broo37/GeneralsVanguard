// Fork only: a stand-alone test of GameClient/GXAttackAlert.h (the attack alerts: fronts, the jump key's round, the
// arrow on the screen's edge, the off switch). Not part of Generals Vanguard and never in a pull request.
// Built and run by .github/workflows/test-attack-alert.yml.

#include "GameClient/GXAttackAlert.h"

#include <cstdio>
#include <cstring>

using namespace GXAttackAlert;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

/// One fight is one alert; a second attack somewhere else is told at once, also inside the game's ten quiet seconds.
static void fronts()
{
	State s;
	reset( s );
	tick( s, 100 );
	CHECK( hit( s, 1000.0f, 1000.0f, UNITS, 100 ) );
	CHECK( !hit( s, 1100.0f, 1050.0f, UNITS, 110 ) );			// the same fight
	CHECK( hit( s, 4000.0f, 1000.0f, BASE, 130 ) );				// one second later, far away: a new front
	CHECK( s.count == 2 && s.fronts[1].kind == BASE && s.fronts[0].last == 110 );
	CHECK( !hit( s, 1000.0f, 1000.0f, BASE, 200 ) );				// a building hit in the first fight
	CHECK( s.fronts[0].kind == BASE && s.fronts[0].from == 100 && s.fronts[0].last == 200 );
	CHECK( !hit( s, 1000.0f, 1000.0f, UNITS, 210 ) );
	CHECK( s.fronts[0].kind == BASE );											// it stays a base front

	// a fight that goes on stays one front; ten seconds of quiet ends it
	for( unsigned f = 220; f < 2000; f += 100 )
	{
		tick( s, f );
		CHECK( !hit( s, 1000.0f, 1000.0f, UNITS, f ) );
	}
	CHECK( s.count == 1 );																	// the far one ran out meanwhile
	tick( s, 1920 + HOLD_FRAMES - 1 );
	CHECK( s.count == 1 );
	tick( s, 1920 + HOLD_FRAMES );
	CHECK( s.count == 0 );
	CHECK( hit( s, 1000.0f, 1000.0f, UNITS, 1920 + HOLD_FRAMES ) );		// attacked again later: told again

	// more fronts than the list holds
	reset( s );
	for( int i = 0; i < MAX_FRONTS + 3; ++i )
		CHECK( hit( s, 5000.0f * (float)i, 0.0f, UNITS, 10 ) );
	CHECK( s.count == MAX_FRONTS && s.fronts[0].x == 15000.0f );

	tick( s, 20 );
	CHECK( s.count == MAX_FRONTS );
	tick( s, 5 );		// a frame that went back: a new match
	CHECK( s.count == 0 );

	Front f = { 0.0f, 0.0f, UNITS, 100, 100 };
	CHECK( flashing( f, 100 + FLASH_FRAMES - 1 ) && !flashing( f, 100 + FLASH_FRAMES ) );
	CHECK( std::strcmp( words( BASE ), "BASE UNDER ATTACK" ) == 0 && std::strcmp( words( SUPPLY ), "SUPPLY UNDER ATTACK" ) == 0 );
	CHECK( std::strcmp( words( UNITS ), "UNITS UNDER ATTACK" ) == 0 && std::strcmp( words( 42 ), "UNITS UNDER ATTACK" ) == 0 );
}

/// The jump key: first the game's own jump, pressed again soon it goes round the older fronts.
static void the_jump_key()
{
	State s;
	reset( s );
	CHECK( jump( s, 50 ) == -1 );						// nothing to go round
	CHECK( jump( s, 60 ) == -1 );
	hit( s, 0.0f, 0.0f, UNITS, 100 );
	CHECK( jump( s, 110 ) == -1 );
	CHECK( jump( s, 120 ) == -1 );					// one front only: the game's jump is it
	hit( s, 5000.0f, 0.0f, BASE, 130 );
	hit( s, 0.0f, 5000.0f, SUPPLY, 140 );		// fronts: 0 oldest, 2 newest
	CHECK( jump( s, 500 ) == -1 );					// first press: the newest ping
	CHECK( jump( s, 520 ) == 1 );						// again: the one before
	CHECK( jump( s, 540 ) == 0 );
	CHECK( jump( s, 560 ) == 2 );						// round again
	CHECK( jump( s, 560 + CYCLE_FRAMES ) == -1 );		// after a pause it starts over
	CHECK( jump( s, 570 + CYCLE_FRAMES ) == 1 );
	CHECK( jump( s, 100 ) == -1 );					// a frame that went back
}

static bool edge( float dx, float dy, float wantX, float wantY )
{
	float x = -1.0f, y = -1.0f;
	if( !edgePoint( dx, dy, 1000.0f, 600.0f, 50.0f, x, y ) )
		return false;
	const float ex = x - wantX, ey = y - wantY;
	return ex * ex + ey * ey < 0.01f;
}

/// The arrow sits on the screen's edge in the direction of the fight, a margin inside.
static void the_arrow()
{
	CHECK( edge( 1.0f, 0.0f, 950.0f, 300.0f ) );
	CHECK( edge( -3.0f, 0.0f, 50.0f, 300.0f ) );
	CHECK( edge( 0.0f, -1.0f, 500.0f, 50.0f ) );
	CHECK( edge( 0.0f, 9.0f, 500.0f, 550.0f ) );
	CHECK( edge( 1.0f, 1.0f, 750.0f, 550.0f ) );			// the short side is met first
	CHECK( edge( -450.0f, -250.0f, 50.0f, 50.0f ) );	// the corner
	float x, y;
	CHECK( !edgePoint( 0.0f, 0.0f, 1000.0f, 600.0f, 50.0f, x, y ) );
	CHECK( !edgePoint( 1.0f, 0.0f, 80.0f, 600.0f, 50.0f, x, y ) );		// a screen smaller than its margins
}

static void the_switch()
{
	CHECK( onIn( "" ) && onIn( nullptr ) );
	CHECK( !onIn( "Attacks = Off" ) );
	CHECK( !onIn( "Strikes = On\r\nWarnSeconds = 60\r\nattacks=no\r\n" ) );
	CHECK( onIn( "Strikes = Off\nAttacks = On" ) );
	CHECK( onIn( "Attacks = On\nAttacks = Off" ) );
	CHECK( onIn( "; Attacks = Off" ) );
	CHECK( GXStrikeWarn::settingsIn( "Attacks = Off" ).on );		// the strike warnings have their own line
}

int main()
{
	fronts();
	the_jump_key();
	the_arrow();
	the_switch();

	if( s_failed != 0 )
	{
		std::printf( "%d check(s) FAILED\n", s_failed );
		return 1;
	}
	std::printf( "GXAttackAlert.h: all checks passed\n" );
	return 0;
}