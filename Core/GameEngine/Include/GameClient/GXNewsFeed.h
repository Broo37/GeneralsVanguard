// GXNewsFeed.h
// GeneralsX @feature One feed for every line the game tells the player. Retail prints them as plain white lines at the top
// left, six deep, all alike. Here every such line becomes a row with a kind (danger, warning, good news, news, chat): a
// colour, a mark, a headline when the line has one ("Rally point removed: War Factory"), a count when it repeats, and a
// place when a radar ping came with it, so a click on the row moves the camera there. The newest danger is a banner at
// the top centre; everything else is a slim row at the left. The last lines stay in a list that a tab opens.
// Nothing of the game is used here, so this header can be built and tested on its own. The game's side is in
// GXNewsFeed.inl (InGameUI.cpp). `NewsFeed = 1` in GXHud.ini: 0 = the plain lines as before.

#pragma once

#include <string.h>

namespace GXNewsFeed
{

enum Kind { INFO, GOOD, WARN, DANGER, CHAT, KINDS };

enum
{
	MAX_ROWS = 5,				///< rows on the screen
	MAX_LOG = 16,				///< lines the list keeps
	TEXT_CHARS = 140,
	HEAD_CHARS = 30,		///< a headline is shorter than this
	FRAME_SLACK = 2			///< a radar ping this many logic frames from a line belongs to it
};

constexpr unsigned lifeMs( Kind kind )
{
	return kind == DANGER || kind == WARN ? 9000u : kind == CHAT ? 10000u : 6000u;
}

inline wchar_t lower( wchar_t c )
{
	return c >= L'A' && c <= L'Z' ? (wchar_t)( c - L'A' + L'a' ) : c;
}

inline wchar_t upper( wchar_t c )
{
	return c >= L'a' && c <= L'z' ? (wchar_t)( c - L'a' + L'A' ) : c;
}

/// Is `word` (small letters) somewhere in `text`, in any letter case?
inline bool has( const wchar_t *text, const wchar_t *word )
{
	for( ; *text != 0; ++text )
	{
		const wchar_t *a = text, *b = word;
		while( *b != 0 && lower( *a ) == *b )
		{
			++a;
			++b;
		}
		if( *b == 0 )
			return true;
	}
	return false;
}

/// The kind of a line nobody gave a kind: by its words. A line in a player's colour is chat.
inline Kind kindOfText( const wchar_t *text, bool coloured )
{
	static const wchar_t *const danger[] = { L"under attack", L"has run out", L"detected", L"incoming" };
	static const wchar_t *const warn[] = { L"running low", L"low power", L"insufficient", L"not enough", L"cannot",
			L"can't", L"there is no", L"failed" };
	static const wchar_t *const good[] = { L"quick save", L"saved", L"complete", L"ready", L"promoted" };
	if( coloured )
		return CHAT;
	for( const wchar_t *word : danger )
		if( has( text, word ) )
			return DANGER;
	for( const wchar_t *word : warn )
		if( has( text, word ) )
			return WARN;
	for( const wchar_t *word : good )
		if( has( text, word ) )
			return GOOD;
	return INFO;
}

/// A line the faction girl already tells with a card of her own: the feed leaves it to her while her cards show.
inline bool girlTells( const wchar_t *text )
{
	return has( text, L"low power" ) || has( text, L"insufficient funds" );
}

/// "Rally point removed: War Factory" has a headline and a rest; "Quick save 96:47" has none. `head` holds HEAD_CHARS
/// characters and is empty when there is none. Returns where the rest begins. `shout`: the headline in capitals.
inline const wchar_t *splitHead( const wchar_t *text, wchar_t *head, bool shout )
{
	head[0] = 0;
	int at = 0;
	while( text[at] != 0 && at < HEAD_CHARS - 1 && !( text[at] == L':' && text[at + 1] == L' ' ) )
		++at;
	if( at < 3 || text[at] != L':' || text[at + 1] != L' ' || text[at + 2] == 0 )
		return text;
	for( int i = 0; i < at; ++i )
		head[i] = shout ? upper( text[i] ) : text[i];
	head[at] = 0;
	const wchar_t *rest = text + at + 2;
	while( *rest == L' ' )
		++rest;
	return rest;
}

struct Row
{
	wchar_t text[TEXT_CHARS];
	Kind kind;
	int count;							///< how many of it this row stands for
	unsigned bornMs, untilMs;
	unsigned frame;					///< the logic frame it came in
	unsigned colour;				///< chat: the speaker's colour
	unsigned serial;				///< never twice in a match; 0 = none
	bool hasSpot;
	float x, y;
};

struct Feed
{
	Row rows[MAX_ROWS];		///< newest first
	int rowCount;
	Row log[MAX_LOG];			///< newest first
	int logCount;
	bool pending;					///< a radar ping that no line has taken yet
	bool pendingAttack;
	float pendingX, pendingY;
	unsigned pendingFrame;
	unsigned serial;
	unsigned spaceSerial;	///< the row the game's own "go to the last alert" key goes to now, or 0
};

inline void reset( Feed &feed )
{
	memset( &feed, 0, sizeof( feed ) );
}

inline bool closeFrames( unsigned a, unsigned b )
{
	return ( a > b ? a - b : b - a ) <= (unsigned)FRAME_SLACK;
}

inline bool sameText( const wchar_t *a, const wchar_t *b )
{
	while( *a != 0 && *a == *b )
	{
		++a;
		++b;
	}
	return *a == *b;
}

/// A line break becomes a blank; what is too long is cut.
inline void copyText( wchar_t *out, const wchar_t *text )
{
	int o = 0;
	for( ; text[o] != 0 && o < TEXT_CHARS - 1; ++o )
		out[o] = text[o] == L'\n' || text[o] == L'\r' || text[o] == L'\t' ? L' ' : text[o];
	out[o] = 0;
}

/// Drops the rows whose time is over. The clock may wrap.
inline void tick( Feed &feed, unsigned nowMs )
{
	int kept = 0;
	for( int i = 0; i < feed.rowCount; ++i )
		if( (int)( feed.rows[i].untilMs - nowMs ) > 0 )
			feed.rows[kept++] = feed.rows[i];
	feed.rowCount = kept;
}

inline void setSpot( Row &row, float x, float y )
{
	row.hasSpot = true;
	row.x = x;
	row.y = y;
}

inline Row *logOf( Feed &feed, unsigned serial )
{
	for( int i = 0; i < feed.logCount; ++i )
		if( feed.log[i].serial == serial )
			return &feed.log[i];
	return nullptr;
}

/// A line came in. One that still shows (same words, same speaker) counts up instead and stays longer.
/// Returns the row's place in `rows`.
inline int add( Feed &feed, const wchar_t *text, Kind kind, unsigned colour, unsigned nowMs, unsigned frame )
{
	Row fresh;
	memset( &fresh, 0, sizeof( fresh ) );
	copyText( fresh.text, text );
	const bool spot = feed.pending && closeFrames( frame, feed.pendingFrame );
	if( spot && feed.pendingAttack && kind != CHAT )
		kind = DANGER;
	feed.pending = false;

	int at = -1;
	for( int i = 0; i < feed.rowCount && at < 0; ++i )
		if( feed.rows[i].colour == colour && ( feed.rows[i].kind == CHAT ) == ( kind == CHAT ) && sameText( feed.rows[i].text, fresh.text ) )
			at = i;
	if( at >= 0 )
	{
		Row &row = feed.rows[at];
		++row.count;
		if( kind == DANGER )
			row.kind = DANGER;
		row.untilMs = nowMs + lifeMs( row.kind );
		row.frame = frame;
		if( spot )
			setSpot( row, feed.pendingX, feed.pendingY );
		Row *logged = logOf( feed, row.serial );
		if( logged != nullptr )
			*logged = row;
	}
	else
	{
		fresh.kind = kind;
		fresh.count = 1;
		fresh.bornMs = nowMs;
		fresh.untilMs = nowMs + lifeMs( kind );
		fresh.frame = frame;
		fresh.colour = colour;
		fresh.serial = ++feed.serial;
		if( spot )
			setSpot( fresh, feed.pendingX, feed.pendingY );
		const int rows = feed.rowCount < MAX_ROWS ? feed.rowCount : MAX_ROWS - 1;
		for( int i = rows; i > 0; --i )
			feed.rows[i] = feed.rows[i - 1];
		feed.rows[0] = fresh;
		feed.rowCount = rows + 1;
		const int logged = feed.logCount < MAX_LOG ? feed.logCount : MAX_LOG - 1;
		for( int i = logged; i > 0; --i )
			feed.log[i] = feed.log[i - 1];
		feed.log[0] = fresh;
		feed.logCount = logged + 1;
		at = 0;
	}
	if( spot )
		feed.spaceSerial = feed.rows[at].serial;
	return at;
}

/// A radar ping. The line of the same moment gets its place; a ping for an attack makes that line a danger.
/// With no such line yet it waits for the next one.
inline void spot( Feed &feed, float x, float y, unsigned frame, bool attack, unsigned nowMs )
{
	if( feed.rowCount > 0 && !feed.rows[0].hasSpot && closeFrames( frame, feed.rows[0].frame ) )
	{
		Row &row = feed.rows[0];
		setSpot( row, x, y );
		if( attack && row.kind != CHAT && row.kind != DANGER )
		{
			row.kind = DANGER;
			row.untilMs = nowMs + lifeMs( DANGER );
		}
		Row *logged = logOf( feed, row.serial );
		if( logged != nullptr )
			*logged = row;
		feed.spaceSerial = row.serial;
		return;
	}
	feed.pending = true;
	feed.pendingAttack = attack;
	feed.pendingX = x;
	feed.pendingY = y;
	feed.pendingFrame = frame;
	feed.spaceSerial = 0;		// the key now goes to a ping without a line
}

/// The row the banner shows: the newest danger. -1 = none.
inline int banner( const Feed &feed )
{
	for( int i = 0; i < feed.rowCount; ++i )
		if( feed.rows[i].kind == DANGER )
			return i;
	return -1;
}

}  // namespace GXNewsFeed

extern void gxNewsLine( const wchar_t *text, bool coloured, unsigned colour );	///< every line the game tells the player
extern void gxNewsSpot( float x, float y, bool underAttack );		///< every radar ping
extern bool gxNewsOwnsLines();		///< the feed shows the lines now: the plain list keeps quiet
extern void gxNewsReset();				///< the match is over, or another one was loaded
