// Compiles Common/GXGuardHold.h alone (no engine) and checks the two guard switches and the hold-ground rule.
//   cl /nologo /std:c++20 /W4 /WX /EHsc /I <src>\Core\GameEngine\Include /Fe:gxguardhold_test.exe ci\gxguardhold_test.cpp

#include <cstdio>

#include "Common/GXGuardHold.h"

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while (0)

int main()
{
	using namespace GXGuardHold;

	// nothing set, or no file at all: the game as it was
	CHECK( !parse( "" ).noChase && !parse( "" ).holdGround );
	CHECK( !parse( nullptr ).noChase && !parse( nullptr ).holdGround );

	// each switch by itself, among the file's other keys, with both line endings
	Settings s = parse( "RingsOff = 1\r\nGuardNoChase = 1\r\nHudScale = 120\r\n" );
	CHECK( s.noChase && !s.holdGround );
	s = parse( "GuardHoldGround=1\nGuardNoChase=0\n" );
	CHECK( !s.noChase && s.holdGround );

	// the key in any case, blanks around it, the last line wins, a value that is no number changes nothing
	CHECK( parse( "  guardnochase\t=  1" ).noChase );
	CHECK( !parse( "GuardNoChase = 1\nGuardNoChase = 0\n" ).noChase );
	CHECK( parse( "GuardNoChase = 1\nGuardNoChase = yes\n" ).noChase );
	CHECK( !parse( "GuardNoChase = on\n" ).noChase );

	// a comment, a longer key that only starts the same, a line without '=' are not the key
	CHECK( !parse( "; GuardNoChase = 1\n# GuardNoChase = 1\n" ).noChase );
	CHECK( !parse( "GuardNoChaseEver = 1\n" ).noChase );
	CHECK( !parse( "GuardNoChase 1\n" ).noChase );
	CHECK( !parse( "XGuardNoChase = 1\n" ).noChase );

	// a byte order mark in front of the first key
	CHECK( parse( "\xEF\xBB\xBFGuardHoldGround = 1\n" ).holdGround );

	// a very long value does not run past the small buffer
	CHECK( parse( "GuardNoChase = 1                                                       \n" ).noChase );

	// the rule: every condition is needed
	Settings on;
	on.holdGround = true;
	CHECK( holds( on, true, true, true, false, false ) );
	CHECK( !holds( Settings(), true, true, true, false, false ) );	// switch off
	CHECK( !holds( on, false, true, true, false, false ) );			// not guarding a spot
	CHECK( !holds( on, true, false, true, false, false ) );			// the plain, chasing guard order
	CHECK( !holds( on, true, true, false, false, false ) );			// a computer player's unit
	CHECK( !holds( on, true, true, true, true, false ) );			// a network match
	CHECK( !holds( on, true, true, true, false, true ) );			// must touch its target to hit it

	if (s_failed == 0)
		printf( "GXGuardHold.h: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
