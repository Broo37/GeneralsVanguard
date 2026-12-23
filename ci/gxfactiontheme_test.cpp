// Fork only: a stand-alone test of GameClient/GXFactionTheme.h (the player HUD's faction theme: which faction a side
// belongs to, its colours, the general's name and the plate's fit) and of the GXHud.ini key that switches it. Not part
// of Generals Vanguard and never in a pull request. Built and run by .github/workflows/test-faction-theme.yml.

#define _CRT_SECURE_NO_WARNINGS		// GXSpectatorHud.h reads its file with fopen

#include "GameClient/GXFactionTheme.h"
#include "GameClient/GXSpectatorHud.h"

#include <cstdio>
#include <cstring>
#include <cwchar>

using namespace GXFactionTheme;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

/// The base side decides; a side with no base side is read from its own name; anything else has no theme.
static void faction_of_a_side()
{
	CHECK( faction( "USA", "AmericaAirForceGeneral" ) == FACTION_USA );
	CHECK( faction( "China", "ChinaTankGeneral" ) == FACTION_CHINA );
	CHECK( faction( "GLA", "GLAToxinGeneral" ) == FACTION_GLA );
	CHECK( faction( "", "America" ) == FACTION_USA );
	CHECK( faction( "", "AmericaArmorGeneral" ) == FACTION_USA );
	CHECK( faction( "", "ChinaSpecialWeaponsGeneral" ) == FACTION_CHINA );
	CHECK( faction( "", "GLASalvageGeneral" ) == FACTION_GLA );
	CHECK( faction( "china", "x" ) == FACTION_CHINA );
	CHECK( faction( "gla", "x" ) == FACTION_GLA );
	CHECK( faction( "", "Observer" ) == FACTION_NONE );
	CHECK( faction( "", "" ) == FACTION_NONE );
	CHECK( faction( nullptr, nullptr ) == FACTION_NONE );
	CHECK( faction( "Civilian", "China" ) == FACTION_CHINA );		// an unknown base side falls back on the name
}

/// China is red, the USA blue, the GLA green: in the frame, the glass and the plate.
static void colours_follow_the_faction()
{
	const Faction all[3] = { FACTION_USA, FACTION_CHINA, FACTION_GLA };
	for( int i = 0; i < 3; ++i )
	{
		const Rgb f = frame( all[i] ), g = glass( all[i] ), d = deep( all[i] );
		const Rgb *each[3] = { &f, &g, &d };
		for( int k = 0; k < 3; ++k )
		{
			const Rgb &c = *each[k];
			if( all[i] == FACTION_USA )
				CHECK( c.b > c.r && c.b > c.g );
			else if( all[i] == FACTION_CHINA )
				CHECK( c.r > c.g && c.r > c.b );
			else
				CHECK( c.g > c.r && c.g > c.b );
			CHECK( c.r >= 0 && c.r <= 255 && c.g >= 0 && c.g <= 255 && c.b >= 0 && c.b <= 255 );
		}
		CHECK( f.r + f.g + f.b > g.r + g.g + g.b );		// the frame line is brighter than the glass under the buttons
	}
}

/// Each faction's crest is one of the game's own pictures.
static void crest_pictures()
{
	CHECK( std::strcmp( crestImage( FACTION_USA ), "SAFactionLogoLg_US" ) == 0 );
	CHECK( std::strcmp( crestImage( FACTION_CHINA ), "SNFactionLogoLg_China" ) == 0 );
	CHECK( std::strcmp( crestImage( FACTION_GLA ), "SUFactionLogoLg_GLA" ) == 0 );
	CHECK( crestImage( FACTION_NONE ) == nullptr );
}

/// Zero Hour's nine generals have a name and a title; any other side has neither (its display name is shown).
static void known_generals()
{
	CHECK( std::wcscmp( generalName( "ChinaTankGeneral" ), L"GENERAL KWAI" ) == 0 );
	CHECK( std::wcscmp( generalTitle( "ChinaTankGeneral" ), L"TANK GENERAL" ) == 0 );
	CHECK( std::wcscmp( generalName( "GLAToxinGeneral" ), L"DR. THRAX" ) == 0 );
	CHECK( std::wcscmp( generalTitle( "GLAToxinGeneral" ), L"TOXIN GENERAL" ) == 0 );
	CHECK( std::wcscmp( generalName( "americaairforcegeneral" ), L"GENERAL GRANGER" ) == 0 );
	CHECK( std::wcscmp( generalTitle( "AmericaAirForceGeneral" ), L"AIR FORCE GENERAL" ) == 0 );
	static const char *const nine[9] = { "AmericaAirForceGeneral", "AmericaLaserGeneral", "AmericaSuperWeaponGeneral",
		"ChinaTankGeneral", "ChinaInfantryGeneral", "ChinaNukeGeneral", "GLAToxinGeneral", "GLADemolitionGeneral",
		"GLAStealthGeneral" };
	for( int i = 0; i < 9; ++i )
		CHECK( generalName( nine[i] ) != nullptr && generalTitle( nine[i] ) != nullptr );
	CHECK( generalName( "America" ) == nullptr && generalTitle( "America" ) == nullptr );
	CHECK( generalName( "AmericaArmorGeneral" ) == nullptr );
	CHECK( generalName( "" ) == nullptr && generalName( nullptr ) == nullptr );
}

/// The plate takes its full width when the XP cell still has what it needs, shrinks to its pictures when not, and
/// goes when even those do not fit: the rank is never covered.
static void plate_leaves_room_for_the_rank()
{
	PlateFit a = fit( 400, 200, 180, 70 );
	CHECK( a.kind == PLATE_FULL && a.width == 180 );
	a = fit( 380, 200, 180, 70 );
	CHECK( a.kind == PLATE_FULL && a.width == 180 );
	a = fit( 379, 200, 180, 70 );
	CHECK( a.kind == PLATE_PICTURES && a.width == 70 );
	a = fit( 270, 200, 180, 70 );
	CHECK( a.kind == PLATE_PICTURES && a.width == 70 );
	a = fit( 269, 200, 180, 70 );
	CHECK( a.kind == PLATE_NONE && a.width == 0 );
	a = fit( 400, 200, 0, 0 );		// nothing to show
	CHECK( a.kind == PLATE_NONE && a.width == 0 );
	a = fit( 400, 200, 180, 0 );		// a name but no pictures: all or nothing
	CHECK( a.kind == PLATE_FULL && a.width == 180 );
	a = fit( 300, 200, 180, 0 );
	CHECK( a.kind == PLATE_NONE && a.width == 0 );
	a = fit( 0, 0, 180, 70 );
	CHECK( a.kind == PLATE_NONE && a.width == 0 );
}

/// PlayerHudTheme switches it; without the line it is off.
static void setting_is_read()
{
	CHECK( !GXSpectatorHud::Settings().playerTheme );
	CHECK( !GXSpectatorHud::parseSettings( "PlayerHudIcons = 1\r\n" ).playerTheme );
	const GXSpectatorHud::Settings on = GXSpectatorHud::parseSettings( "PlayerHudIcons = 1\r\nPlayerHudTheme = 1\r\n" );
	CHECK( on.playerTheme && on.playerIcons );
	CHECK( !GXSpectatorHud::parseSettings( "PlayerHudTheme = 0\r\n" ).playerTheme );
}
int main()
{
	faction_of_a_side();
	colours_follow_the_faction();
	crest_pictures();
	known_generals();
	plate_leaves_room_for_the_rank();
	setting_is_read();
	std::printf( "%d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
