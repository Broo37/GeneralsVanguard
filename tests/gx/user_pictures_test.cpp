// Host test for which images show the user's own pictures, GameClient/GXUserPictures.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\user_pictures_test.cpp && user_pictures_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXUserPictures.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXUserPictures;

/// Just one picture of this image, and this one
static bool is( Group group, const char *image, const char *file, int side, int edge )
{
	int found = 0;
	bool same = false;
	for( const Picture &p : picturesOf( group ) )
		if( p.image == image )
		{
			++found;
			same = p.file == file && p.side == side && p.edge == edge;
		}
	return found == 1 && same;
}

static bool none( Group group, const char *image )
{
	for( const Picture &p : picturesOf( group ) )
		if( p.image == image )
			return false;
	return true;
}

static std::size_t count( Group group ) { return picturesOf( group ).size(); }

int main()
{
	// ---- without a list: the plain game's images
	CHECK( count( LOGOS ) == 3 && count( GENERALS ) == 3 && count( MEDALS ) == 27 && count( PORTRAITS ) == 40 );
	CHECK( is( LOGOS, "SAFactionLogoLg_US", "GXLogoSmall_usa.tga", 128, 16 ) && is( GENERALS, "GameinfoCHINA", "GXGeneral_china.tga", 128, 16 ) );
	CHECK( is( MEDALS, "TankGeneral_slvr", "GXMedal_tank.tga", 128, 16 ) && is( MEDALS, "TankGeneral_blue", "GXMedal_tank_over.tga", 128, 16 ) );
	CHECK( is( MEDALS, "TankGeneral_orng", "GXMedal_tank_picked.tga", 128, 16 ) );
	CHECK( none( MEDALS, "USAGeneral_slvr" ) && none( MEDALS, "ChinaGeneral_blue" ) && none( MEDALS, "GLAGeneral_orng" ) );		// the plain sides' medals
	CHECK( is( PORTRAITS, "PUStealth", "GXPortrait_stealth.tga", 1024, 0 ) && is( PORTRAITS, "PUStealth_S", "GXPortrait_stealth_small.tga", 512, 0 ) );
	CHECK( is( PORTRAITS, "PAAirGen_L", "GXPortrait_airforce_lost.tga", 1024, 0 ) && is( PORTRAITS, "PAAirGen_W", "GXPortrait_airforce_won.tga", 1024, 0 ) );
	CHECK( none( LOGOS, "My_Logo" ) && none( GENERALS, "My_Icon" ) && none( PORTRAITS, "My_Tank_L" ) );

	// ---- a mod's own images
	GXPackLists::lists() = GXPackLists::parse( "[LogoPictures]\nMy_Logo = GXLogo_usa.tga 512\n[GeneralPictures]\nMy_Icon = GXGeneral_tank.tga 128 16\n"
		"[MedalPictures]\nUSAGeneral = armor\n[PortraitPictures]\nMy_Tank_L = GXPortrait_tank.tga 1024\nMy_Tank_S = GXPortrait_tank_small.tga 512 0\n" );
	CHECK( count( LOGOS ) == 4 && count( GENERALS ) == 4 && count( MEDALS ) == 30 && count( PORTRAITS ) == 42 );
	CHECK( is( LOGOS, "My_Logo", "GXLogo_usa.tga", 512, 0 ) && is( GENERALS, "My_Icon", "GXGeneral_tank.tga", 128, 16 ) );
	CHECK( is( MEDALS, "USAGeneral_slvr", "GXMedal_armor.tga", 128, 16 ) && is( MEDALS, "USAGeneral_orng", "GXMedal_armor_picked.tga", 128, 16 ) );
	CHECK( is( PORTRAITS, "My_Tank_L", "GXPortrait_tank.tga", 1024, 0 ) && is( PORTRAITS, "My_Tank_S", "GXPortrait_tank_small.tga", 512, 0 ) );
	CHECK( is( LOGOS, "SAFactionLogoLg_US", "GXLogoSmall_usa.tga", 128, 16 ) && is( PORTRAITS, "PAAirGen", "GXPortrait_airforce.tga", 1024, 0 ) );

	// ---- a list's line for an image the engine knows counts; None leaves the game's own
	GXPackLists::lists() = GXPackLists::parse( "[GeneralPictures]\nGameinfoGLA = My_File.tga 64 4\nGameinfoCHINA = None\n"
		"[MedalPictures]\nTankGeneral = nuke\nDemoGeneral = None\n[PortraitPictures]\nPUStealth_L = My_Lost.tga 512\n" );
	CHECK( count( GENERALS ) == 2 && is( GENERALS, "GameinfoGLA", "My_File.tga", 64, 4 ) && none( GENERALS, "GameinfoCHINA" ) );
	CHECK( count( MEDALS ) == 24 && is( MEDALS, "TankGeneral_blue", "GXMedal_nuke_over.tga", 128, 16 ) && none( MEDALS, "DemoGeneral_slvr" ) );
	CHECK( count( PORTRAITS ) == 40 && is( PORTRAITS, "PUStealth_L", "My_Lost.tga", 512, 0 ) && is( PORTRAITS, "PUStealth_W", "GXPortrait_stealth_won.tga", 1024, 0 ) );

	// ---- a line that is not understood is left out, and the engine's own stays: no side, no room inside the edge, too large, a path
	GXPackLists::lists() = GXPackLists::parse( "[GeneralPictures]\nGameinfoGLA = My_File.tga\nA = My_File.tga 32 16\nB = My_File.tga 0\nC = My_File.tga 9000\n"
		"D = ../My_File.tga 128\nE = C:My_File.tga 128\n[MedalPictures]\nTankGeneral = ..\\tank\nF = a/b\n" );
	CHECK( count( GENERALS ) == 3 && is( GENERALS, "GameinfoGLA", "GXGeneral_gla.tga", 128, 16 ) );
	CHECK( count( MEDALS ) == 27 && is( MEDALS, "TankGeneral_slvr", "GXMedal_tank.tga", 128, 16 ) );

	if( s_failed == 0 )
		printf( "user_pictures_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
