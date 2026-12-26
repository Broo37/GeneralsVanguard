// Tests GameClient/GXTooltipCard.h on its own (no engine): cl /std:c++20 /W4 /WX /EHsc /I <Include> this file.
#include <cstdio>
#include <string>

#include "GameClient/GXTooltipCard.h"

static int failures = 0;

#define CHECK( what ) do { if( !( what ) ) { ++failures; std::printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static bool near( double a, double b ) { return a > b - 0.001 && a < b + 0.001; }

int main()
{
	using namespace GXTooltipCard;

	const std::wstring tank = L"Heavy tank.\n\n + STRONG vs. Tanks\n - WEAK vs. Aircraft\n\nHP 1100 \x00B7 Speed 20 \x00B7 Build 20s\nGround: Range 175 \x00B7 Dmg 80 [40/s]\nRequires: Propaganda Center";
	Stats s = statsOf( tank );
	CHECK( s.card() );
	CHECK( near( s.value[STAT_HP], 1100 ) && near( s.value[STAT_SPEED], 20 ) );
	CHECK( s.has[STAT_RANGE] && near( s.value[STAT_RANGE], 175 ) );
	CHECK( s.has[STAT_ATTACK] && near( s.value[STAT_ATTACK], 40 ) );
	CHECK( s.ground && !s.air && s.labelled );
	CHECK( lowerText( tank ) == L"Heavy tank.\n\n\x00A6 Tanks\n\x00A8 Aircraft\n\nRequires: Propaganda Center" );

	// the Tactical look: an icon letter before each word, the arrow letter for an upgrade
	const std::wstring tactical = L"Tank.\n\n\x00A6 STRONG vs. X\n\x00A8 WEAK vs. Y\n\n\x00AC HP 480 \x00B7 \x00AF Speed 37.5 \x00B7 \x00B4 Build 7.5s\nGround + Air: \x00B6 Range 150 \x00A4 200 \x00B7 \x00B8 Dmg 60 [30/s]";
	s = statsOf( tactical );
	CHECK( near( s.value[STAT_HP], 480 ) && near( s.value[STAT_SPEED], 37.5 ) && near( s.value[STAT_RANGE], 150 ) );
	CHECK( s.ground && s.air );
	// the upgraded range is not on a bar, so the weapon line stays
	CHECK( lowerText( tactical ) == L"Tank.\n\n\x00A6 X\n\x00A8 Y\n\nGround + Air: \x00B6 Range 150 \x00A4 200 \x00B7 \x00B8 Dmg 60 [30/s]" );

	// ground and air on a line each: both stay; the better range and the better damage go on the bars
	const std::wstring both = L"HP 300 \x00B7 Build 10s\nGround: Range 150 \x00B7 Dmg 60 [30/s]\nAir: Range 290 \x00B7 Dmg 8 [120/s]";
	s = statsOf( both );
	CHECK( near( s.value[STAT_RANGE], 290 ) && near( s.value[STAT_ATTACK], 120 ) && s.ground && s.air && !s.has[STAT_SPEED] );
	CHECK( lowerText( both ) == L"Ground: Range 150 \x00B7 Dmg 60 [30/s]\nAir: Range 290 \x00B7 Dmg 8 [120/s]" );

	// a weapon list: its rows are added up, and stay as text
	const std::wstring many = L"HP 99999\nGround:\nDmg 60 [30/s] \x00D7" L"2 + 5 [38/s] \x00D7" L"2\nInside: Dmg 10 [500/s]";
	s = statsOf( many );
	CHECK( near( s.value[STAT_ATTACK], 136 ) && s.ground && !s.air );
	CHECK( lowerText( many ) == L"Ground:\nDmg 60 [30/s] \x00D7" L"2 + 5 [38/s] \x00D7" L"2\nInside: Dmg 10 [500/s]" );

	// a building with power keeps its numbers line; a text without numbers is no card
	CHECK( lowerText( L"Reactor.\n\nHP 800 \x00B7 Power +5 \x00B7 Build 10s" ) == L"Reactor.\n\nHP 800 \x00B7 Power +5 \x00B7 Build 10s" );
	CHECK( !statsOf( L"Pierces.\n + STRONG vs. Bunkers\n Research 40s" ).card() );
	CHECK( !statsOf( L"" ).card() );
	CHECK( !statsOf( L"Ground: Range 150" ).card() );

	Best best;
	Stats a = statsOf( L"HP 1100 \x00B7 Speed 20\nGround: Range 175 \x00B7 Dmg 80 [40/s]" );
	Stats b = statsOf( L"HP 400 \x00B7 Speed 60\nGround: Range 350 \x00B7 Dmg 10 [70/s]" );
	best.add( a );
	best.add( b );
	CHECK( best.crown( a, STAT_HP ) && !best.crown( b, STAT_HP ) && best.crown( b, STAT_SPEED ) && best.crown( b, STAT_RANGE ) );
	CHECK( near( best.share( a, STAT_RANGE ), 0.5 ) && near( best.share( a, STAT_HP ), 1.0 ) );
	Best alone;
	alone.add( a );
	CHECK( !alone.crown( a, STAT_HP ) && near( alone.share( a, STAT_HP ), 1.0 ) );
	Best none;
	CHECK( near( none.share( a, STAT_HP ), 1.0 ) && near( none.share( Stats(), STAT_HP ), 0.0 ) );

	CHECK( numberText( 1100 ) == L"1100" && numberText( 37.5 ) == L"37.5" && numberText( 0 ) == L"0" );

	if( failures == 0 )
		std::printf( "gxtooltipcard_test: all passed\n" );
	return failures ? 1 : 0;
}
