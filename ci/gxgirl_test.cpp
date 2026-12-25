// Fork only: a stand-alone test of GameClient/GXGirl.h (the faction girls: which card, face and colour a moment
// gets, how often she may talk, whose girl it is, the GXGirl.ini settings and her lines). Not part of Generals
// Vanguard and never in a pull request. Built and run by .github/workflows/test-girl.yml.

#include "GameClient/GXGirl.h"

#include <cstdio>
#include <cstring>

using namespace GXGirl;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static const unsigned FPS = 30;

static bool is( Moment m, Design d, Face f, Tone t )
{
	return designOf( m ) == d && faceOf( m ) == f && toneOf( m ) == t;
}

/// The table of moments: which card, which face, which colour.
static void every_moment_has_its_card()
{
	CHECK( is( M_STRIKE_FIRED, D_SPEECH, F_PANIC, T_RED ) );
	CHECK( is( M_STRIKE_SOON, D_SPEECH, F_WORRIED, T_RED ) );
	CHECK( is( M_UNDER_ATTACK, D_NOTE, F_WORRIED, T_AMBER ) );
	CHECK( is( M_LOW_POWER, D_NOTE, F_WORRIED, T_AMBER ) );
	CHECK( is( M_NO_MONEY, D_NOTE, F_WORRIED, T_AMBER ) );
	CHECK( is( M_BUILDING_LOST, D_NOTE, F_ANGRY, T_AMBER ) );
	CHECK( is( M_UNIT_LOST, D_NOTE, F_ANGRY, T_AMBER ) );
	CHECK( is( M_STOLEN, D_NOTE, F_ANGRY, T_AMBER ) );
	CHECK( is( M_BUILDING_DONE, D_NOTE, F_HAPPY, T_GREEN ) );
	CHECK( is( M_UPGRADE_DONE, D_NOTE, F_HAPPY, T_GREEN ) );
	CHECK( is( M_MATCH_START, D_BUDDY, F_CALM, T_GREEN ) );
	CHECK( is( M_RANK_UP, D_BUDDY, F_HAPPY, T_GREEN ) );
	CHECK( is( M_OWN_SUPER_READY, D_BUDDY, F_HAPPY, T_GREEN ) );
	CHECK( is( M_VICTORY, D_BUDDY, F_HAPPY, T_GREEN ) );
	for( int m = 0; m < M_COUNT; ++m )
	{
		CHECK( momentName( (Moment)m )[0] != 0 );
		CHECK( headline( (Moment)m )[0] != 0 );
		CHECK( builtInCount( (Moment)m ) >= 2 );
		for( int i = 0; i < builtInCount( (Moment)m ); ++i )
			CHECK( builtInLine( (Moment)m, i )[0] != 0 && std::strlen( builtInLine( (Moment)m, i ) ) < LINE_CHARS );
	}
	CHECK( std::strcmp( momentName( M_BUILDING_DONE ), "BuildingDone" ) == 0 );
	CHECK( std::strcmp( momentName( M_STRIKE_FIRED ), "StrikeFired" ) == 0 );
	CHECK( std::strcmp( headline( M_BUILDING_DONE ), "BUILDING READY" ) == 0 );
}

/// The girl of the side the player's general belongs to.
static void whose_girl()
{
	CHECK( girlOf( "USA" ) == G_USA );		// the base side as the game's data spells it
	CHECK( girlOf( "usa" ) == G_USA );
	CHECK( girlOf( "America" ) == G_USA );		// the plain side, for a template without a base side
	CHECK( girlOf( "china" ) == G_CHINA );
	CHECK( girlOf( "GLA" ) == G_GLA );
	CHECK( girlOf( "gla" ) == G_GLA );
	CHECK( girlOf( "Boss" ) == G_NONE );
	CHECK( girlOf( "AmericaAirForce" ) == G_NONE );		// the base side is asked for, not the general's own
	CHECK( girlOf( "" ) == G_NONE );
	CHECK( girlOf( nullptr ) == G_NONE );

	char name[32];
	fileName( G_CHINA, F_PANIC, name );
	CHECK( std::strcmp( name, "GXGirl_china_panic.tga" ) == 0 );
	fileName( G_USA, F_HAPPY, name );
	CHECK( std::strcmp( name, "GXGirl_usa_happy.tga" ) == 0 );
	fileName( G_GLA, F_CALM, name );
	CHECK( std::strcmp( name, "GXGirl_gla_calm.tga" ) == 0 );
	fileName( G_NONE, F_CALM, name );
	CHECK( name[0] == 0 );

	float u0, v0, u1, v1;
	headBox( u0, v0, u1, v1 );
	CHECK( u0 >= 0.0f && v0 >= 0.0f && u1 <= 1.0f && v1 <= 1.0f && u1 > u0 && v1 > v0 );
	CHECK( ( u1 - u0 ) - ( v1 - v0 ) < 0.001f && ( v1 - v0 ) - ( u1 - u0 ) < 0.001f );		// a square
}

static void settings_from_the_file()
{
	Settings s = settingsIn( "" );
	CHECK( s.on && s.goodNews );
	s = settingsIn( nullptr );
	CHECK( s.on && s.goodNews );
	s = settingsIn( "Girls = Off\n" );
	CHECK( !s.on && s.goodNews );
	s = settingsIn( "girls=no\r\nGoodNews = 0\r\n" );
	CHECK( !s.on && !s.goodNews );
	s = settingsIn( "Line.BuildingDone = Yay\nGoodNews = Off\nGoodNews = On\n" );
	CHECK( s.on && !s.goodNews );		// the first line of a key counts
	s = settingsIn( "Girls = On\nGirls = Off\n" );
	CHECK( s.on );
}

static const Settings ALL_ON = { true, true };

/// She may not talk all the time.
static void how_often()
{
	State st;
	reset( st );
	CHECK( tell( st, ALL_ON, M_BUILDING_LOST, 100, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == 1 && st.notes[0].moment == M_BUILDING_LOST && st.notes[0].count == 1 );
	CHECK( st.notes[0].from == 100 && st.notes[0].until == 100 + NOTE_SECONDS * FPS );
	CHECK( tell( st, ALL_ON, M_BUILDING_LOST, 100 + 19 * FPS, FPS, false ) == -1 );		// the same kind too soon
	CHECK( tell( st, ALL_ON, M_BUILDING_LOST, 100 + 20 * FPS, FPS, false ) == D_NOTE );

	// finished buildings close together are one note
	reset( st );
	CHECK( tell( st, ALL_ON, M_BUILDING_DONE, 10, FPS, false ) == D_NOTE );
	CHECK( tell( st, ALL_ON, M_BUILDING_DONE, 40, FPS, false ) == D_NOTE );
	CHECK( tell( st, ALL_ON, M_BUILDING_DONE, 10 + 3 * FPS, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == 1 && st.notes[0].count == 3 );
	CHECK( st.notes[0].until == 10 + 3 * FPS + NOTE_SECONDS * FPS );
	// while that note still shows, the next building joins it, however late; and upgrades do the same
	CHECK( tell( st, ALL_ON, M_BUILDING_DONE, 10 + 6 * FPS, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == 1 && st.notes[0].count == 4 && st.notes[0].until == 10 + 6 * FPS + NOTE_SECONDS * FPS );
	// once it is gone, the next building gets a note of its own: none is swallowed for coming too soon
	tick( st, 10 + 6 * FPS + NOTE_SECONDS * FPS );
	CHECK( st.noteCount == 0 );
	CHECK( tell( st, ALL_ON, M_BUILDING_DONE, 10 + 6 * FPS + NOTE_SECONDS * FPS + 1, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == 1 && st.notes[0].count == 1 );
	reset( st );
	CHECK( tell( st, ALL_ON, M_UPGRADE_DONE, 10, FPS, false ) == D_NOTE );
	CHECK( tell( st, ALL_ON, M_UPGRADE_DONE, 10 + 2 * FPS, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == 1 && st.notes[0].count == 2 );
	tick( st, 10 + 2 * FPS + NOTE_SECONDS * FPS );
	CHECK( tell( st, ALL_ON, M_UPGRADE_DONE, 10 + 2 * FPS + NOTE_SECONDS * FPS + 1, FPS, false ) == D_NOTE );
	CHECK( std::strcmp( headlineMany( M_BUILDING_DONE ), "BUILDINGS READY" ) == 0 );
	CHECK( std::strcmp( headlineMany( M_UPGRADE_DONE ), "UPGRADES DONE" ) == 0 );
	CHECK( headlineMany( M_UNIT_LOST ) == nullptr );

	// at most three notes, the oldest leaves
	reset( st );
	tell( st, ALL_ON, M_BUILDING_LOST, 5, FPS, false );
	tell( st, ALL_ON, M_UNIT_LOST, 6, FPS, false );
	tell( st, ALL_ON, M_LOW_POWER, 7, FPS, false );
	CHECK( tell( st, ALL_ON, M_NO_MONEY, 8, FPS, false ) == D_NOTE );
	CHECK( st.noteCount == MAX_NOTES );
	CHECK( st.notes[0].moment == M_UNIT_LOST && st.notes[2].moment == M_NO_MONEY );

	// a note is over after its seconds
	tick( st, 6 + NOTE_SECONDS * FPS - 1 );
	CHECK( st.noteCount == 3 );
	tick( st, 6 + NOTE_SECONDS * FPS );
	CHECK( st.noteCount == 2 && st.notes[0].moment == M_LOW_POWER );
	tick( st, 8 + NOTE_SECONDS * FPS );
	CHECK( st.noteCount == 0 );
}

/// The whole girl on the HUD is for special moments, and never in the way of a danger.
static void the_buddy()
{
	State st;
	reset( st );
	CHECK( tell( st, ALL_ON, M_RANK_UP, 0, FPS, false ) == D_BUDDY );		// also at the very first frame
	CHECK( st.buddyOn && st.buddy.moment == M_RANK_UP && st.buddy.until == BUDDY_SECONDS * FPS );
	CHECK( st.noteCount == 0 );
	CHECK( tell( st, ALL_ON, M_OWN_SUPER_READY, 30 * FPS, FPS, false ) == D_NOTE );		// too soon for a second one
	CHECK( st.noteCount == 1 && st.notes[0].moment == M_OWN_SUPER_READY );
	tick( st, BUDDY_SECONDS * FPS );
	CHECK( !st.buddyOn );
	CHECK( tell( st, ALL_ON, M_VICTORY, 60 * FPS, FPS, false ) == D_BUDDY );

	reset( st );
	CHECK( tell( st, ALL_ON, M_MATCH_START, 90, FPS, true ) == D_NOTE );		// a danger card is on the screen
	CHECK( !st.buddyOn && st.noteCount == 1 );

	// a danger sends her off and is not kept here: the strike box shows it
	reset( st );
	tell( st, ALL_ON, M_RANK_UP, 10, FPS, false );
	CHECK( tell( st, ALL_ON, M_STRIKE_FIRED, 20, FPS, false ) == D_SPEECH );
	CHECK( !st.buddyOn && st.noteCount == 0 );
	CHECK( tell( st, ALL_ON, M_STRIKE_FIRED, 21, FPS, false ) == D_SPEECH );		// never swallowed
	CHECK( tell( st, ALL_ON, M_STRIKE_SOON, 22, FPS, true ) == D_SPEECH );
}

static void the_switches()
{
	const Settings noNews = { true, false };
	const Settings off = { false, true };
	State st;
	reset( st );
	CHECK( tell( st, noNews, M_BUILDING_DONE, 10, FPS, false ) == -1 );
	CHECK( tell( st, noNews, M_UPGRADE_DONE, 10, FPS, false ) == -1 );
	CHECK( tell( st, noNews, M_RANK_UP, 10, FPS, false ) == -1 );
	CHECK( tell( st, noNews, M_MATCH_START, 10, FPS, false ) == -1 );
	CHECK( st.noteCount == 0 && !st.buddyOn );
	CHECK( tell( st, noNews, M_UNDER_ATTACK, 10, FPS, false ) == D_NOTE );
	CHECK( tell( st, noNews, M_STRIKE_FIRED, 10, FPS, false ) == D_SPEECH );

	reset( st );
	for( int m = 0; m < M_COUNT; ++m )
		CHECK( tell( st, off, (Moment)m, 10, FPS, false ) == -1 );
	CHECK( st.noteCount == 0 && !st.buddyOn );

	tell( st, ALL_ON, M_UNIT_LOST, 10, FPS, false );
	tell( st, ALL_ON, M_RANK_UP, 10, FPS, false );
	reset( st );
	CHECK( st.noteCount == 0 && !st.buddyOn );
	CHECK( tell( st, ALL_ON, M_UNIT_LOST, 11, FPS, false ) == D_NOTE );		// nothing remembered from before
	CHECK( tell( st, ALL_ON, M_RANK_UP, 11, FPS, false ) == D_BUDDY );
}

static bool says( const char *ini, Moment m, Girl g, unsigned pick, int last, const char *want, int wantIndex )
{
	char out[LINE_CHARS];
	int index = -5;
	lineFor( ini, m, g, pick, last, out, &index );
	if( std::strcmp( out, want ) != 0 || index != wantIndex )
		std::printf( "  got \"%s\" index %d, wanted \"%s\" index %d\n", out, index, want, wantIndex );
	return std::strcmp( out, want ) == 0 && index == wantIndex;
}

/// Her lines: the file's own when it has some, else the built-in ones.
static void her_lines()
{
	char out[LINE_CHARS];
	int index = -1;
	lineFor( nullptr, M_BUILDING_DONE, G_USA, 0, -1, out, &index );
	CHECK( std::strcmp( out, builtInLine( M_BUILDING_DONE, 0 ) ) == 0 && index == 0 );
	lineFor( "", M_BUILDING_DONE, G_NONE, 1, -1, out, &index );
	CHECK( std::strcmp( out, builtInLine( M_BUILDING_DONE, 1 ) ) == 0 && index == 1 );
	lineFor( "", M_BUILDING_DONE, G_USA, 0, 0, out, &index );
	CHECK( index == 1 );		// not the same line twice in a row
	lineFor( "", M_BUILDING_DONE, G_USA, 7 + (unsigned)builtInCount( M_BUILDING_DONE ) * 3, -1, out, &index );
	CHECK( index == 7 % builtInCount( M_BUILDING_DONE ) );

	CHECK( says( "Line.BuildingDone = Yay\n", M_BUILDING_DONE, G_USA, 0, -1, "Yay", 0 ) );
	CHECK( says( "Girls = On\r\nline.buildingdone=  Yay  \r\n", M_BUILDING_DONE, G_CHINA, 5, -1, "Yay", 0 ) );
	const char *both = "Line.BuildingDone = Yay\nLine.BuildingDone.usa = Built!\nLine.BuildingDone.USA = Next one!\n";
	CHECK( says( both, M_BUILDING_DONE, G_USA, 0, -1, "Built!", 0 ) );
	CHECK( says( both, M_BUILDING_DONE, G_USA, 1, -1, "Next one!", 1 ) );
	CHECK( says( both, M_BUILDING_DONE, G_USA, 0, 0, "Next one!", 1 ) );
	CHECK( says( both, M_BUILDING_DONE, G_CHINA, 0, -1, "Yay", 0 ) );
	CHECK( says( both, M_BUILDING_DONE, G_NONE, 0, -1, "Yay", 0 ) );
	CHECK( says( "Line.BuildingDone.gla = Hah\n", M_BUILDING_DONE, G_USA, 0, -1, builtInLine( M_BUILDING_DONE, 0 ), 0 ) );
	CHECK( says( "Line.Nonsense = x\nLine.BuildingDoneX = y\nLine.BuildingDone.mars = z\n", M_UNIT_LOST, G_USA, 0, -1,
			builtInLine( M_UNIT_LOST, 0 ), 0 ) );
	CHECK( says( "Line.BuildingDone =\nLine.BuildingDone =   \n", M_BUILDING_DONE, G_USA, 0, -1,
			builtInLine( M_BUILDING_DONE, 0 ), 0 ) );		// an empty line is no line

	// a line that is too long is cut, and still ends
	char longIni[400] = "Line.RankUp = ";
	for( size_t i = std::strlen( longIni ), end = i + 300; i < end; ++i )
	{
		longIni[i] = 'a';
		longIni[i + 1] = 0;
	}
	lineFor( longIni, M_RANK_UP, G_GLA, 0, -1, out, &index );
	CHECK( std::strlen( out ) == LINE_CHARS - 1 );

	// odd bytes do not crash
	lineFor( "\xff\xfe=\n=\n = \nLine.\nLine.BuildingDone\nLine.BuildingDone.\n\x01\x02", M_BUILDING_DONE, G_USA, 3, 9, out, &index );
	CHECK( out[0] != 0 );
}

int main()
{
	every_moment_has_its_card();
	whose_girl();
	settings_from_the_file();
	how_often();
	the_buddy();
	the_switches();
	her_lines();

	if( s_failed != 0 )
	{
		std::printf( "%d check(s) FAILED\n", s_failed );
		return 1;
	}
	std::printf( "GXGirl.h: all checks passed\n" );
	return 0;
}
