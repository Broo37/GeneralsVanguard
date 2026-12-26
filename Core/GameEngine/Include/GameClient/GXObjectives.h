// GeneralsX: the objective list. A mission tells its objectives, hints and radio messages only as captions that are
// gone after a few seconds. This keeps them for the match: what kind each one is (from the words before its colon), which
// objectives are behind us, and where on the map each one pointed. Pure rules, no engine: ci/gxobjectives_test.cpp.
//
// What the game does not know, and how this guesses it:
//   done  - a caption that says "complete" ticks the objective with the same words, else the oldest open main one;
//           a new main objective ticks the main ones before it; a won match ticks the rest.
//   where - the place the map pointed at (a radar event, a scripted camera move) at most SPOT_BEFORE_SECONDS before
//           the caption or SPOT_AFTER_SECONDS after it. No such place = the line has nowhere to go.

#pragma once

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace GXObjectives
{

enum Kind { K_MISSION, K_NOTE, K_HINT, K_COMPLETE };		///< K_COMPLETE is a caption's kind only, never an entry's

enum { MAX = 24, TEXT = 220, HEAD = 40, SPOT_BEFORE_SECONDS = 8, SPOT_AFTER_SECONDS = 5 };

struct Entry
{
	wchar_t text[TEXT];
	Kind kind;
	bool done;
	bool secondary;
	bool hasSpot;
	float x, y;
	unsigned frame;		///< when it was (last) told
	unsigned id;			///< never reused in a match: a drawn line's text is cached by it
};

struct Log
{
	Entry e[MAX];		///< oldest first
	int count;
	unsigned nextId;
	bool fresh;			///< something came in since the player last had the list open
	bool spotHas;
	float spotX, spotY;
	unsigned spotFrame;
};

inline void reset( Log &log )
{
	log.count = 0;
	log.nextId = 1;
	log.fresh = false;
	log.spotHas = false;
	log.spotX = log.spotY = 0.0f;
	log.spotFrame = 0;
}

inline wchar_t upper( wchar_t c ) { return (c >= L'a' && c <= L'z') ? (wchar_t)(c - L'a' + L'A') : c; }
inline bool blank( wchar_t c ) { return c == L' ' || c == L'\t' || c == L'\n' || c == L'\r'; }

/// The words before the caption's colon, in capitals, when they are a heading: letters and blanks only, at most
/// three words and HEAD - 1 letters, and the colon followed by a blank or the end. Returns where the rest begins (the caption itself
/// when there is no heading).
inline const wchar_t *heading( const wchar_t *caption, wchar_t *head )
{
	head[0] = 0;
	if (caption == nullptr)
		return L"";
	const wchar_t *p = caption;
	while (blank( *p ))
		++p;
	int n = 0;
	const wchar_t *q = p;
	for (; *q != 0 && *q != L':'; ++q)
	{
		const wchar_t c = upper( *q );
		if (!((c >= L'A' && c <= L'Z') || c == L' ') || n >= HEAD - 1)
			return caption;
		head[n++] = c;
	}
	if (*q != L':' || n == 0 || !(q[1] == 0 || blank( q[1] )))
	{
		head[0] = 0;
		return caption;
	}
	while (n > 0 && head[n - 1] == L' ')
		--n;
	head[n] = 0;
	int words = n > 0 ? 1 : 0;
	for (int i = 1; i < n; ++i)
		if (head[i] == L' ' && head[i - 1] != L' ')
			++words;
	if (words > 3)		// a sentence with a colon in it, not a heading
	{
		head[0] = 0;
		return caption;
	}
	return q + 1;
}

inline bool has( const wchar_t *head, const wchar_t *word ) { return wcsstr( head, word ) != nullptr; }

inline Kind kindOfHeading( const wchar_t *head, bool *secondary )
{
	if (secondary != nullptr)
		*secondary = false;
	if (has( head, L"COMPLETE" ))
		return K_COMPLETE;
	if (has( head, L"OBJECTIVE" ) || has( head, L"GOAL" ))
	{
		if (secondary != nullptr)
			*secondary = has( head, L"SECONDARY" ) || has( head, L"BONUS" ) || has( head, L"OPTIONAL" );
		return K_MISSION;
	}
	if (has( head, L"HINT" ) || has( head, L"TIP" ))
		return K_HINT;
	return K_NOTE;
}

inline Kind classify( const wchar_t *caption, bool *secondary )
{
	wchar_t head[HEAD];
	heading( caption, head );
	return kindOfHeading( head, secondary );
}

/// A heading that only names the kind is left out of the line: the list's own sections say it.
inline bool plainHeading( const wchar_t *head )
{
	static const wchar_t *const plain[] = { L"MISSION OBJECTIVE", L"NEW MISSION OBJECTIVE", L"OBJECTIVE", L"OBJECTIVES", L"NEW OBJECTIVE",
		L"SECONDARY OBJECTIVE", L"HINT", L"TIP", L"INCOMING TRANSMISSION", L"TRANSMISSION", L"OBJECTIVE COMPLETE", L"OBJECTIVE COMPLETED",
		L"MISSION OBJECTIVE COMPLETE", L"MISSION OBJECTIVE COMPLETED" };
	for (size_t i = 0; i < sizeof( plain ) / sizeof( plain[0] ); ++i)
		if (wcscmp( head, plain[i] ) == 0)
			return true;
	return false;
}

/// The line as the list shows it: one line, single blanks, cut with dots when it is longer than `size` - 1 letters.
inline void body( const wchar_t *caption, wchar_t *out, size_t size )
{
	if (size == 0)
		return;
	out[0] = 0;
	if (caption == nullptr)
		return;
	wchar_t head[HEAD];
	const wchar_t *rest = heading( caption, head );
	const wchar_t *from = (head[0] != 0 && plainHeading( head )) ? rest : caption;
	size_t n = 0;
	bool gap = false, cut = false;
	for (const wchar_t *p = from; *p != 0; ++p)
	{
		if (blank( *p ))
		{
			gap = n > 0;
			continue;
		}
		if (n + (gap ? 2 : 1) > size - 1)
		{
			cut = true;
			break;
		}
		if (gap)
			out[n++] = L' ';
		gap = false;
		out[n++] = *p;
	}
	out[n] = 0;
	if (cut && n > 0)
		out[n - 1] = L'\x2026';
}

inline bool sameWords( const wchar_t *a, const wchar_t *b )
{
	for (; *a != 0 && *b != 0; ++a, ++b)
		if (upper( *a ) != upper( *b ))
			return false;
	return *a == *b;
}

inline int openCount( const Log &log )
{
	int n = 0;
	for (int i = 0; i < log.count; ++i)
		if (log.e[i].kind == K_MISSION && !log.e[i].done)
			++n;
	return n;
}

inline int countOf( const Log &log, Kind kind )
{
	int n = 0;
	for (int i = 0; i < log.count; ++i)
		if (log.e[i].kind == kind)
			++n;
	return n;
}

inline void removeAt( Log &log, int index )
{
	for (int i = index; i + 1 < log.count; ++i)
		log.e[i] = log.e[i + 1];
	--log.count;
}

/// A full list forgets the oldest radio message, else the oldest hint, else the oldest objective that is done, else
/// the oldest line.
inline void makeRoom( Log &log )
{
	if (log.count < MAX)
		return;
	int drop = -1;
	for (int i = 0; i < log.count && drop < 0; ++i)
		if (log.e[i].kind == K_NOTE)
			drop = i;
	for (int i = 0; i < log.count && drop < 0; ++i)
		if (log.e[i].kind == K_HINT)
			drop = i;
	for (int i = 0; i < log.count && drop < 0; ++i)
		if (log.e[i].done)
			drop = i;
	removeAt( log, drop < 0 ? 0 : drop );
}

inline bool spotNear( const Log &log, unsigned frame, unsigned second )
{
	return log.spotHas && frame >= log.spotFrame && frame - log.spotFrame <= (unsigned)SPOT_BEFORE_SECONDS * second;
}

/// A caption was shown. Returns the index of the line it made or changed, -1 when it had nothing to read.
inline int add( Log &log, const wchar_t *caption, unsigned frame, unsigned second )
{
	wchar_t text[TEXT];
	body( caption, text, TEXT );
	if (text[0] == 0)
		return -1;
	bool secondary = false;
	Kind kind = classify( caption, &secondary );
	bool done = false;
	if (kind == K_COMPLETE)
	{
		int hit = -1;
		for (int i = 0; i < log.count && hit < 0; ++i)
			if (log.e[i].kind == K_MISSION && !log.e[i].done && sameWords( log.e[i].text, text ))
				hit = i;
		for (int i = 0; i < log.count && hit < 0; ++i)
			if (log.e[i].kind == K_MISSION && !log.e[i].done && !log.e[i].secondary)
				hit = i;
		if (hit >= 0)
		{
			log.e[hit].done = true;
			log.fresh = true;
			return hit;
		}
		kind = K_MISSION;		// nothing open: its own line, done
		done = true;
	}
	Entry fresh;
	fresh.kind = kind;
	fresh.done = done;
	fresh.secondary = secondary;
	fresh.hasSpot = false;
	fresh.x = fresh.y = 0.0f;
	fresh.frame = frame;
	fresh.id = 0;
	for (int i = 0; i < TEXT; ++i)
		fresh.text[i] = text[i];		// body() ended it
	// told before: the same line, renewed (it keeps its place on the map)
	for (int i = 0; i < log.count; ++i)
		if (log.e[i].kind == kind && sameWords( log.e[i].text, text ))
		{
			fresh.hasSpot = log.e[i].hasSpot;
			fresh.x = log.e[i].x;
			fresh.y = log.e[i].y;
			fresh.id = log.e[i].id;
			removeAt( log, i );
			break;
		}
	if (kind == K_MISSION && !secondary && !done)
		for (int i = 0; i < log.count; ++i)
			if (log.e[i].kind == K_MISSION && !log.e[i].secondary)
				log.e[i].done = true;
	makeRoom( log );
	if (fresh.id == 0)
		fresh.id = log.nextId++;
	if (!fresh.hasSpot && spotNear( log, frame, second ))
	{
		fresh.hasSpot = true;
		fresh.x = log.spotX;
		fresh.y = log.spotY;
	}
	log.e[log.count] = fresh;
	log.fresh = true;
	return log.count++;
}

/// The map pointed at a place (a radar event of a script, a scripted camera move).
inline void spot( Log &log, float x, float y, unsigned frame, unsigned second )
{
	log.spotHas = true;
	log.spotX = x;
	log.spotY = y;
	log.spotFrame = frame;
	if (log.count > 0)
	{
		Entry &last = log.e[log.count - 1];
		if (!last.hasSpot && frame >= last.frame && frame - last.frame <= (unsigned)SPOT_AFTER_SECONDS * second)
		{
			last.hasSpot = true;
			last.x = x;
			last.y = y;
		}
	}
}

inline void won( Log &log )
{
	for (int i = 0; i < log.count; ++i)
		if (log.e[i].kind == K_MISSION)
			log.e[i].done = true;
}

/// The n-th line of a section in the order the panel shows it: newest first; for objectives the open ones first.
inline int pick( const Log &log, Kind kind, int n )
{
	for (int pass = 0; pass < 2; ++pass)
		for (int i = log.count - 1; i >= 0; --i)
		{
			const Entry &e = log.e[i];
			if (e.kind != kind || (kind == K_MISSION ? e.done != (pass == 1) : pass == 1))
				continue;
			if (n-- == 0)
				return i;
		}
	return -1;
}

/// What the side's girl says over the list. `title` is how she calls the player (Commander, General, Boss).
inline void herLine( char *out, size_t size, const char *title, int open, int objectives )
{
	if (size == 0)
		return;
	if (objectives <= 0)
		snprintf( out, size, "No orders yet, %s. I keep the log.", title );
	else if (open <= 0)
		snprintf( out, size, "All done, %s. Nothing left on the list.", title );
	else if (open == 1)
		snprintf( out, size, "One job left, %s. Click a line and I show you where.", title );
	else
		snprintf( out, size, "%d jobs open, %s. Click a line and I show you where.", open, title );
	out[size - 1] = 0;
}

}	// namespace GXObjectives
