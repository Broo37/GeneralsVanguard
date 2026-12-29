// Host test for the skirmish medals in GameClient/GXHonors.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\honors_core_test.cpp && honors_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXHonors.h"

#include <cstdio>
#include <cstring>
#include <string>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXHonors;

static std::string tip( Medal m, int count )
{
	char out[TIP_CHARS];
	tipText( m, count, out );
	return out;
}

int main()
{
	// ---- the table: twelve medals, each with its own key and picture, and three goals that go up
	{
		CHECK( COUNT == 12 );
		for( int i = 0; i < COUNT; ++i )
		{
			const Row &r = rowOf( (Medal)i );
			CHECK( r.key && *r.key && r.name && *r.name && r.deed && *r.deed && r.counted && *r.counted );
			CHECK( r.goal[0] > 0 && r.goal[0] < r.goal[1] && r.goal[1] < r.goal[2] );
			for( int j = 0; j < i; ++j )
				CHECK( strcmp( r.key, rowOf( (Medal)j ).key ) != 0 );
		}
	}

	// ---- steps
	{
		CHECK( tierOf( NUKE, 0 ) == NONE && tierOf( NUKE, 1 ) == BRONZE && tierOf( NUKE, 4 ) == BRONZE );
		CHECK( tierOf( NUKE, 5 ) == SILVER && tierOf( NUKE, 15 ) == GOLD && tierOf( NUKE, 9999 ) == GOLD );
		CHECK( nextGoal( NUKE, 0 ) == 1 && nextGoal( NUKE, 1 ) == 5 && nextGoal( NUKE, 5 ) == 15 && nextGoal( NUKE, 15 ) == 0 );
		CHECK( tierOf( NUKE, -3 ) == NONE );
	}

	// ---- whose thing it is: a player's base side, or a building's own side
	{
		CHECK( familyOf( "USA" ) == F_USA && familyOf( "America" ) == F_USA && familyOf( "AmericaLaserGeneral" ) == F_USA );
		CHECK( familyOf( "China" ) == F_CHINA && familyOf( "ChinaSpecialWeaponsGeneral" ) == F_CHINA );
		CHECK( familyOf( "GLA" ) == F_GLA && familyOf( "GLASalvageGeneral" ) == F_GLA );
		CHECK( familyOf( "Civilian" ) == F_NONE && familyOf( "" ) == F_NONE && familyOf( nullptr ) == F_NONE );
		CHECK( superOf( F_USA ) == PARTICLE && superOf( F_CHINA ) == NUKE && superOf( F_GLA ) == SCUD && superOf( F_NONE ) == COUNT );
		CHECK( winOf( F_USA ) == WIN_USA && winOf( F_CHINA ) == WIN_CHINA && winOf( F_GLA ) == WIN_GLA && winOf( F_NONE ) == COUNT );
	}

	// ---- the texts
	{
		CHECK( tip( NUKE, 3 ).find( "Fired so far: 3" ) != std::string::npos );
		CHECK( tip( NUKE, 3 ).find( "Next: silver at 5" ) != std::string::npos );
		CHECK( tip( NUKE, 0 ).find( "Next: bronze at 1" ) != std::string::npos );
		CHECK( tip( NUKE, 15 ).find( "Next:" ) == std::string::npos && tip( NUKE, 15 ).find( "Gold" ) != std::string::npos );
		char s[COUNT_CHARS];
		countText( NUKE, 3, s );
		CHECK( strcmp( s, "3 / 5" ) == 0 );
		countText( NUKE, 40, s );
		CHECK( strcmp( s, "40" ) == 0 );
		for( int i = 0; i < COUNT; ++i )
			CHECK( tip( (Medal)i, 2000000000 ).size() < TIP_CHARS - 1 && tip( (Medal)i, 0 ).size() < TIP_CHARS - 1 );
		char f[FILE_CHARS];
		fileName( NUKE, NONE, f );
		CHECK( strcmp( f, "GXHonor_Nuke_bronze.tga" ) == 0 );		// not earned yet: the bronze one, drawn dark
		fileName( BUILDINGS, GOLD, f );
		CHECK( strcmp( f, "GXHonor_Buildings_gold.tga" ) == 0 );
	}

	// ---- counting from the match's own score sheet
	{
		Watch w;
		int add[SAMPLES];
		int now[SAMPLES] = { 5, 6, 7, 8, 9 };
		CHECK( !step( w, 100, 30, now, add ) );		// the first look at a match only takes its numbers down
		now[0] = 7;
		CHECK( step( w, 130, 30, now, add ) && add[0] == 2 && add[1] == 0 && add[4] == 0 );
		CHECK( !step( w, 160, 30, now, add ) );
		now[0] = 6;		// a cancelled building is taken off the sheet again ...
		CHECK( !step( w, 190, 30, now, add ) );
		now[0] = 7;		// ... and the next one is not a new one
		CHECK( !step( w, 220, 30, now, add ) );
		now[0] = 8;
		CHECK( step( w, 250, 30, now, add ) && add[0] == 1 );

		int other[SAMPLES] = { 100, 100, 100, 100, 100 };
		CHECK( !step( w, 20, 30, other, add ) );		// the clock went back: another match, or an older save
		other[1] = 101;
		CHECK( step( w, 50, 30, other, add ) && add[1] == 1 && add[0] == 0 );
		other[1] = 500;
		CHECK( !step( w, 9000, 30, other, add ) );		// a jump ahead: a later save of another match
		forget( w );
		other[2] = 900;
		CHECK( !step( w, 9030, 30, other, add ) );
		other[2] = 901;
		CHECK( step( w, 9060, 30, other, add ) && add[2] == 1 );
	}

	// ---- adding up stops short of an overflow
	{
		CHECK( plus( 5, 3 ) == 8 && plus( MOST - 1, 10 ) == MOST && plus( -4, 1 ) == 1 && plus( 3, -2 ) == 3 );
	}

	// ---- the places in the menu's box: six by two, inside the box, never over each other, the same place for the mouse
	{
		const int sizes[3][2] = { { 1414, 317 }, { 566, 152 }, { 2122, 428 } };
		for( int s = 0; s < 3; ++s )
		{
			const int w = sizes[s][0], h = sizes[s][1], text = h / 9;
			for( int i = 0; i < COUNT; ++i )
			{
				const Cell c = cellOf( w, h, text, i );
				CHECK( c.size > 20 && c.x >= 0 && c.y >= topOf( h ) && topOf( h ) > 0 && c.x + c.size <= w && c.textY + text <= h );
				CHECK( c.textY >= c.y + c.size && c.textX == c.x + c.size / 2 );
				CHECK( medalAt( w, h, c.x + c.size / 2, c.y + c.size / 2 ) == i );
				CHECK( i % 6 == 0 || cellOf( w, h, text, i - 1 ).x + c.size <= c.x );
				CHECK( i < 6 || cellOf( w, h, text, i - 6 ).textY + text <= c.y );
			}
			CHECK( medalAt( w, h, -1, h / 2 ) == -1 && medalAt( w, h, 5, h ) == -1 && medalAt( w, h, w, h / 2 ) == -1 && medalAt( w, h, 5, 0 ) == -1 );
		}
	}

	printf( s_failed == 0 ? "all checks passed\n" : "%d checks FAILED\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
