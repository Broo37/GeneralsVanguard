// Fork only: a stand-alone test of GameClient/GXStrikeWarn.h (the strike warnings: superweapons ready soon, where a
// strike was fired at, a power's readable name, and the GXStrikes.ini settings). Not part of Generals Vanguard and
// never in a pull request. Built and run by .github/workflows/test-strike-warn.yml.

#include "GameClient/GXStrikeWarn.h"

#include <cstdio>
#include <cstring>

using namespace GXStrikeWarn;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool pretty( const char *from, const char *want )
{
	char out[NAME_CHARS];
	prettyName( from, out );
	if( std::strcmp( out, want ) != 0 )
		std::printf( "  \"%s\" gave \"%s\", wanted \"%s\"\n", from, out, want );
	return std::strcmp( out, want ) == 0;
}

/// A power that does the player no harm gets no warning: told by its kind (the Enum of its SpecialPower block).
static void harmless_powers_stay_quiet()
{
	CHECK( harmless( "SPECIAL_GPS_SCRAMBLER" ) );			// hides the enemy's own units
	CHECK( harmless( "SPECIAL_CRATE_DROP" ) );				// money for the enemy
	CHECK( harmless( "SPECIAL_REPAIR_VEHICLES" ) );
	CHECK( harmless( "SPECIAL_FRENZY" ) );
	CHECK( harmless( "SPECIAL_SPY_SATELLITE" ) );
	CHECK( harmless( "SPECIAL_SPY_DRONE" ) );
	CHECK( harmless( "SPECIAL_RADAR_VAN_SCAN" ) );
	CHECK( harmless( "SPECIAL_CIA_INTELLIGENCE" ) );
	CHECK( harmless( "SPECIAL_CASH_BOUNTY" ) );
	CHECK( harmless( "SPECIAL_CHANGE_BATTLE_PLANS" ) );
	CHECK( harmless( "SPECIAL_CLEANUP_AREA" ) );
	CHECK( harmless( "SPECIAL_COMMUNICATIONS_DOWNLOAD" ) );
	CHECK( harmless( "SLTH_SPECIAL_GPS_SCRAMBLER" ) );	// a general's own copy of a kind
	CHECK( harmless( "EARLY_SPECIAL_REPAIR_VEHICLES" ) );
	CHECK( harmless( "EARLY_SPECIAL_FRENZY" ) );
	CHECK( !harmless( "NUKE_SPECIAL_CLUSTER_MINES" ) );
	CHECK( !harmless( "EARLY_SPECIAL_LEAFLET_DROP" ) );
	CHECK( !harmless( "SPECIAL_SCUD_STORM" ) );
	CHECK( !harmless( "SPECIAL_NEUTRON_MISSILE" ) );
	CHECK( !harmless( "SPECIAL_EMP_PULSE" ) );
	CHECK( !harmless( "SPECIAL_LEAFLET_DROP" ) );			// it stops the player's units
	CHECK( !harmless( "SPECIAL_CASH_HACK" ) );				// it takes the player's money
	CHECK( !harmless( "SPECIAL_AMBUSH" ) );
	CHECK( !harmless( "SPECIAL_SPY_SATELLITE_2" ) );		// the whole name, not its start
	CHECK( !harmless( "SPECIAL_SPY" ) );
	CHECK( !harmless( "SPECIAL_INVALID" ) );
	CHECK( !harmless( "" ) );
	CHECK( !harmless( nullptr ) );										// a kind nobody knows is warned about
}

/// The name on the screen comes from the power's name in the game's data.
static void a_readable_name()
{
	CHECK( pretty( "SuperweaponScudStorm", "SCUD STORM" ) );
	CHECK( pretty( "SuperweaponNeutronMissile", "NEUTRON MISSILE" ) );
	CHECK( pretty( "SuperweaponParticleUplinkCannon", "PARTICLE UPLINK CANNON" ) );
	CHECK( pretty( "Airf_SuperweaponCarpetBomb", "CARPET BOMB" ) );
	CHECK( pretty( "Early_SuperweaponArtilleryBarrage", "ARTILLERY BARRAGE" ) );
	CHECK( pretty( "SuperweaponEMPPulse", "EMP PULSE" ) );
	CHECK( pretty( "SpecialPowerA10ThunderboltMissileStrike1", "A10 THUNDERBOLT MISSILE STRIKE" ) );
	CHECK( pretty( "SuperweaponA10ThunderboltMissileStrike3", "A10 THUNDERBOLT MISSILE STRIKE" ) );
	CHECK( pretty( "SuperweaponAnthraxBomb", "ANTHRAX BOMB" ) );
	CHECK( pretty( "Nuke_SuperweaponNeutronMissile", "NEUTRON MISSILE" ) );
	CHECK( pretty( "SpecialAbilityRebelAmbush2", "REBEL AMBUSH" ) );
	CHECK( pretty( "Superweapon", "SUPERWEAPON" ) );			// nothing left to show otherwise
	CHECK( pretty( "MOAB", "MOAB" ) );
	CHECK( pretty( "", "" ) );
	CHECK( pretty( nullptr, "" ) );
	char out[NAME_CHARS];
	prettyName( "SuperweaponAVeryLongNameThatGoesOnAndOnAndOnPastWhatTheBoxCanHoldForSure", out );
	CHECK( std::strlen( out ) < NAME_CHARS );
}

static bool isClock( int seconds, const char *want )
{
	char out[8];
	clock( seconds, out );
	return std::strcmp( out, want ) == 0;
}

static void the_clock()
{
	CHECK( isClock( 60, "1:00" ) );
	CHECK( isClock( 59, "0:59" ) );
	CHECK( isClock( 5, "0:05" ) );
	CHECK( isClock( 0, "0:00" ) );
	CHECK( isClock( -4, "0:00" ) );
	CHECK( isClock( 725, "12:05" ) );
	CHECK( isClock( 999999, "99:59" ) );
}

static void the_ring_size()
{
	CHECK( ringRadius( 0.0f ) == DEFAULT_RADIUS );
	CHECK( ringRadius( -1.0f ) == DEFAULT_RADIUS );
	CHECK( ringRadius( 10.0f ) == MIN_RADIUS );
	CHECK( ringRadius( 250.0f ) == 250.0f );
	CHECK( ringRadius( 5000.0f ) == MAX_RADIUS );
}

/// GXStrikes.ini: Strikes = Off switches the warnings off, WarnSeconds sets the early warning.
static void settings_from_the_file()
{
	CHECK( settingsIn( "" ).on && settingsIn( "" ).warnSeconds == 60 );
	CHECK( settingsIn( nullptr ).on && settingsIn( nullptr ).warnSeconds == 60 );
	CHECK( !settingsIn( "Strikes = Off" ).on );
	CHECK( !settingsIn( "strikes=no\r\n" ).on );
	CHECK( !settingsIn( "  STRIKES = 0" ).on );
	CHECK( settingsIn( "Strikes = On" ).on );
	CHECK( settingsIn( "Strikeset = Off" ).on );
	CHECK( settingsIn( "; Strikes = Off" ).on );
	CHECK( settingsIn( "WarnSeconds = 90" ).warnSeconds == 90 );
	CHECK( settingsIn( "Strikes = Off\r\nWarnSeconds = 30\r\n" ).warnSeconds == 30 );
	CHECK( !settingsIn( "WarnSeconds = 30\nStrikes = Off" ).on );
	CHECK( settingsIn( "WarnSeconds = 3" ).warnSeconds == MIN_WARN_SECONDS );
	CHECK( settingsIn( "WarnSeconds = 99999999999" ).warnSeconds == MAX_WARN_SECONDS );
	CHECK( settingsIn( "WarnSeconds = soon" ).warnSeconds == 60 );
	CHECK( settingsIn( "WarnSeconds = 45\nWarnSeconds = 90" ).warnSeconds == 45 );
}

/// A fired power leaves a ring that goes after its time; the same strike again only renews it.
static void rings_of_fired_powers()
{
	State s;
	reset( s );
	tick( s, 100 );
	CHECK( fired( s, "SCUD STORM", 500.0f, 600.0f, 300.0f, 100, 450 ) );
	CHECK( s.strikeCount == 1 && s.strikes[0].until == 550 && s.strikes[0].radius == 300.0f );
	CHECK( std::strcmp( s.strikes[0].name, "SCUD STORM" ) == 0 );
	CHECK( !fired( s, "SCUD STORM", 510.0f, 600.0f, 300.0f, 130, 450 ) );		// the same strike, a step later
	CHECK( s.strikeCount == 1 && s.strikes[0].until == 580 && s.strikes[0].from == 100 );
	CHECK( fired( s, "SCUD STORM", 900.0f, 600.0f, 300.0f, 130, 450 ) );			// a second launcher, elsewhere
	CHECK( fired( s, "CARPET BOMB", 500.0f, 600.0f, 120.0f, 130, 450 ) );		// another power on the same spot
	CHECK( s.strikeCount == 3 );
	tick( s, 579 );
	CHECK( s.strikeCount == 3 );
	tick( s, 580 );
	CHECK( s.strikeCount == 0 );

	// more strikes than the list holds: the oldest leaves, nothing overflows
	for( int i = 0; i < MAX_STRIKES + 3; ++i )
		CHECK( fired( s, "NUKE", 1000.0f * (float)i, 0.0f, 200.0f, 600, 450 ) );
	CHECK( s.strikeCount == MAX_STRIKES );
	CHECK( s.strikes[0].x == 3000.0f && s.strikes[MAX_STRIKES - 1].x == 1000.0f * (float)( MAX_STRIKES + 2 ) );

	// a frame number that went back is a new match
	tick( s, 5 );
	CHECK( s.strikeCount == 0 && s.soonCount == 0 );
}

/// Superweapons inside the warning time are listed soonest first; a newly listed one is worth a siren, once.
static void superweapons_ready_soon()
{
	State s;
	reset( s );
	beginSoon( s );
	CHECK( !soon( s, 7, "SCUD STORM", 61, 0.0f, 0.0f, 60 ) );		// not yet
	CHECK( !soon( s, 7, "SCUD STORM", 0, 0.0f, 0.0f, 60 ) );			// ready already: the game says so itself
	CHECK( s.soonCount == 0 );
	CHECK( soon( s, 7, "SCUD STORM", 60, 10.0f, 20.0f, 60 ) );		// new: siren
	CHECK( soon( s, 9, "NEUTRON MISSILE", 12, 30.0f, 40.0f, 60 ) );
	endSoon( s );
	CHECK( s.soonCount == 2 && s.soon[0].id == 9 && s.soon[0].seconds == 12 && s.soon[1].id == 7 );
	CHECK( s.soon[1].x == 10.0f && std::strcmp( s.soon[0].name, "NEUTRON MISSILE" ) == 0 );

	beginSoon( s );
	CHECK( !soon( s, 7, "SCUD STORM", 59, 10.0f, 20.0f, 60 ) );	// told already
	CHECK( !soon( s, 9, "NEUTRON MISSILE", 11, 30.0f, 40.0f, 60 ) );
	endSoon( s );

	beginSoon( s );		// the missile fired; the scud counts on
	CHECK( !soon( s, 7, "SCUD STORM", 58, 10.0f, 20.0f, 60 ) );
	endSoon( s );
	CHECK( s.soonCount == 1 && s.soon[0].id == 7 );

	beginSoon( s );		// minutes later the missile is back inside the warning time: a siren again
	CHECK( soon( s, 9, "NEUTRON MISSILE", 60, 30.0f, 40.0f, 60 ) );
	endSoon( s );

	// more than the list holds: the soonest stay
	beginSoon( s );
	for( unsigned i = 0; i < MAX_SOON + 4; ++i )
		soon( s, 100 + i, "X", 50 - (int)i, 0.0f, 0.0f, 60 );
	endSoon( s );
	CHECK( s.soonCount == MAX_SOON && s.soon[0].seconds == 50 - ( MAX_SOON + 3 ) );
	for( int i = 1; i < s.soonCount; ++i )
		CHECK( s.soon[i - 1].seconds <= s.soon[i].seconds );

	// a longer warning time lists more
	beginSoon( s );
	CHECK( soon( s, 500, "SCUD STORM", 85, 0.0f, 0.0f, 90 ) );
	endSoon( s );
	CHECK( s.soonCount == 1 );
}

int main()
{
	a_readable_name();
	harmless_powers_stay_quiet();
	the_clock();
	the_ring_size();
	settings_from_the_file();
	rings_of_fired_powers();
	superweapons_ready_soon();

	if( s_failed != 0 )
	{
		std::printf( "%d check(s) FAILED\n", s_failed );
		return 1;
	}
	std::printf( "GXStrikeWarn.h: all checks passed\n" );
	return 0;
}