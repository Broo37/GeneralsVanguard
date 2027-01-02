// Host test for the rules of the news feed. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\news_feed_test.cpp && news_feed_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXNewsFeed.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXNewsFeed;

// the engine's side, not used here
void gxNewsLine( const wchar_t *, bool, unsigned ) {}
void gxNewsSpot( float, float, bool ) {}
bool gxNewsOwnsLines() { return false; }
void gxNewsReset() {}

int main()
{
	// kinds by words
	CHECK( kindOfText( L"Unit under attack", false ) == DANGER );
	CHECK( kindOfText( L"A supply pile at your supply centre has run out.", false ) == DANGER );
	CHECK( kindOfText( L"Supplies are running low: $2900 left in a pile at your supply centre.", false ) == WARN );
	CHECK( kindOfText( L"There is no quick save yet. Ctrl+S makes one.", false ) == WARN );
	CHECK( kindOfText( L"Quick save 96:47  (Ctrl+L goes back to it)", false ) == GOOD );
	CHECK( kindOfText( L"Rally point removed: War Factory", false ) == INFO );
	CHECK( kindOfText( L"Unit under attack", true ) == CHAT );
	CHECK( girlTells( L"LOW POWER" ) && !girlTells( L"Unit under attack" ) );

	// headline
	wchar_t head[HEAD_CHARS];
	const wchar_t *text = L"Rally point removed: War Factory";
	const wchar_t *rest = splitHead( text, head, true );
	CHECK( sameText( head, L"RALLY POINT REMOVED" ) && sameText( rest, L"War Factory" ) );
	rest = splitHead( text, head, false );
	CHECK( sameText( head, L"Rally point removed" ) );
	text = L"Quick save 96:47  (Ctrl+L goes back to it)";
	CHECK( splitHead( text, head, true ) == text && head[0] == 0 );		// a clock is no headline
	text = L"A very long sentence that goes on and on: and then a colon";
	CHECK( splitHead( text, head, true ) == text && head[0] == 0 );
	text = L"Ends with a colon: ";
	CHECK( splitHead( text, head, true ) == text && head[0] == 0 );

	Feed feed;
	reset( feed );
	CHECK( banner( feed ) == -1 );

	// a line, and the same again: one row that counts
	CHECK( add( feed, L"Building\nready", INFO, 0, 1000, 10 ) == 0 );
	CHECK( feed.rowCount == 1 && feed.logCount == 1 && sameText( feed.rows[0].text, L"Building ready" ) );
	add( feed, L"Building ready", INFO, 0, 3000, 70 );
	CHECK( feed.rowCount == 1 && feed.rows[0].count == 2 && feed.rows[0].untilMs == 3000 + lifeMs( INFO ) );
	CHECK( feed.logCount == 1 && feed.log[0].count == 2 );
	// the same words from a speaker are another row
	add( feed, L"Building ready", CHAT, 0xFF00FF00u, 3100, 73 );
	CHECK( feed.rowCount == 2 && feed.rows[0].kind == CHAT && feed.rows[0].count == 1 );

	// a radar ping after its line, in the same moment
	add( feed, L"Supplies are running low: $2900 left", WARN, 0, 4000, 100 );
	spot( feed, 320.0f, 42.0f, 101, false, 4000 );
	CHECK( feed.rows[0].hasSpot && feed.rows[0].x == 320.0f && feed.rows[0].kind == WARN );
	CHECK( feed.spaceSerial == feed.rows[0].serial && feed.log[0].hasSpot );
	CHECK( banner( feed ) == -1 );

	// a ping for an attack makes its line a danger; a ping before its line waits for it
	spot( feed, 7.0f, 8.0f, 200, true, 5000 );
	CHECK( feed.pending && feed.spaceSerial == 0 );
	add( feed, L"Harvester needs help", INFO, 0, 5000, 200 );
	CHECK( !feed.pending && feed.rows[0].kind == DANGER && feed.rows[0].hasSpot && feed.rows[0].y == 8.0f );
	CHECK( banner( feed ) == 0 );
	// a ping long after a line is not that line's
	add( feed, L"Nothing to see", INFO, 0, 5100, 300 );
	spot( feed, 1.0f, 1.0f, 300 + FRAME_SLACK + 1, false, 5100 );
	CHECK( !feed.rows[0].hasSpot && feed.pending );
	add( feed, L"Much later", INFO, 0, 5200, 900 );
	CHECK( !feed.rows[0].hasSpot && !feed.pending );
	CHECK( banner( feed ) == 2 );

	// rows run out of time, the list keeps them
	const int logged = feed.logCount;
	tick( feed, 5000 + lifeMs( DANGER ) - 1 );
	CHECK( banner( feed ) >= 0 );
	tick( feed, 5200 + lifeMs( DANGER ) );
	CHECK( feed.rowCount == 0 && feed.logCount == logged );

	// never more than fit
	reset( feed );
	wchar_t line[8] = L"line 00";
	for( int i = 0; i < 40; ++i )
	{
		line[5] = (wchar_t)( L'0' + i / 10 );
		line[6] = (wchar_t)( L'0' + i % 10 );
		add( feed, line, INFO, 0, 100, (unsigned)( 1000 + i * 50 ) );
	}
	CHECK( feed.rowCount == MAX_ROWS && feed.logCount == MAX_LOG );
	CHECK( sameText( feed.rows[0].text, L"line 39" ) && sameText( feed.rows[MAX_ROWS - 1].text, L"line 35" ) );
	CHECK( sameText( feed.log[MAX_LOG - 1].text, L"line 24" ) );

	// the clock wraps
	reset( feed );
	add( feed, L"late", INFO, 0, 0xFFFFFF00u, 5 );
	tick( feed, 0xFFFFFFF0u );
	CHECK( feed.rowCount == 1 );
	tick( feed, 0xFFFFFF00u + lifeMs( INFO ) );
	CHECK( feed.rowCount == 0 );

	if( s_failed == 0 )
		printf( "news_feed_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
