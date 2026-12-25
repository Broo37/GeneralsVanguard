/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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

// The sums behind the faction girls: a small drawn aide of the player's side who shows her face on warnings and
// says a line when something worth telling happens. Which card, face and colour a moment gets, how often she may
// talk, whose girl it is, the GXGirl.ini settings and her lines.
// Nothing of the game is used here, so this header can be built and tested on its own.
//
//   SPEECH  a danger: her face and a line in the strike box (GameClient/GXStrikeWarn.h keeps the danger itself).
//   NOTE    everyday news: a small card at the screen's edge, a few at a time, each for some seconds.
//   BUDDY   a special moment: the whole girl on the HUD with a speech bubble, rarely.

#pragma once

#include <string.h>

#include "GameClient/GXStrikeWarn.h"		// valueOf and sameWord, to read a small settings file the same way

namespace GXGirl
{

enum Moment
{
	M_STRIKE_FIRED,			///< an enemy power was fired at a spot
	M_STRIKE_SOON,				///< an enemy superweapon is about to be ready
	M_UNDER_ATTACK,
	M_BUILDING_LOST,
	M_UNIT_LOST,
	M_LOW_POWER,
	M_NO_MONEY,
	M_STOLEN,						///< money, a building or a vehicle
	M_BUILDING_DONE,
	M_UPGRADE_DONE,
	M_MATCH_START,
	M_RANK_UP,
	M_OWN_SUPER_READY,
	M_VICTORY,
	M_COUNT
};

enum Design { D_SPEECH, D_NOTE, D_BUDDY };
enum Face { F_CALM, F_HAPPY, F_WORRIED, F_PANIC, F_ANGRY, F_COUNT };
enum Tone { T_RED, T_AMBER, T_GREEN };
enum Girl { G_NONE = -1, G_USA, G_CHINA, G_GLA, G_COUNT };

enum
{
	MAX_NOTES = 3,
	LINE_CHARS = 120,
	NOTE_SECONDS = 4,					///< a note stays this long
	BUDDY_SECONDS = 5,
	SAME_NOTE_SECONDS = 20,		///< the same kind of note not again inside this
	BUDDY_GAP_SECONDS = 60,		///< the whole girl at most this often
	MAX_LINES = 8							///< lines of one moment read from the file
};

struct MomentRow
{
	const char *name;				///< its key in GXGirl.ini and in the diary
	const char *headline;
	Design design;
	Face face;
	Tone tone;
	const char *lines[3];		///< what she says when the file has nothing for it; the third may be null
};

inline const MomentRow &rowOf( Moment m )
{
	static const MomentRow rows[M_COUNT] =
	{
		{ "StrikeFired", "ENEMY STRIKE FIRED", D_SPEECH, F_PANIC, T_RED,
			{ "Waaah! It is coming for us, Commander!", "Incoming! Move, move, move!", "That one is going to hurt!" } },
		{ "StrikeSoon", "ENEMY SUPERWEAPON SOON", D_SPEECH, F_WORRIED, T_RED,
			{ "I do not like that countdown, Commander.", "They are almost ready. Spread out!", nullptr } },
		{ "UnderAttack", "UNDER ATTACK", D_NOTE, F_WORRIED, T_AMBER,
			{ "They are hitting us over there!", "Commander, we have company!", "Trouble! Press Space to look." } },
		{ "BuildingLost", "BUILDING LOST", D_NOTE, F_ANGRY, T_AMBER,
			{ "Hey! We just built that!", "They broke our building. Rude!", nullptr } },
		{ "UnitLost", "UNIT LOST", D_NOTE, F_ANGRY, T_AMBER,
			{ "We lost one. They will pay for that.", "Grr! Not our unit!", nullptr } },
		{ "LowPower", "LOW POWER", D_NOTE, F_WORRIED, T_AMBER,
			{ "The lights are flickering, Commander.", "We need more power plants!", nullptr } },
		{ "NoMoney", "NOT ENOUGH MONEY", D_NOTE, F_WORRIED, T_AMBER,
			{ "Our wallet is empty...", "No money, no toys, Commander.", nullptr } },
		{ "Stolen", "THEY STOLE FROM US", D_NOTE, F_ANGRY, T_AMBER,
			{ "Thief! That was ours!", "They took it right under our nose!", nullptr } },
		{ "BuildingDone", "BUILDING READY", D_NOTE, F_HAPPY, T_GREEN,
			{ "All done! What is next?", "Fresh paint and everything!", "Built it. Good job, me." } },
		{ "UpgradeDone", "UPGRADE DONE", D_NOTE, F_HAPPY, T_GREEN,
			{ "Shiny new upgrade!", "We just got better, Commander.", nullptr } },
		{ "MatchStart", "READY, COMMANDER", D_BUDDY, F_CALM, T_GREEN,
			{ "Reporting for duty, Commander!", "Let us win this one together.", "I will keep watch. You give the orders." } },
		{ "RankUp", "PROMOTED", D_BUDDY, F_HAPPY, T_GREEN,
			{ "A promotion! You earned it, Commander!", "New rank, new toys. Pick something fun!", nullptr } },
		{ "OwnSuperReady", "SUPERWEAPON READY", D_BUDDY, F_HAPPY, T_GREEN,
			{ "It is ready! Can I press the button?", "Our big one is ready, Commander.", nullptr } },
		{ "Victory", "VICTORY", D_BUDDY, F_HAPPY, T_GREEN,
			{ "We won! I knew we would!", "Victory! You were amazing, Commander!", nullptr } }
	};
	return rows[m >= 0 && m < M_COUNT ? m : 0];
}

inline Design designOf( Moment m ) { return rowOf( m ).design; }
inline Face faceOf( Moment m ) { return rowOf( m ).face; }
inline Tone toneOf( Moment m ) { return rowOf( m ).tone; }
inline const char *momentName( Moment m ) { return rowOf( m ).name; }
inline const char *headline( Moment m ) { return rowOf( m ).headline; }

/// The headline of a note that stands for several of its kind ("3 BUILDINGS READY"), without the number; null for a
/// kind that never joins.
inline const char *headlineMany( Moment m )
{
	return m == M_BUILDING_DONE ? "BUILDINGS READY" : m == M_UPGRADE_DONE ? "UPGRADES DONE" : nullptr;
}

inline int builtInCount( Moment m )
{
	return rowOf( m ).lines[2] != nullptr ? 3 : 2;
}

inline const char *builtInLine( Moment m, int index )
{
	const int n = builtInCount( m );
	return rowOf( m ).lines[index >= 0 && index < n ? index : 0];
}

inline const char *girlName( Girl girl )
{
	return girl == G_USA ? "usa" : girl == G_CHINA ? "china" : girl == G_GLA ? "gla" : "";
}

inline const char *faceName( Face face )
{
	static const char *const names[F_COUNT] = { "calm", "happy", "worried", "panic", "angry" };
	return names[face >= 0 && face < F_COUNT ? face : 0];
}

/// Adds `text` to the end of `out`, which holds `size` characters.
inline void append( char *out, int size, const char *text )
{
	int o = (int)strlen( out );
	for( ; *text != 0 && o < size - 1; ++text )
		out[o++] = *text;
	out[o] = 0;
}

/// The whole word, in any letter case. `word` in small letters.
inline bool isWord( const char *text, const char *word )
{
	return text != nullptr && strlen( text ) == strlen( word ) && GXStrikeWarn::sameWord( text, word );
}

/// Whose girl: by the base side of the player's general ("USA", "China", "GLA"; "America" is the plain side's own
/// name, for a template that names no base side). Another side has none.
inline Girl girlOf( const char *baseSide )
{
	if( isWord( baseSide, "usa" ) || isWord( baseSide, "america" ) )
		return G_USA;
	if( isWord( baseSide, "china" ) )
		return G_CHINA;
	if( isWord( baseSide, "gla" ) )
		return G_GLA;
	return G_NONE;
}

/// The picture of a girl's face in the user's Textures folder: "GXGirl_usa_happy.tga". `out` holds 32 characters.
inline void fileName( Girl girl, Face face, char *out )
{
	out[0] = 0;
	if( girl == G_NONE )
		return;
	append( out, 32, "GXGirl_" );
	append( out, 32, girlName( girl ) );
	append( out, 32, "_" );
	append( out, 32, faceName( face ) );
	append( out, 32, ".tga" );
}

/// The part of a picture the small cards show: her head. Every picture is made to one template (the whole girl,
/// her head in the upper part), so one box fits all. In parts of the picture's width and height.
inline void headBox( float &u0, float &v0, float &u1, float &v1 )
{
	u0 = 0.27f;
	v0 = 0.035f;
	u1 = 0.73f;
	v1 = 0.495f;
}

struct Settings
{
	bool on;
	bool goodNews;			///< the green moments too
};

inline bool saysOff( const char *value )
{
	return GXStrikeWarn::sameWord( value, "off" ) || GXStrikeWarn::sameWord( value, "no" )
			|| GXStrikeWarn::sameWord( value, "false" ) || *value == '0';
}

inline const char *nextLine( const char *line )
{
	while( *line != 0 && *line != '\n' )
		++line;
	return *line == '\n' ? line + 1 : line;
}

/// The text of GXGirl.ini. "Girls = Off" (also No, False, 0) switches her off; "GoodNews = Off" keeps the warnings
/// and drops the rest. The first line of a key counts.
inline Settings settingsIn( const char *text )
{
	Settings settings;
	settings.on = true;
	settings.goodNews = true;
	bool hadOn = false, hadNews = false;
	for( const char *line = text; line != nullptr && *line != 0; line = nextLine( line ) )
	{
		const char *value = hadOn ? nullptr : GXStrikeWarn::valueOf( line, "girls" );
		if( value != nullptr )
		{
			hadOn = true;
			settings.on = !saysOff( value );
		}
		value = hadNews ? nullptr : GXStrikeWarn::valueOf( line, "goodnews" );
		if( value != nullptr )
		{
			hadNews = true;
			settings.goodNews = !saysOff( value );
		}
	}
	return settings;
}

/// The value of a "Line.<moment>[.<girl>] = text" line for this moment and this girl (G_NONE: the line for
/// everybody), or null.
inline const char *lineValue( const char *line, Moment moment, Girl girl )
{
	char key[64] = "line.";
	append( key, 64, momentName( moment ) );
	if( girl != G_NONE )
	{
		append( key, 64, "." );
		append( key, 64, girlName( girl ) );
	}
	for( char *c = key; *c != 0; ++c )
		if( *c >= 'A' && *c <= 'Z' )
			*c = (char)( *c - 'A' + 'a' );
	return GXStrikeWarn::valueOf( line, key );
}

/// The line to say. The file's lines for this girl come first, then its lines for everybody, then the built-in
/// ones; `pick` chooses among them, and never the one said last (`last`, its index, or -1) when there is another.
/// `out` holds LINE_CHARS characters.
inline void lineFor( const char *iniText, Moment moment, Girl girl, unsigned pick, int last, char *out, int *index )
{
	const char *found[MAX_LINES];
	int count = 0;
	for( int pass = girl == G_NONE ? 1 : 0; pass < 2 && count == 0; ++pass )
		for( const char *line = iniText; line != nullptr && *line != 0 && count < MAX_LINES; line = nextLine( line ) )
		{
			const char *value = lineValue( line, moment, pass == 0 ? girl : G_NONE );
			if( value != nullptr && *value != 0 && *value != '\r' && *value != '\n' )
				found[count++] = value;
		}
	const int n = count > 0 ? count : builtInCount( moment );
	int i = (int)( pick % (unsigned)n );
	if( n > 1 && i == last )
		i = ( i + 1 ) % n;
	const char *text = count > 0 ? found[i] : builtInLine( moment, i );
	int o = 0;
	for( ; text[o] != 0 && text[o] != '\r' && text[o] != '\n' && o < LINE_CHARS - 1; ++o )
		out[o] = text[o];
	while( o > 0 && ( out[o - 1] == ' ' || out[o - 1] == '\t' || out[o - 1] == '"' ) )
		--o;
	out[o] = 0;
	if( index != nullptr )
		*index = i;
}

struct Note
{
	Moment moment;
	int count;							///< how many of it this note stands for
	unsigned from, until;		///< frames
	char line[LINE_CHARS];	///< what she says; the game's side fills it in
};

struct State
{
	Note notes[MAX_NOTES];		///< oldest first
	int noteCount;
	Note buddy;
	bool buddyOn;
	bool hadBuddy;
	unsigned lastBuddy;
	bool hadNote[M_COUNT];
	unsigned lastNote[M_COUNT];
	int lastLine[M_COUNT];		///< index of the line said last, or -1
};

inline void reset( State &state )
{
	memset( &state, 0, sizeof( state ) );
	for( int m = 0; m < M_COUNT; ++m )
		state.lastLine[m] = -1;
}

/// Drops what is over.
inline void tick( State &state, unsigned frame )
{
	int kept = 0;
	for( int i = 0; i < state.noteCount; ++i )
		if( state.notes[i].until > frame )
			state.notes[kept++] = state.notes[i];
	state.noteCount = kept;
	if( state.buddyOn && state.buddy.until <= frame )
		state.buddyOn = false;
}

/// A moment happened. Returns the design it shows in, or -1 when a switch or a limit swallows it.
/// A danger (D_SPEECH) is never kept here, the strike box shows it; the answer says her face and a line are wanted,
/// and she leaves the HUD. `dangerShowing`: the strike box is on the screen now. `fps`: logic frames a second.
inline int tell( State &state, const Settings &settings, Moment moment, unsigned frame, unsigned fps, bool dangerShowing )
{
	if( !settings.on || moment < 0 || moment >= M_COUNT )
		return -1;
	const Design design = designOf( moment );
	if( design == D_SPEECH )
	{
		state.buddyOn = false;
		return D_SPEECH;
	}
	if( toneOf( moment ) == T_GREEN && !settings.goodNews )
		return -1;

	if( design == D_BUDDY && !dangerShowing
			&& ( !state.hadBuddy || frame - state.lastBuddy >= BUDDY_GAP_SECONDS * fps ) )
	{
		state.buddy.moment = moment;
		state.buddy.count = 1;
		state.buddy.from = frame;
		state.buddy.until = frame + BUDDY_SECONDS * fps;
		state.buddy.line[0] = 0;
		state.buddyOn = true;
		state.hadBuddy = true;
		state.lastBuddy = frame;
		return D_BUDDY;
	}

	// a note: also a special moment that may not have the whole girl now
	// A finished building or upgrade is never swallowed: it joins the note of its kind that still shows, or gets
	// its own. Every other kind keeps quiet for a while after its last note.
	if( headlineMany( moment ) != nullptr )
	{
		for( int i = 0; i < state.noteCount; ++i )
			if( state.notes[i].moment == moment && state.notes[i].until > frame )
			{
				++state.notes[i].count;
				state.notes[i].until = frame + NOTE_SECONDS * fps;
				return D_NOTE;
			}
	}
	else if( state.hadNote[moment] && frame - state.lastNote[moment] < SAME_NOTE_SECONDS * fps )
		return -1;
	if( state.noteCount == MAX_NOTES )
	{
		for( int i = 1; i < MAX_NOTES; ++i )
			state.notes[i - 1] = state.notes[i];
		--state.noteCount;
	}
	Note &note = state.notes[state.noteCount++];
	note.moment = moment;
	note.count = 1;
	note.from = frame;
	note.until = frame + NOTE_SECONDS * fps;
	note.line[0] = 0;
	state.hadNote[moment] = true;
	state.lastNote[moment] = frame;
	return D_NOTE;
}

}	// namespace GXGirl
