// Compiles GameLogic/GXFogRule.h alone and checks who may be sent at a building the player only remembers.
#include "GameLogic/GXFogRule.h"

#include <cstdio>

using namespace GXFogRule;

static int s_failed = 0;
#define CHECK( c ) do { if (!( c )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #c ); } } while (0)

static Picture building( Side side ) { Picture p; p.building = true; p.side = side; return p; }

int main()
{
	Unit tank; tank.mobile = tank.canHurt = true;
	Unit ranger = tank; ranger.canCapture = ranger.captureReady = true;
	Unit lotus; lotus.mobile = lotus.canCapture = lotus.captureReady = true;
	Unit truck; truck.mobile = truck.hauler = truck.freeToHaul = true;
	Unit turret; turret.canHurt = true;
	const Unit nobody;

	const Picture enemy = building( ENEMY );
	Picture derrick = building( NEUTRAL ); derrick.capturable = true;
	Picture pile = building( NEUTRAL ); pile.supplies = true;
	Picture p;

	// nothing remembered: the click stays a click on the ground
	CHECK( choose( { tank, ranger, truck }, Picture(), false ) == NONE );
	CHECK( choose( {}, enemy, false ) == NONE );
	CHECK( choose( { nobody }, enemy, false ) == NONE );

	// attack
	CHECK( choose( { tank }, enemy, false ) == ATTACK );
	CHECK( choose( { truck, tank }, enemy, false ) == ATTACK );
	CHECK( choose( { turret }, enemy, false ) == NONE );
	CHECK( choose( { tank }, building( NEUTRAL ), false ) == NONE );
	CHECK( choose( { tank }, building( ALLY ), false ) == NONE );
	p = enemy; p.untouchable = true; CHECK( choose( { tank }, p, false ) == NONE );
	p = enemy; p.looksHarmless = true; CHECK( choose( { tank }, p, false ) == NONE );
	p = enemy; p.beingBuilt = p.manned = p.immune = true; CHECK( choose( { tank }, p, false ) == ATTACK );

	// capture: attack comes first unless the button is armed
	CHECK( choose( { ranger }, enemy, false ) == ATTACK );
	CHECK( choose( { ranger }, enemy, true ) == CAPTURE );
	CHECK( choose( { lotus }, enemy, false ) == CAPTURE );
	CHECK( choose( { tank, ranger }, derrick, false ) == CAPTURE );
	CHECK( choose( { tank }, derrick, true ) == NONE );
	CHECK( choose( { ranger }, building( NEUTRAL ), true ) == NONE );
	CHECK( choose( { ranger }, building( ALLY ), true ) == NONE );
	for (bool Picture::*bad : { &Picture::beingBuilt, &Picture::manned, &Picture::immune, &Picture::looksHarmless })
	{
		p = derrick; p.*bad = true; CHECK( choose( { ranger }, p, false ) == NONE );
		p = enemy; p.*bad = true; CHECK( choose( { ranger }, p, true ) == NONE );
	}
	{ Unit tired = lotus; tired.captureReady = false; CHECK( choose( { tired }, enemy, false ) == NONE ); CHECK( madeFor( CAPTURE, tired ) ); }

	// gather: every selected unit has to be able to
	CHECK( choose( { truck, truck }, pile, false ) == GATHER );
	CHECK( choose( { truck, tank }, pile, false ) == NONE );
	CHECK( choose( { truck }, pile, true ) == NONE );
	CHECK( choose( { truck }, building( NEUTRAL ), false ) == NONE );
	p = pile; p.side = ENEMY; CHECK( choose( { truck }, p, false ) == NONE );
	p = pile; p.beingBuilt = true; CHECK( choose( { truck }, p, false ) == NONE );
	{ Unit full = truck; full.freeToHaul = false; CHECK( choose( { full }, pile, false ) == NONE ); CHECK( madeFor( GATHER, full ) ); }

	// when the order runs
	const Truth gone;
	for (Order order : { GATHER, ATTACK, CAPTURE })
		CHECK( !orderStillWorks( order, gone ) );
	Truth now; now.standing = true; now.side = ENEMY;
	CHECK( orderStillWorks( ATTACK, now ) );
	CHECK( orderStillWorks( CAPTURE, now ) );
	CHECK( !orderStillWorks( GATHER, now ) );
	now.supplies = true; CHECK( !orderStillWorks( GATHER, now ) );
	now.side = NEUTRAL; CHECK( orderStillWorks( GATHER, now ) );
	CHECK( !orderStillWorks( ATTACK, now ) );
	now.side = ALLY; CHECK( !orderStillWorks( ATTACK, now ) );
	now.supplies = false; CHECK( !orderStillWorks( GATHER, now ) );

	std::printf( s_failed ? "%d checks failed\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
