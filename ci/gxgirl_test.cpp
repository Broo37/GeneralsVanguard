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

/// Her tips: money that piles up, a builder with nothing to do, and the report at a victory.
static void her_tips()
{
	CHECK( is( M_MONEY_PILING, D_NOTE, F_CALM, T_AMBER ) );
	CHECK( is( M_IDLE_BUILDER, D_NOTE, F_CALM, T_AMBER ) );
	CHECK( isTip( M_MONEY_PILING ) && isTip( M_IDLE_BUILDER ) && !isTip( M_UNDER_ATTACK ) && !isTip( M_VICTORY ) );
	CHECK( std::strcmp( headlineMany( M_IDLE_BUILDER ), "IDLE BUILDERS" ) == 0 );
	CHECK( !joins( M_IDLE_BUILDER ) && joins( M_BUILDING_DONE ) && joins( M_UPGRADE_DONE ) && !joins( M_UNIT_LOST ) );

	// the file: on with the usual numbers unless it says otherwise; 0 switches one tip off
	Settings s = settingsIn( "" );
	CHECK( s.tips && s.moneyAt == 10000 && s.moneySeconds == 60 && s.idleSeconds == 30 );
	s = settingsIn( "Tips = Off\n" );
	CHECK( !s.tips && s.on );
	s = settingsIn( "TipMoney = 25000\r\nTipMoneySeconds = 90\r\nTipIdleSeconds = 0\r\n" );
	CHECK( s.tips && s.moneyAt == 25000 && s.moneySeconds == 90 && s.idleSeconds == 0 );
	s = settingsIn( "TipMoney = lots\nTipIdleSeconds = -5\n" );
	CHECK( s.moneyAt == 10000 && s.idleSeconds == 30 );		// no number: the usual
	s = settingsIn( "TipMoney = 99999999999999999999\n" );
	CHECK( s.moneyAt == 1000000000u );										// never past what fits

	// "Tips = Off" swallows a tip and nothing else
	State st;
	reset( st );
	Settings off = defaults();
	off.tips = false;
	CHECK( tell( st, off, M_MONEY_PILING, 200 * FPS, FPS, false ) == -1 );
	CHECK( tell( st, off, M_IDLE_BUILDER, 200 * FPS, FPS, false ) == -1 );
	CHECK( tell( st, off, M_UNDER_ATTACK, 200 * FPS, FPS, false ) == D_NOTE );
	CHECK( tell( st, defaults(), M_MONEY_PILING, 200 * FPS, FPS, false ) == D_NOTE );

	// money: told once it stayed at the number for the whole time, never in the first two minutes
	MoneyWatch w;
	reset( w );
	CHECK( !moneyTick( w, 12000, 10 * FPS, FPS, 10000, 60 ) );		// begins to count
	CHECK( !moneyTick( w, 12000, 69 * FPS, FPS, 10000, 60 ) );		// 59 s
	CHECK( !moneyTick( w, 12000, 71 * FPS, FPS, 10000, 60 ) );		// long enough, but the match is young
	CHECK( !moneyTick( w, 12000, 119 * FPS, FPS, 10000, 60 ) );
	CHECK( moneyTick( w, 12000, 120 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 50000, 500 * FPS, FPS, 10000, 60 ) );		// still the same pile: not again
	// under the number and back: counts anew, and waits for the three minutes since she last said it
	CHECK( !moneyTick( w, 9999, 510 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 10000, 520 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 10000, 579 * FPS, FPS, 10000, 60 ) );
	CHECK( moneyTick( w, 10000, 580 * FPS, FPS, 10000, 60 ) );
	reset( w );
	CHECK( !moneyTick( w, 12000, 300 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 9000, 330 * FPS, FPS, 10000, 60 ) );		// a dip starts the time over
	CHECK( !moneyTick( w, 12000, 331 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 12000, 390 * FPS, FPS, 10000, 60 ) );
	CHECK( moneyTick( w, 12000, 391 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 9000, 400 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 12000, 401 * FPS, FPS, 10000, 60 ) );
	CHECK( !moneyTick( w, 12000, 470 * FPS, FPS, 10000, 60 ) );		// a minute over the number, said 79 s ago
	CHECK( moneyTick( w, 12000, 571 * FPS, FPS, 10000, 60 ) );		// three minutes after the last time
	reset( w );
	CHECK( !moneyTick( w, 99999, 900 * FPS, FPS, 0, 60 ) );				// 0: off
	CHECK( !moneyTick( w, 99999, 9000 * FPS, FPS, 10000, 0 ) );

	// builders: who is idle since when; told when one stood for the whole time, with how many and which one
	IdleSeen seen;
	reset( seen );
	unsigned who = 0;
	idleAdd( seen, 7, 100 * FPS );
	idleAdd( seen, 9, 110 * FPS );
	idleAdd( seen, 7, 125 * FPS );		// known already: its time stays
	CHECK( seen.count == 2 );
	CHECK( idleLong( seen, 129 * FPS, FPS, 30, &who ) == 0 );
	CHECK( idleLong( seen, 130 * FPS, FPS, 30, &who ) == 1 && who == 7 );
	CHECK( idleLong( seen, 140 * FPS, FPS, 30, &who ) == 2 && who == 7 );
	idleRemove( seen, 7 );
	idleRemove( seen, 12345 );				// never seen: nothing happens
	CHECK( seen.count == 1 );
	CHECK( idleLong( seen, 140 * FPS, FPS, 30, &who ) == 1 && who == 9 );
	CHECK( idleLong( seen, 140 * FPS, FPS, 0, &who ) == 0 );		// 0: off
	for( unsigned id = 100; id < 100 + 2 * MAX_IDLE; ++id )
		idleAdd( seen, id, 150 * FPS );												// more than fit: the rest is left out
	CHECK( seen.count == MAX_IDLE );
	IdleWatch iw;
	reset( iw );
	CHECK( !idleTick( iw, 2, 100 * FPS, FPS ) );		// the first two minutes
	CHECK( !idleTick( iw, 0, 200 * FPS, FPS ) );
	CHECK( idleTick( iw, 2, 200 * FPS, FPS ) );
	CHECK( !idleTick( iw, 2, 319 * FPS, FPS ) );		// at most every two minutes
	CHECK( idleTick( iw, 1, 320 * FPS, FPS ) );

	// the victory: always the whole girl, also right after another special moment, and she stays to be read
	reset( st );
	CHECK( tell( st, defaults(), M_RANK_UP, 300 * FPS, FPS, false ) == D_BUDDY );
	CHECK( tell( st, defaults(), M_OWN_SUPER_READY, 310 * FPS, FPS, false ) == D_NOTE );
	CHECK( tell( st, defaults(), M_VICTORY, 320 * FPS, FPS, false ) == D_BUDDY );
	CHECK( st.buddy.until == ( 320 + VICTORY_SECONDS ) * FPS );
	static_assert( VICTORY_SECONDS > BUDDY_SECONDS, "the victory stays longer" );

	// the match's length for the card
	char clock[16];
	clockText( 0, FPS, clock );
	CHECK( std::strcmp( clock, "0:00" ) == 0 );
	clockText( ( 12 * 60 + 5 ) * FPS, FPS, clock );
	CHECK( std::strcmp( clock, "12:05" ) == 0 );
	clockText( ( 2 * 3600 + 3 * 60 + 9 ) * FPS, FPS, clock );
	CHECK( std::strcmp( clock, "2:03:09" ) == 0 );
	clockText( 100, 0, clock );
	CHECK( std::strcmp( clock, "0:00" ) == 0 );
}

/// Her reminders: promotion points nobody spent, a power standing ready, a factory with nothing to build. Each is
/// told once for what it is about, never in a match's first minutes, and never two of them close together.
static void her_reminders()
{
	CHECK( is( M_SPARE_POINTS, D_NOTE, F_EXPLAIN, T_AMBER ) );
	CHECK( is( M_POWER_UNUSED, D_NOTE, F_EXPLAIN, T_AMBER ) );
	CHECK( is( M_IDLE_FACTORY, D_NOTE, F_EXPLAIN, T_AMBER ) );
	CHECK( isReminder( M_SPARE_POINTS ) && isReminder( M_POWER_UNUSED ) && isReminder( M_IDLE_FACTORY ) );
	CHECK( !isReminder( M_IDLE_BUILDER ) && !isReminder( M_MONEY_PILING ) && !isReminder( M_DEFEAT ) && !isTip( M_SPARE_POINTS ) );
	CHECK( std::strcmp( headlineMany( M_IDLE_FACTORY ), "FACTORIES IDLE" ) == 0 );
	CHECK( std::strcmp( headlineMany( M_SPARE_POINTS ), "PROMOTION POINTS TO SPEND" ) == 0 );
	CHECK( std::strcmp( headlineMany( M_POWER_UNUSED ), "POWERS ARE READY" ) == 0 );

	// the file: on with the usual times unless it says otherwise; 0 switches one of them off
	Settings s = settingsIn( "" );
	CHECK( s.reminders && s.pointsSeconds == 45 && s.powerSeconds == 90 && s.factorySeconds == 90 && s.factoryMoney == 2000 );
	s = settingsIn( "Reminders = Off\n" );
	CHECK( !s.reminders && s.tips && s.on );
	s = settingsIn( "Tips = Off\n" );
	CHECK( s.reminders && !s.tips );
	s = settingsIn( "RemindPointsSeconds = 5\r\nRemindPowerSeconds = 0\r\nRemindFactorySeconds = 7\r\nRemindFactoryMoney = 300\r\n" );
	CHECK( s.pointsSeconds == 5 && s.powerSeconds == 0 && s.factorySeconds == 7 && s.factoryMoney == 300 );

	// "Reminders = Off" swallows a reminder and nothing else; "Tips = Off" leaves them alone
	State st;
	reset( st );
	Settings off = defaults();
	off.reminders = false;
	CHECK( tell( st, off, M_SPARE_POINTS, 200 * FPS, FPS, false ) == -1 );
	CHECK( tell( st, off, M_POWER_UNUSED, 200 * FPS, FPS, false ) == -1 );
	CHECK( tell( st, off, M_IDLE_FACTORY, 200 * FPS, FPS, false ) == -1 );
	CHECK( tell( st, off, M_IDLE_BUILDER, 200 * FPS, FPS, false ) == D_NOTE );
	Settings noTips = defaults();
	noTips.tips = false;
	CHECK( tell( st, noTips, M_IDLE_FACTORY, 200 * FPS, FPS, false ) == D_NOTE );

	// points: once they stood for the time; again only when their number grew
	PointWatch p;
	reset( p );
	CHECK( !pointsTick( p, 1, 100 * FPS, FPS, 45 ) );
	CHECK( !pointsTick( p, 1, 144 * FPS, FPS, 45 ) );
	CHECK( pointsTick( p, 1, 145 * FPS, FPS, 45 ) );
	pointsSaid( p );
	CHECK( !pointsTick( p, 1, 900 * FPS, FPS, 45 ) );			// told for this point: kept on purpose, she is quiet
	CHECK( !pointsTick( p, 3, 910 * FPS, FPS, 45 ) );			// a new rank: the time begins anew
	CHECK( !pointsTick( p, 3, 954 * FPS, FPS, 45 ) );
	CHECK( pointsTick( p, 3, 955 * FPS, FPS, 45 ) );
	CHECK( pointsTick( p, 3, 960 * FPS, FPS, 45 ) );				// due until it was really said
	pointsSaid( p );
	CHECK( !pointsTick( p, 2, 1200 * FPS, FPS, 45 ) );			// one was spent: the rest is old news
	CHECK( !pointsTick( p, 2, 1300 * FPS, FPS, 45 ) );
	CHECK( !pointsTick( p, 0, 1310 * FPS, FPS, 45 ) );			// all spent, or nothing left to buy
	CHECK( !pointsTick( p, 1, 1320 * FPS, FPS, 45 ) );
	CHECK( pointsTick( p, 1, 1365 * FPS, FPS, 45 ) );
	reset( p );
	CHECK( !pointsTick( p, 3, 100 * FPS, FPS, 0 ) && !pointsTick( p, 3, 9000 * FPS, FPS, 0 ) );		// 0: off

	// powers and factories: a list of what stands now, since when, and whether it was told
	StandList l;
	reset( l );
	standBegin( l );
	standSee( l, 7, 100 * FPS );
	standSee( l, 9, 100 * FPS );
	standEnd( l );
	CHECK( l.count == 2 );
	unsigned who = 0;
	CHECK( standDue( l, 189 * FPS, FPS, 90, &who ) == 0 );
	standBegin( l );
	standSee( l, 9, 150 * FPS );			// 7 was used: it is off the list; 9 keeps its time
	standSee( l, 11, 150 * FPS );
	standEnd( l );
	CHECK( l.count == 2 );
	CHECK( standDue( l, 190 * FPS, FPS, 90, &who ) == 1 && who == 9 );
	standSaid( l, 9 );
	CHECK( standDue( l, 230 * FPS, FPS, 90, &who ) == 0 );
	CHECK( standDue( l, 240 * FPS, FPS, 90, &who ) == 1 && who == 11 );
	standBegin( l );
	standSee( l, 9, 300 * FPS );
	standSee( l, 11, 300 * FPS );
	standEnd( l );
	CHECK( standDue( l, 900 * FPS, FPS, 90, &who ) == 1 && who == 11 );	// 9 was told and still stands: quiet
	standBegin( l );
	standSee( l, 11, 901 * FPS );
	standEnd( l );
	standBegin( l );
	standSee( l, 9, 950 * FPS );				// 9 was used and is ready again: news again, the other is gone
	standEnd( l );
	CHECK( l.count == 1 && standDue( l, 1039 * FPS, FPS, 90, &who ) == 0 );
	CHECK( standDue( l, 1040 * FPS, FPS, 90, &who ) == 1 && who == 9 );
	CHECK( standDue( l, 1040 * FPS, FPS, 0, &who ) == 0 );		// 0: off
	// several at once: how many, and the one standing longest
	reset( l );
	standBegin( l );
	standSee( l, 3, 50 * FPS );
	standEnd( l );
	standBegin( l );
	standSee( l, 5, 60 * FPS );
	standSee( l, 3, 60 * FPS );
	standEnd( l );
	CHECK( standDue( l, 200 * FPS, FPS, 90, &who ) == 2 && who == 3 );
	standSaid( l, 3 );
	standSaid( l, 5 );
	CHECK( standDue( l, 300 * FPS, FPS, 90, &who ) == 0 );
	// one note can stand for all that wait, also those that came a moment ago
	standBegin( l );
	standSee( l, 3, 310 * FPS );
	standSee( l, 5, 310 * FPS );
	standSee( l, 6, 310 * FPS );
	standSee( l, 8, 310 * FPS );
	standEnd( l );
	CHECK( standSayAll( l ) == 2 );									// 3 and 5 were told before
	CHECK( standSayAll( l ) == 0 && standDue( l, 900 * FPS, FPS, 90, &who ) == 0 );
	// more than fit: the rest is left out
	reset( l );
	standBegin( l );
	for( unsigned id = 1; id < 1 + 2 * MAX_STAND; ++id )
		standSee( l, id, 10 * FPS );
	standEnd( l );
	CHECK( l.count == MAX_STAND );

	// when a reminder may be told at all
	reset( st );
	RemindGate g;
	reset( g );
	CHECK( !mayRemind( g, st, 119 * FPS, FPS, false ) );			// a match's first two minutes
	CHECK( mayRemind( g, st, 120 * FPS, FPS, false ) );
	CHECK( !mayRemind( g, st, 120 * FPS, FPS, true ) );				// a strike is on its way: not now
	reminded( g, 120 * FPS );
	CHECK( !mayRemind( g, st, 164 * FPS, FPS, false ) );
	CHECK( mayRemind( g, st, 165 * FPS, FPS, false ) );				// 45 s between two of them
	CHECK( tell( st, defaults(), M_MONEY_PILING, 170 * FPS, FPS, false ) == D_NOTE );
	CHECK( !mayRemind( g, st, 180 * FPS, FPS, false ) );				// a tip was told a moment ago
	CHECK( mayRemind( g, st, 190 * FPS, FPS, false ) );
	// under attack: housekeeping waits for a calm moment, a power does not
	CHECK( !fighting( st, 200 * FPS, FPS ) );
	CHECK( tell( st, defaults(), M_UNDER_ATTACK, 200 * FPS, FPS, false ) == D_NOTE );
	CHECK( fighting( st, 200 * FPS, FPS ) && fighting( st, 224 * FPS, FPS ) && !fighting( st, 225 * FPS, FPS ) );
	// ... but a fight that never ends must not keep her quiet for good: three times the usual time
	CHECK( waitSeconds( 45, false ) == 45 && waitSeconds( 45, true ) == 135 && waitSeconds( 0, true ) == 0 );

	// powers come ready all the time in a long match: a note of them at most every three minutes
	reset( g );
	CHECK( mayRemindPower( g, 200 * FPS, FPS ) );
	powerReminded( g, 200 * FPS );
	CHECK( !mayRemindPower( g, 379 * FPS, FPS ) && mayRemindPower( g, 380 * FPS, FPS ) );
	CHECK( mayRemind( g, st, 300 * FPS, FPS, false ) );				// the other reminders do not wait for that
}

/// A lost match: she comforts, with the same report as at a victory.
static void after_a_defeat()
{
	CHECK( is( M_DEFEAT, D_BUDDY, F_CALM, T_AMBER ) );
	CHECK( std::strcmp( momentName( M_DEFEAT ), "Defeat" ) == 0 );
	Settings s = settingsIn( "" );
	CHECK( s.comfort );
	s = settingsIn( "Comfort = Off\n" );
	CHECK( !s.comfort && s.on && s.goodNews );

	State st;
	reset( st );
	Settings off = defaults();
	off.comfort = false;
	CHECK( tell( st, off, M_DEFEAT, 300 * FPS, FPS, false ) == -1 );
	CHECK( !st.buddyOn );
	// the whole girl, also right after another special moment, without the good news, and she stays to be read
	Settings warningsOnly = defaults();
	warningsOnly.goodNews = false;
	CHECK( tell( st, defaults(), M_RANK_UP, 300 * FPS, FPS, false ) == D_BUDDY );
	CHECK( tell( st, warningsOnly, M_DEFEAT, 310 * FPS, FPS, false ) == D_BUDDY );
	CHECK( st.buddy.moment == M_DEFEAT && st.buddy.until == ( 310 + VICTORY_SECONDS ) * FPS );
	CHECK( hasReport( M_DEFEAT ) && hasReport( M_VICTORY ) && !hasReport( M_RANK_UP ) );

	// what the file holds for her goes through as for every moment
	char line[LINE_CHARS];
	int index = -1;
	lineFor( "Line.Defeat.gla = We will be back.\n", M_DEFEAT, G_GLA, 0, -1, line, &index );
	CHECK( std::strcmp( line, "We will be back." ) == 0 );
	lineFor( "Line.PowerUnused.usa = Use it.\n", M_POWER_UNUSED, G_USA, 0, -1, line, &index );
	CHECK( std::strcmp( line, "Use it." ) == 0 );
}

int main()
{
	her_reminders();
	after_a_defeat();
	her_tips();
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
