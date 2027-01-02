// Rules of GXGirlPanel.h: the faction girl's own panel.
#include "GameClient/GXGirlPanel.h"

#include <cstdio>

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { std::printf( "FAILED line %d: %s\n", __LINE__, #what ); ++s_failed; } } while (0)

using namespace GXGirlPanel;

int main()
{
	// the switch in GXGirl.ini
	CHECK( panelIn( "" ) == PN_BOTH );		// no line: her own panel, body and close-up
	CHECK( panelIn( "Girls = On\nPlace = Right\n" ) == PN_BOTH );
	CHECK( panelIn( "Panel = Off\n" ) == PN_OFF );
	CHECK( panelIn( "panel=\"no\"\n" ) == PN_OFF );
	CHECK( panelIn( "Panel = Body\n" ) == PN_BODY );
	CHECK( panelIn( "Girls = On\r\npanel=both\r\n" ) == PN_BOTH );
	CHECK( panelIn( "Panel = \"Both\"\n" ) == PN_BOTH );
	CHECK( panelIn( "Panel = 1\n" ) == PN_BODY );
	CHECK( panelIn( "Panel = 2\n" ) == PN_BOTH );
	CHECK( panelIn( "Panel = Off\nPanel = Both\n" ) == PN_OFF );		// the first line counts
	CHECK( panelIn( "Panel = 0\n" ) == PN_OFF );
	CHECK( panelIn( "Panels = Off\n" ) == PN_BOTH );		// another key
	CHECK( panelIn( "Panel = sideways\n" ) == PN_BOTH );

	// what she said: the newest first, four at most
	{
		Log log;
		logReset( log );
		logAdd( log, 3, 1, 100, "first" );
		logAdd( log, 5, 1, 200, "second" );
		CHECK( log.count == 2 && log.entry[0].moment == 5 && log.entry[1].moment == 3 );
		CHECK( strcmp( log.entry[0].line, "second" ) == 0 );
		// the same card told again only changes its count
		logAdd( log, 5, 2, 200, "ignored" );
		CHECK( log.count == 2 && log.entry[0].count == 2 && strcmp( log.entry[0].line, "second" ) == 0 );
		// the same moment as a new card is a new entry
		logAdd( log, 5, 1, 900, "third" );
		CHECK( log.count == 3 && log.entry[0].from == 900 );
		logAdd( log, 1, 1, 1000, "fourth" );
		logAdd( log, 2, 1, 1100, "fifth" );
		CHECK( log.count == LOG_MAX );
		CHECK( log.entry[0].moment == 2 && log.entry[3].moment == 5 && log.entry[3].from == 200 );		// "first" fell out
		logCount( log, 2, 1100, 7 );
		CHECK( log.entry[0].count == 7 );
		logCount( log, 2, 5555, 9 );
		CHECK( log.entry[0].count == 7 );
		logAdd( log, 4, 1, 1200, nullptr );
		CHECK( log.entry[0].line[0] == 0 );
		char longLine[400];
		memset( longLine, 'x', sizeof( longLine ) - 1 );
		longLine[sizeof( longLine ) - 1] = 0;
		logAdd( log, 6, 1, 1300, longLine );
		CHECK( strlen( log.entry[0].line ) == LOG_CHARS - 1 );
	}

	// a click on her
	{
		Poke poke;
		pokeReset( poke );
		CHECK( pokeTick( poke, 10000 ) == POKE_FIRST );
		CHECK( pokeTick( poke, 10500 ) == POKE_AGAIN );
		CHECK( pokeTick( poke, 11000 ) == POKE_AGAIN );
		CHECK( pokeTick( poke, 11500 ) == POKE_ANNOYED );
		CHECK( pokeTick( poke, 12000 ) == POKE_ANNOYED );
		CHECK( pokeTick( poke, 12000 + POKE_AGAIN_MS ) == POKE_FIRST );		// left alone: forgiven
		pokeReset( poke );
		CHECK( pokeTick( poke, 0xFFFFFFF0u ) == POKE_FIRST );
		CHECK( pokeTick( poke, 5u ) == POKE_AGAIN );		// the clock wrapped
	}
	for (int girl = -1; girl < 4; ++girl)
		for (int level = POKE_FIRST; level <= POKE_ANNOYED; ++level)
			for (unsigned salt = 0; salt < 2; ++salt)
				CHECK( pokeLine( girl, level, salt ) != nullptr && pokeLine( girl, level, salt )[0] != 0 );
	CHECK( strstr( pokeLine( 1, POKE_FIRST, 0 ), "General" ) != nullptr );
	CHECK( strstr( pokeLine( 2, POKE_FIRST, 0 ), "Boss" ) != nullptr );
	CHECK( strcmp( pokeLine( 7, POKE_FIRST, 0 ), pokeLine( 0, POKE_FIRST, 0 ) ) == 0 );
	CHECK( strcmp( pokeHeadline( POKE_ANNOYED ), "HEY!" ) == 0 && strcmp( pokeHeadline( POKE_FIRST ), "YES?" ) == 0 );

	// her mood
	CHECK( moodFor( true, true, 0 ) == MOOD_PANIC );
	CHECK( moodFor( false, true, 0 ) == MOOD_ALERT );
	CHECK( moodFor( false, false, 0 ) == MOOD_HAPPY );
	CHECK( moodFor( false, false, HAPPY_SECONDS - 1 ) == MOOD_HAPPY );
	CHECK( moodFor( false, false, HAPPY_SECONDS ) == MOOD_CALM );
	CHECK( moodFor( false, false, -1 ) == MOOD_CALM );
	CHECK( strcmp( moodWord( MOOD_ALERT ), "ALERT" ) == 0 && strcmp( moodWord( MOOD_ANGRY ), "ANGRY" ) == 0 );
	{
		float u0, v0, u1, v1;
		bodyBox( u0, v0, u1, v1 );
		CHECK( u0 >= 0.0f && u0 < u1 && u1 <= 1.0f && v0 >= 0.0f && v0 < v1 && v1 <= 1.0f );
		CHECK( u1 - u0 < v1 - v0 );		// she is taller than wide
	}

	// her breath: back where it began after one breath, never beyond its reach
	CHECK( breath( 0, 3 ) == 0 );
	CHECK( breath( BREATH_MS / 4, 3 ) == 3 );
	CHECK( breath( BREATH_MS * 3 / 4, 3 ) == -3 );
	CHECK( breath( BREATH_MS, 3 ) == 0 );
	for (unsigned ms = 0; ms < 2 * BREATH_MS; ms += 37)
		CHECK( breath( ms, 3 ) >= -3 && breath( ms, 3 ) <= 3 );
	CHECK( breath( 1234, 0 ) == 0 );

	// the panel in the corner, 2560 x 1600: free from 1857 to 2225, under the crest from 1339 on
	{
		const Box b = panelFor( 1857, 2225, 1339, 1600, 370, 258, 6 );
		CHECK( b.w == 356 && b.h == 255 );		// as wide and as tall as the corner lets it
		CHECK( b.x == 1863 && b.y + b.h == 1594 && b.y >= 1339 );
		const Box roomy = panelFor( 1000, 1600, 700, 1080, 250, 174, 4 );
		CHECK( roomy.w == 250 && roomy.h == 174 && roomy.y == 1080 - 4 - 174 );
		CHECK( roomy.x - 1004 == 1596 - (roomy.x + roomy.w) );		// in the middle
		CHECK( panelFor( 1000, 1100, 700, 1080, 250, 174, 4 ).w == 0 );		// too narrow
		CHECK( panelFor( 1000, 1600, 1000, 1080, 250, 174, 4 ).w == 0 );		// too low
		CHECK( panelFor( 1000, 900, 700, 1080, 250, 174, 4 ).w == 0 );
	}

	if (s_failed == 0)
		std::printf( "girl_panel_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
