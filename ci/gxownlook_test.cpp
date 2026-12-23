// Fork only: a stand-alone test of GameClient/GXOwnLook.h (the player HUD's picture look: the usage bar, centring, the
// picture's crop) and of the three GXHud.ini keys that switch it (GXSpectatorHud.h). Not part of Generals Vanguard and
// never in a pull request. Built and run by .github/workflows/test-own-look.yml against any branch's headers.

#define _CRT_SECURE_NO_WARNINGS		// GXSpectatorHud.h reads its file with fopen

#include "GameClient/GXOwnLook.h"
#include "GameClient/GXSpectatorHud.h"

#include <cstdio>

using namespace GXOwnLook;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool near( float a, float b ) { return a - b < 0.002f && b - a < 0.002f; }

/// The bar fills by power used out of power made, and never past its own width.
static void bar_fills_by_usage()
{
	CHECK( powerFill( 200, 0, 210 ) == 0 );
	CHECK( powerFill( 200, 105, 210 ) == 100 );
	CHECK( powerFill( 200, 210, 210 ) == 200 );
	CHECK( powerFill( 200, 400, 210 ) == 200 );
	CHECK( powerFill( 200, 0, 0 ) == 0 );
	CHECK( powerFill( 200, 5, 0 ) == 200 );
	CHECK( powerFill( 0, 5, 10 ) == 0 );
	CHECK( powerFill( 200, -5, 10 ) == 0 );
}

/// Green with room to spare, yellow from nine tenths used, red when more is used than made.
static void bar_warns_before_the_limit()
{
	CHECK( powerState( 127, 210 ) == POWER_OK );
	CHECK( powerState( 188, 210 ) == POWER_OK );
	CHECK( powerState( 189, 210 ) == POWER_NEAR );
	CHECK( powerState( 210, 210 ) == POWER_NEAR );
	CHECK( powerState( 211, 210 ) == POWER_OVER );
	CHECK( powerState( 0, 0 ) == POWER_OK );
	CHECK( powerState( 3, 0 ) == POWER_OVER );
}

/// A cell's content sits in the middle of the cell; content wider than the cell starts at the cell's edge.
static void content_is_centred()
{
	CHECK( centreStart( 100, 200, 80 ) == 160 );
	CHECK( centreStart( 100, 200, 81 ) == 159 );
	CHECK( centreStart( 100, 200, 260 ) == 100 );
}

/// The picture fills its box without being squashed: a wide one loses its sides evenly, a tall one keeps its top.
static void picture_is_cropped_to_fill()
{
	const Crop same = coverCrop( 1000, 300, 300 );
	CHECK( near( same.u0, 0.0f ) && near( same.u1, 1.0f ) && near( same.v0, 0.0f ) && near( same.v1, 1.0f ) );
	const Crop wide = coverCrop( 2000, 300, 300 );
	CHECK( near( wide.u0, 0.25f ) && near( wide.u1, 0.75f ) && near( wide.v0, 0.0f ) && near( wide.v1, 1.0f ) );
	const Crop tall = coverCrop( 500, 300, 300 );
	CHECK( near( tall.u0, 0.0f ) && near( tall.u1, 1.0f ) && near( tall.v0, 0.0f ) && near( tall.v1, 0.5f ) );
	const Crop bad = coverCrop( 0, 300, 0 );
	CHECK( near( bad.u0, 0.0f ) && near( bad.u1, 1.0f ) && near( bad.v0, 0.0f ) && near( bad.v1, 1.0f ) );
}

/// The three keys: absent means Vanguard's own look; values outside their range are pulled back in.
static void settings_keys()
{
	using namespace GXSpectatorHud;
	const Settings none = parseSettings( "SpectatorUI = generalsx\n" );
	CHECK( !none.playerIcons );
	CHECK( none.playerPowerBar == POWERBAR_OLD );
	CHECK( none.playerPicture == 0 );
	const Settings ours = parseSettings( "PlayerHudIcons = 1\nPlayerPowerBar = 1\nPlayerPicture = 750\n" );
	CHECK( ours.playerIcons );
	CHECK( ours.playerPowerBar == POWERBAR_USAGE );
	CHECK( ours.playerPicture == 750 );
	const Settings odd = parseSettings( "PlayerPowerBar = 9\nPlayerPicture = -4\n" );
	CHECK( odd.playerPowerBar == POWERBAR_OFF );
	CHECK( odd.playerPicture == 0 );
	// the game's own save leaves the three lines as the launcher wrote them
	const std::string kept = writeSettings( "PlayerHudIcons = 1\nPlayerPowerBar = 2\nPlayerPicture = 750\n", Settings() );
	const Settings back = parseSettings( kept );
	CHECK( back.playerIcons && back.playerPowerBar == POWERBAR_OFF && back.playerPicture == 750 );
}

int main()
{
	bar_fills_by_usage();
	bar_warns_before_the_limit();
	content_is_centred();
	picture_is_cropped_to_fill();
	settings_keys();
	if( s_failed == 0 )
		std::printf( "GXOwnLook: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
