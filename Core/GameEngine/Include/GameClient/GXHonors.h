/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 GeneralsX contributors
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// The skirmish medals (GXHud.ini PlayerHonorLook): twelve medals with a bronze, a silver and a gold step, in the place of
// the Skirmish menu's own Battle Honors. They count in every match the player commands, missions and co-op maps too, won
// or lost. Here: which medals there are, their steps and texts, what a match adds, and where each stands in the menu's box.
// Nothing of the game is used here, so this header can be built and tested on its own (tests/gx/honors_core_test.cpp).
// The game's side is GameClient/GXHonorsBoard.h.

#pragma once

#include <stdio.h>
#include <string.h>

namespace GXHonors
{

enum Medal
{
	PARTICLE, NUKE, SCUD,						///< superweapons fired, by the launcher's side
	WIN_USA, WIN_CHINA, WIN_GLA,		///< matches won, by the player's side
	GENERALS,												///< different generals won with
	DEFENSES, VEHICLES, AIRCRAFT,		///< built
	UNITS, BUILDINGS,								///< destroyed
	COUNT
};
enum Tier { NONE, BRONZE, SILVER, GOLD, TIERS };
enum Family { F_NONE = -1, F_USA, F_CHINA, F_GLA };

/// What is read off the match's own score sheet, in the order of the medals from DEFENSES on.
enum { FIRST_SAMPLE = DEFENSES, SAMPLES = COUNT - FIRST_SAMPLE };

enum
{
	COLUMNS = 6,
	ROWS = 2,
	TIP_CHARS = 256,
	COUNT_CHARS = 32,
	FILE_CHARS = 48,
	MOST = 1000000000		///< no count goes above this
};

struct Row
{
	const char *key;			///< its line in GXHonors.ini and its part of the picture's name
	const char *name;
	const char *deed;			///< what to do for it
	const char *counted;	///< the word before the number so far
	int goal[3];					///< bronze, silver, gold
};

inline const Row &rowOf( Medal m )
{
	// The built and destroyed goals are about 1, 4 and 10 matches of an hour, from the score sheets of ten real saves.
	static const Row rows[COUNT] =
	{
		{ "Particle", "Eye in the Sky", "Fire American superweapons.", "Fired", { 1, 5, 15 } },
		{ "Nuke", "Red Button", "Fire Chinese superweapons.", "Fired", { 1, 5, 15 } },
		{ "Scud", "Storm Bringer", "Fire GLA superweapons.", "Fired", { 1, 5, 15 } },
		{ "WinUSA", "Pride of the USA", "Win as any USA general.", "Won", { 1, 5, 10 } },
		{ "WinChina", "Pride of China", "Win as any China general.", "Won", { 1, 5, 10 } },
		{ "WinGLA", "Pride of the GLA", "Win as any GLA general.", "Won", { 1, 5, 10 } },
		{ "Generals", "Every General", "Win with different generals.", "Won with", { 3, 7, 12 } },
		{ "Defenses", "Fortress", "Build base defenses.", "Built", { 10, 50, 100 } },
		{ "Vehicles", "Tank Factory", "Build tanks and other vehicles.", "Built", { 50, 200, 500 } },
		{ "Aircraft", "Air Wing", "Build aircraft.", "Built", { 20, 100, 250 } },
		{ "Units", "Tank Hunter", "Destroy enemy units.", "Destroyed", { 500, 2000, 5000 } },
		{ "Buildings", "Base Breaker", "Destroy enemy buildings.", "Destroyed", { 20, 100, 250 } },
	};
	return rows[m >= 0 && m < COUNT ? m : 0];
}

inline const char *tierName( Tier t )
{
	static const char *const names[TIERS] = { "none", "bronze", "silver", "gold" };
	return names[t >= 0 && t < TIERS ? t : 0];
}

inline Tier tierOf( Medal m, int count )
{
	const Row &r = rowOf( m );
	return count >= r.goal[2] ? GOLD : count >= r.goal[1] ? SILVER : count >= r.goal[0] ? BRONZE : NONE;
}

/// The number the next step needs, 0 when gold is reached.
inline int nextGoal( Medal m, int count )
{
	const Tier t = tierOf( m, count );
	return t == GOLD ? 0 : rowOf( m ).goal[t];
}

/// Whose thing it is, from a player's base side ("USA") or a side's own name ("AmericaLaserGeneral").
inline Family familyOf( const char *side )
{
	if( side == nullptr )
		return F_NONE;
	if( strncmp( side, "America", 7 ) == 0 || strcmp( side, "USA" ) == 0 )
		return F_USA;
	if( strncmp( side, "China", 5 ) == 0 )
		return F_CHINA;
	return strncmp( side, "GLA", 3 ) == 0 ? F_GLA : F_NONE;
}

/// The medal a fired superweapon, or a win, of that side counts for; COUNT = none.
inline Medal superOf( Family f ) { return f == F_NONE ? COUNT : (Medal)( PARTICLE + f ); }
inline Medal winOf( Family f ) { return f == F_NONE ? COUNT : (Medal)( WIN_USA + f ); }

inline int plus( int count, int add )
{
	if( count < 0 )
		count = 0;
	if( add <= 0 )
		return count;
	return count >= MOST - add ? (int)MOST : count + add;
}

/// The line under a medal: "3 / 5", or only the number once gold is reached.
inline void countText( Medal m, int count, char ( &out )[COUNT_CHARS] )
{
	const int goal = nextGoal( m, count );
	if( goal > 0 )
		snprintf( out, sizeof( out ), "%d / %d", count, goal );
	else
		snprintf( out, sizeof( out ), "%d", count );
}

inline void tipText( Medal m, int count, char ( &out )[TIP_CHARS] )
{
	const Row &r = rowOf( m );
	const Tier t = tierOf( m, count );
	if( t == GOLD )
		snprintf( out, sizeof( out ), "%s\n%s\n%s so far: %d. Gold, the highest step.", r.name, r.deed, r.counted, count );
	else
		snprintf( out, sizeof( out ), "%s\n%s\n%s so far: %d. Next: %s at %d.", r.name, r.deed, r.counted, count,
			tierName( (Tier)( t + 1 ) ), r.goal[t] );
}

/// The picture in the user's Textures folder. A medal not earned yet is its bronze one, drawn dark.
inline void fileName( Medal m, Tier t, char ( &out )[FILE_CHARS] )
{
	snprintf( out, sizeof( out ), "GXHonor_%s_%s.tga", rowOf( m ).key, tierName( t == NONE ? BRONZE : t ) );
}

/// What was last seen on the match's score sheet.
struct Watch
{
	bool has;
	unsigned frame;
	int seen[SAMPLES];
	Watch() : has( false ), frame( 0 ) { memset( seen, 0, sizeof( seen ) ); }
};

inline void forget( Watch &w ) { w.has = false; }

/// The sheet's numbers now. TRUE when something was added since the last look; `add` says what. The first look at a match,
/// or at a loaded save (the clock went back, or jumped more than ten seconds), only takes the numbers down: what a save
/// brings along was counted when it was played. A number that falls and comes back is not new (a cancelled building).
inline bool step( Watch &w, unsigned frame, unsigned framesPerSecond, const int ( &now )[SAMPLES], int ( &add )[SAMPLES] )
{
	const bool same = w.has && frame >= w.frame && frame - w.frame <= 10 * framesPerSecond;
	bool any = false;
	for( int i = 0; i < SAMPLES; ++i )
	{
		add[i] = same && now[i] > w.seen[i] ? now[i] - w.seen[i] : 0;
		if( !same || now[i] > w.seen[i] )
			w.seen[i] = now[i];
		any = any || add[i] > 0;
	}
	w.has = true;
	w.frame = frame;
	return any;
}

struct Cell
{
	int x, y, size;				///< the medal's square, from the box's corner
	int textX, textY;			///< the line under it: its middle, its top
};

/// The menu's list box begins this much above the frame drawn around it (8 of its 119 units): nothing goes there.
inline int topOf( int h ) { return h * 8 / 119; }

/// The place of medal `i` in a box of w by h pixels, over a line of text `textH` high.
inline Cell cellOf( int w, int h, int textH, int i )
{
	const int top = topOf( h ), cw = w / COLUMNS, ch = ( h - top ) / ROWS, gap = h / 90;
	int size = ch - textH - 2 * gap;
	if( size > cw * 9 / 10 )
		size = cw * 9 / 10;
	if( size < 1 )
		size = 1;
	Cell c;
	c.size = size;
	c.x = ( i % COLUMNS ) * cw + ( cw - size ) / 2;
	c.y = top + ( i / COLUMNS ) * ch + ( ch - textH - 2 * gap - size ) / 2 + gap;
	c.textX = c.x + size / 2;
	c.textY = c.y + size;
	return c;
}

/// The medal whose part of the box a spot is in, -1 outside.
inline int medalAt( int w, int h, int x, int y )
{
	const int cw = w / COLUMNS, ch = ( h - topOf( h ) ) / ROWS;
	y -= topOf( h );
	if( x < 0 || y < 0 || cw <= 0 || ch <= 0 || x >= cw * COLUMNS || y >= ch * ROWS )
		return -1;
	return ( y / ch ) * COLUMNS + x / cw;
}

} // namespace GXHonors
