// Host test for GameClient/GXButtonNamesCore.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\button_names_core_test.cpp && button_names_core_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXButtonNamesCore.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static int fakeWidth( const std::string &line, int points )
{
	return (int)line.size() * points / 2;
}

int main()
{
	using namespace gxnames;

	// ---- the list
	{
		const std::string text =
			"\xEF\xBB\xBF# made by a builder\r\n"
			"B\tCommand_ConstructChinaTankOverlord\tOverlord\ttank\tlater\tnow\t\t\t\r\n"
			"\r\n"
			"B\tCommand_Plain\t\r\n"
			"T\tChinaTankOverlord\tOverlord\ttank\toff\tnow\tdetect\thide\t1\n"
			"U\tUpgrade_ChinaChainGuns\tChain Guns\n"
			"B\tCommand_Reactor\tReactor\tbuilding\t\t\t\t\t\t+5\n"
			"B\tCommand_Turret\tTurret\tbuilding\t\tnow\t\t\t1\t-4\r\n"
			"B\tCommand_Odd\tOdd\tbuilding\t\t\t\t\t\tmany\n"
			"B\tCommand_Huge\tHuge\tbuilding\t\t\t\t\t\t-99999999999999999999\n"
			"X\tNotARow\tNo\n"
			"B\n"
			"B\tcommand_second\tFirst\n"
			"B\tCommand_Second\tSecond\n";
		const List list = parseList( text.c_str(), text.size() );
		CHECK( list.loaded );
		CHECK( list.buttons.size() == 7 );
		CHECK( list.things.size() == 1 );
		CHECK( list.upgrades.size() == 1 );
		const Row *r = find( list.buttons, "command_constructchinatankoverlord" );
		CHECK( r != nullptr && r->name == "Overlord" && r->kind == "tank" && r->air == "later" && r->ground == "now" );
		CHECK( r != nullptr && r->detect.empty() && r->hide.empty() && !r->power );
		CHECK( r != nullptr && r->energy == 0 );	// a row of the list before the power number: none
		r = find( list.buttons, "Command_Reactor" );
		CHECK( r != nullptr && r->energy == 5 && !r->power );
		r = find( list.buttons, "Command_Turret" );
		CHECK( r != nullptr && r->energy == -4 && r->power && r->ground == "now" );
		r = find( list.buttons, "Command_Odd" );
		CHECK( r != nullptr && r->energy == 0 );	// not a number: none
		r = find( list.buttons, "Command_Huge" );
		CHECK( r != nullptr && r->energy == -9999 );	// kept small: the drawing adds it to the player's power
		r = find( list.buttons, "COMMAND_PLAIN" );
		CHECK( r != nullptr && r->name.empty() );	// a row with an empty name: draw none
		CHECK( find( list.buttons, "Command_Missing" ) == nullptr );
		CHECK( find( list.buttons, nullptr ) == nullptr );
		r = find( list.things, "ChinaTankOverlord" );
		CHECK( r != nullptr && r->power && r->detect == "detect" && r->hide == "hide" && r->air == "off" );
		r = find( list.upgrades, "Upgrade_ChinaChainGuns" );
		CHECK( r != nullptr && r->name == "Chain Guns" && r->kind.empty() );
		r = find( list.buttons, "Command_Second" );
		CHECK( r != nullptr && r->name == "Second" );	// the later row wins
	}
	{
		const List none = parseList( nullptr, 0 );
		CHECK( !none.loaded && none.buttons.empty() );
		const List empty = parseList( "", 0 );
		CHECK( empty.loaded && empty.buttons.empty() );
	}

	// ---- the settings
	{
		const std::string text = "; my settings\r\nNames = Off\r\nbadges=no ; none\r\nNameSize = 125\r\nNameFont = Rajdhani SemiBold\r\nColour = Red\r\n";
		const Settings s = parseSettings( text.c_str(), text.size() );
		CHECK( !s.names && !s.badges && s.nameSize == 125 && s.nameFont == "Rajdhani SemiBold" );
	}
	{
		const Settings d = parseSettings( nullptr, 0 );
		CHECK( d.names && d.badges && d.nameSize == 100 && d.nameFont.empty() );
		const std::string small = "NameSize = 5\nNames = On\nBadges = 1\n";
		CHECK( parseSettings( small.c_str(), small.size() ).nameSize == 60 );
		CHECK( parseSettings( small.c_str(), small.size() ).names );
		const std::string big = "NameSize = 900";
		CHECK( parseSettings( big.c_str(), big.size() ).nameSize == 160 );
		const std::string bad = "NameSize = big\nNames\n= Off\nBadges =\n";
		const Settings b = parseSettings( bad.c_str(), bad.size() );
		CHECK( b.nameSize == 100 && b.names && b.badges );
	}

	// ---- two lines
	{
		std::vector<std::string> l = twoLines( "Overlord" );
		CHECK( l.size() == 1 && l[0] == "Overlord" );
		l = twoLines( "Construction Dozer" );
		CHECK( l.size() == 2 && l[0] == "Construction" && l[1] == "Dozer" );
		l = twoLines( "EMP MiG Bomber" );	// "EMP" | "MiG Bomber" gap 7, "EMP MiG" | "Bomber" gap 1
		CHECK( l.size() == 2 && l[0] == "EMP MiG" && l[1] == "Bomber" );
		l = twoLines( "a b" );
		CHECK( l.size() == 2 && l[0] == "a" && l[1] == "b" );
		l = twoLines( "aa bb cc dd" );	// gaps 7, 1, 7... the middle cut
		CHECK( l.size() == 2 && l[0] == "aa bb" && l[1] == "cc dd" );
		l = twoLines( "ab cd ef" );	// gaps 3 and 3: the first smallest wins
		CHECK( l.size() == 2 && l[0] == "ab" && l[1] == "cd ef" );
	}

	// ---- the fit
	{
		Fit f = fit( "Overlord", 100, 20, 20, 8, fakeWidth );	// 8 * 20 / 2 = 80
		CHECK( f.points == 20 && f.lines.size() == 1 );
		f = fit( "Construction Dozer", 120, 20, 20, 8, fakeWidth );	// one line 180; "Construction" 120 at 20
		CHECK( f.points == 20 && f.lines.size() == 2 && f.lines[0] == "Construction" );
		f = fit( "Construction Dozer", 100, 20, 20, 8, fakeWidth );	// 12 * p / 2 <= 100 -> p = 16
		CHECK( f.points == 16 && f.lines.size() == 2 );
		f = fit( "Supercalifragilistic Expialidocious", 30, 20, 20, 8, fakeWidth );	// never fits
		CHECK( f.points == 8 && f.lines.size() == 2 );
		f = fit( "Overlord", 10, 20, 20, 8, fakeWidth );	// one word, never fits: one line at the smallest size
		CHECK( f.points == 8 && f.lines.size() == 1 );
		f = fit( "Tank", 100, 6, 6, 8, fakeWidth );	// minimum above the full size
		CHECK( f.points == 6 && f.lines.size() == 1 );
		f = fit( "Construction Dozer", 150, 20, 14, 8, fakeWidth );	// one line: 18 * p / 2 <= 150 -> p = 16
		CHECK( f.points == 16 && f.lines.size() == 1 );
		f = fit( "Construction Dozer", 120, 20, 14, 8, fakeWidth );	// one line needs 13: under the floor, so it wraps
		CHECK( f.points == 20 && f.lines.size() == 2 );
		f = fit( "Overlord", 100, 20, 30, 8, fakeWidth );	// a floor above the full size
		CHECK( f.points == 20 && f.lines.size() == 1 );
	}

	if( s_failed == 0 )
		printf( "button_names_core_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
