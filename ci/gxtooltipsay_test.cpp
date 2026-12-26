// Test of GameClient/GXTooltipSay.h: what the faction girl says about a unit on its tooltip card.
#include <cstdio>
#include <string>
#include "GameClient/GXTooltipSay.h"

static int failed = 0;
#define CHECK( what ) do { if( !( what ) ) { printf( "FAILED line %d: %s\n", __LINE__, #what ); ++failed; } } while( 0 )

using namespace GXTooltipCard;
using namespace GXTooltipSay;

static Stats unit( double hp, double attack, double range, double speed, bool ground, bool air )
{
	Stats s = statsOf( L"" );
	const double v[STAT_COUNT] = { hp, attack, range, speed };
	for( int i = 0; i < STAT_COUNT; ++i )
	{
		s.has[i] = v[i] > 0;
		s.value[i] = v[i];
	}
	s.ground = ground;
	s.air = air;
	s.labelled = ground || air;
	return s;
}

int main()
{
	const Stats tank = unit( 900, 30, 150, 30, true, false );
	const Stats gun = unit( 200, 60, 300, 20, true, false );
	const Stats flak = unit( 300, 20, 250, 40, false, true );
	const Stats both = unit( 300, 20, 200, 40, true, true );
	const Stats truck = unit( 240, 0, 0, 60, false, false );
	const Stats plain = unit( 300, 20, 200, 40, true, false );
	Best best;
	const Stats all[] = { tank, gun, flak, both, truck, plain };
	for( const Stats &s : all )
		best.add( s );

	CHECK( pointOf( gun, best ) == P_ATTACK );			// attack and range crown: attack is told
	CHECK( pointOf( tank, best ) == P_TANK );
	CHECK( pointOf( flak, best ) == P_AIR_ONLY );
	CHECK( pointOf( both, best ) == P_BOTH );
	CHECK( pointOf( truck, best ) == P_NO_WEAPON );		// before its speed crown
	CHECK( pointOf( plain, best ) == P_GROUND_ONLY );
	CHECK( pointOf( unit( 300, 20, 200, 40, false, false ), best ) == P_PLAIN );

	// a building: only what its weapon does
	CHECK( pointOf( truck, best, true ) == P_COUNT );
	CHECK( pointOf( tank, best, true ) == P_GROUND_ONLY );
	CHECK( lineOf( GXGirl::G_USA, truck, best, true ).empty() );

	CHECK( lineOf( GXGirl::G_NONE, tank, best ).empty() );
	CHECK( lineOf( GXGirl::G_USA, tank, best ).find( L"Commander" ) != std::wstring::npos );
	CHECK( lineOf( GXGirl::G_CHINA, tank, best ).find( L"General" ) != std::wstring::npos );
	CHECK( lineOf( GXGirl::G_GLA, tank, best ).find( L"Boss" ) != std::wstring::npos );
	CHECK( lineOf( GXGirl::G_USA, tank, best ).find( L"aircraft" ) != std::wstring::npos );		// the tail
	CHECK( lineOf( GXGirl::G_USA, both, best ).find( L"aircraft" ) == std::wstring::npos );
	for( int g = 0; g < GXGirl::G_COUNT; ++g )
		for( int p = 0; p < P_COUNT; ++p )
		{
			const std::wstring line = pointLine( (GXGirl::Girl)g, (Point)p );
			CHECK( !line.empty() && line.size() <= 64 );
			for( wchar_t ch : line )
				CHECK( ch >= 32 && ch < 127 );
		}

	printf( failed ? "%d FAILED\n" : "all passed\n", failed );
	return failed ? 1 : 0;
}
