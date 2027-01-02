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
	M_MONEY_PILING,			///< a tip: the money has been lying around for a while
	M_IDLE_BUILDER,				///< a tip: a dozer or worker with nothing to do
	M_SPARE_POINTS,				///< a reminder: promotion points nobody spent
	M_POWER_UNUSED,				///< a reminder: a power has been ready for a while
	M_IDLE_FACTORY,				///< a reminder: a barracks, war factory or airfield that could build and does not
	M_DEFEAT,
	M_COUNT
};

enum Design { D_SPEECH, D_NOTE, D_BUDDY };
enum Face { F_CALM, F_HAPPY, F_WORRIED, F_PANIC, F_ANGRY, F_EXPLAIN, F_COUNT };	// F_EXPLAIN: the tooltip card (GXTooltipSay.h)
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
	VICTORY_SECONDS = 12,			///< at a victory she stays longer: her report is read
	TIP_QUIET_SECONDS = 120,		///< no tip in a match's first minutes
	MONEY_GAP_SECONDS = 180,		///< the money tip at most this often
	IDLE_GAP_SECONDS = 120,		///< the builder tip at most this often
	REMIND_GAP_SECONDS = 45,		///< between two reminders of any kind
	REMIND_AFTER_TIP_SECONDS = 20,	///< and after a tip
	REMIND_POWER_GAP_SECONDS = 180,	///< between two notes of ready powers
	FIGHT_SECONDS = 25,				///< so long after her last "under attack" the base is busy
	MAX_STAND = 32,						///< ready powers, or idle factories, kept track of
	MAX_IDLE = 32,						///< idle builders kept track of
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
			{ "We won! I knew we would!", "Victory! You were amazing, Commander!", nullptr } },
		{ "MoneyPiling", "MONEY PILING UP", D_NOTE, F_CALM, T_AMBER,
			{ "That is a lot of money doing nothing, Commander.", "Our wallet is full. Shall we spend some?", nullptr } },
		{ "IdleBuilder", "IDLE BUILDER", D_NOTE, F_CALM, T_AMBER,
			{ "A builder is standing around, Commander.", "Somebody has nothing to do. Press Space to look.", nullptr } },
		{ "SparePoints", "PROMOTION POINT TO SPEND", D_NOTE, F_EXPLAIN, T_AMBER,
			{ "We have not picked our reward yet, Commander.", "The stars are waiting. Pick something fun!", nullptr } },
		{ "PowerUnused", "POWER READY", D_NOTE, F_EXPLAIN, T_AMBER,
			{ "It has been ready for a while, Commander.", "Ready and waiting. Shall we use it?", nullptr } },
		{ "IdleFactory", "FACTORY IDLE", D_NOTE, F_EXPLAIN, T_AMBER,
			{ "Nothing is being built there. Press Space to look.", "We have the money, Commander. Build something?", nullptr } },
		{ "Defeat", "WE LOST THIS ONE", D_BUDDY, F_CALM, T_AMBER,
			{ "Chin up, Commander. We get them next time.", "You fought well. I am still on your side.", "They got lucky. Again?" } }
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
	return m == M_BUILDING_DONE ? "BUILDINGS READY" : m == M_UPGRADE_DONE ? "UPGRADES DONE"
			: m == M_IDLE_BUILDER ? "IDLE BUILDERS" : m == M_SPARE_POINTS ? "PROMOTION POINTS TO SPEND"
			: m == M_IDLE_FACTORY ? "FACTORIES IDLE" : m == M_POWER_UNUSED ? "POWERS ARE READY" : nullptr;
}

/// A kind that is never swallowed: one more of it joins the note that still shows.
inline bool joins( Moment m )
{
	return m == M_BUILDING_DONE || m == M_UPGRADE_DONE;
}

/// Her tips: advice nobody asked for, with a switch of its own.
inline bool isTip( Moment m )
{
	return m == M_MONEY_PILING || m == M_IDLE_BUILDER;
}

/// Her reminders: something the player has and does not use. They have a switch of their own.
inline bool isReminder( Moment m )
{
	return m == M_SPARE_POINTS || m == M_POWER_UNUSED || m == M_IDLE_FACTORY;
}

/// The end of a match, where she shows her report.
inline bool hasReport( Moment m )
{
	return m == M_VICTORY || m == M_DEFEAT;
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
	static const char *const names[F_COUNT] = { "calm", "happy", "worried", "panic", "angry", "explain" };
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

/// The part of her explaining picture the tooltip card shows: her head with the raised finger beside it.
inline void explainBox( float &u0, float &v0, float &u1, float &v1 )
{
	u0 = 0.20f;
	v0 = 0.035f;
	u1 = 0.72f;
	v1 = 0.555f;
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
	bool tips;					///< money piling up, an idle builder
	unsigned moneyAt;		///< cash from which the money tip counts; 0 = never
	unsigned moneySeconds;	///< how long it must stay there; 0 = never
	unsigned idleSeconds;	///< how long a builder must stand; 0 = never
	bool reminders;				///< promotion points, a power, a factory nobody uses
	bool comfort;					///< a word and the report after a defeat
	unsigned pointsSeconds;		///< how long each of them must stand; 0 = never
	unsigned powerSeconds;
	unsigned factorySeconds;
	unsigned factoryMoney;		///< less cash than this: an idle factory is no news
};

inline Settings defaults()
{
	Settings settings;
	settings.on = settings.goodNews = settings.tips = true;
	settings.moneyAt = 10000;
	settings.moneySeconds = 60;
	settings.idleSeconds = 30;
	settings.reminders = settings.comfort = true;
	settings.pointsSeconds = 45;
	settings.powerSeconds = settings.factorySeconds = 90;
	settings.factoryMoney = 2000;
	return settings;
}

/// A whole number at the start of a value, never past a thousand million. False when there is none.
inline bool numberIn( const char *value, unsigned &out )
{
	if( value == nullptr || *value < '0' || *value > '9' )
		return false;
	unsigned n = 0;
	for( ; *value >= '0' && *value <= '9'; ++value )
		n = n >= 100000000u ? 1000000000u : n * 10 + (unsigned)( *value - '0' );
	out = n > 1000000000u ? 1000000000u : n;
	return true;
}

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
/// and drops the rest; "Tips", "Reminders" and "Comfort" (after a defeat) have a line each. The first line of a key
/// counts.
inline Settings settingsIn( const char *text )
{
	Settings settings = defaults();
	bool hadOn = false, hadNews = false, hadTips = false, hadMoney = false, hadMoneyFor = false, hadIdle = false;
	bool hadRemind = false, hadComfort = false, hadPoints = false, hadPower = false, hadFactory = false, hadFactoryMoney = false;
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
		value = hadTips ? nullptr : GXStrikeWarn::valueOf( line, "tips" );
		if( value != nullptr )
		{
			hadTips = true;
			settings.tips = !saysOff( value );
		}
		value = hadMoney ? nullptr : GXStrikeWarn::valueOf( line, "tipmoney" );
		if( value != nullptr )
		{
			hadMoney = true;
			numberIn( value, settings.moneyAt );
		}
		value = hadMoneyFor ? nullptr : GXStrikeWarn::valueOf( line, "tipmoneyseconds" );
		if( value != nullptr )
		{
			hadMoneyFor = true;
			numberIn( value, settings.moneySeconds );
		}
		value = hadIdle ? nullptr : GXStrikeWarn::valueOf( line, "tipidleseconds" );
		if( value != nullptr )
		{
			hadIdle = true;
			numberIn( value, settings.idleSeconds );
		}
		value = hadRemind ? nullptr : GXStrikeWarn::valueOf( line, "reminders" );
		if( value != nullptr )
		{
			hadRemind = true;
			settings.reminders = !saysOff( value );
		}
		value = hadComfort ? nullptr : GXStrikeWarn::valueOf( line, "comfort" );
		if( value != nullptr )
		{
			hadComfort = true;
			settings.comfort = !saysOff( value );
		}
		value = hadPoints ? nullptr : GXStrikeWarn::valueOf( line, "remindpointsseconds" );
		if( value != nullptr )
		{
			hadPoints = true;
			numberIn( value, settings.pointsSeconds );
		}
		value = hadPower ? nullptr : GXStrikeWarn::valueOf( line, "remindpowerseconds" );
		if( value != nullptr )
		{
			hadPower = true;
			numberIn( value, settings.powerSeconds );
		}
		value = hadFactory ? nullptr : GXStrikeWarn::valueOf( line, "remindfactoryseconds" );
		if( value != nullptr )
		{
			hadFactory = true;
			numberIn( value, settings.factorySeconds );
		}
		value = hadFactoryMoney ? nullptr : GXStrikeWarn::valueOf( line, "remindfactorymoney" );
		if( value != nullptr )
		{
			hadFactoryMoney = true;
			numberIn( value, settings.factoryMoney );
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
	if( isTip( moment ) && !settings.tips )
		return -1;
	if( isReminder( moment ) && !settings.reminders )
		return -1;
	if( moment == M_DEFEAT && !settings.comfort )
		return -1;

	if( design == D_BUDDY && !dangerShowing
			&& ( hasReport( moment ) || !state.hadBuddy || frame - state.lastBuddy >= BUDDY_GAP_SECONDS * fps ) )
	{
		state.buddy.moment = moment;
		state.buddy.count = 1;
		state.buddy.from = frame;
		state.buddy.until = frame + ( hasReport( moment ) ? VICTORY_SECONDS : BUDDY_SECONDS ) * fps;
		state.buddy.line[0] = 0;
		state.buddyOn = true;
		state.hadBuddy = true;
		state.lastBuddy = frame;
		return D_BUDDY;
	}

	// a note: also a special moment that may not have the whole girl now
	// A finished building or upgrade is never swallowed: it joins the note of its kind that still shows, or gets
	// its own. Every other kind keeps quiet for a while after its last note.
	if( joins( moment ) )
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

// ---- her tips -------------------------------------------------------------------------------------------------

/// The money tip: has the cash stayed at the number long enough?
struct MoneyWatch
{
	bool above;				///< at or over the number now
	bool said;					///< told for this pile; a dip under the number makes it news again
	unsigned since;		///< frame it got there
	bool hadTold;
	unsigned lastTold;
};

inline void reset( MoneyWatch &watch )
{
	memset( &watch, 0, sizeof( watch ) );
}

/// Once a frame (or less often). True when she should say it now: the cash stayed at `atLeast` or more for `seconds`,
/// not yet said for this pile, not in a match's first minutes and not too soon after the last time.
inline bool moneyTick( MoneyWatch &watch, unsigned cash, unsigned frame, unsigned fps, unsigned atLeast, unsigned seconds )
{
	if( atLeast == 0 || seconds == 0 || cash < atLeast )
	{
		watch.above = watch.said = false;
		return false;
	}
	if( !watch.above )
	{
		watch.above = true;
		watch.since = frame;
	}
	if( watch.said || frame - watch.since < seconds * fps || frame < TIP_QUIET_SECONDS * fps )
		return false;
	if( watch.hadTold && frame - watch.lastTold < MONEY_GAP_SECONDS * fps )
		return false;
	watch.said = watch.hadTold = true;
	watch.lastTold = frame;
	return true;
}

/// The builders the game calls idle, and since when.
struct IdleSeen
{
	unsigned id[MAX_IDLE];
	unsigned since[MAX_IDLE];
	int count;
};

inline void reset( IdleSeen &seen )
{
	memset( &seen, 0, sizeof( seen ) );
}

inline void idleAdd( IdleSeen &seen, unsigned id, unsigned frame )
{
	for( int i = 0; i < seen.count; ++i )
		if( seen.id[i] == id )
			return;
	if( seen.count == MAX_IDLE )
		return;
	seen.id[seen.count] = id;
	seen.since[seen.count] = frame;
	++seen.count;
}

inline void idleRemove( IdleSeen &seen, unsigned id )
{
	for( int i = 0; i < seen.count; ++i )
		if( seen.id[i] == id )
		{
			seen.id[i] = seen.id[seen.count - 1];
			seen.since[i] = seen.since[seen.count - 1];
			--seen.count;
			return;
		}
}

/// How many have stood for `seconds` or longer; `longest` gets the one standing longest. 0 seconds: never.
inline int idleLong( const IdleSeen &seen, unsigned frame, unsigned fps, unsigned seconds, unsigned *longest )
{
	if( seconds == 0 )
		return 0;
	int n = 0;
	unsigned oldest = 0;
	for( int i = 0; i < seen.count; ++i )
		if( frame >= seen.since[i] && frame - seen.since[i] >= seconds * fps )
		{
			if( n == 0 || seen.since[i] < oldest )
			{
				oldest = seen.since[i];
				if( longest != nullptr )
					*longest = seen.id[i];
			}
			++n;
		}
	return n;
}

struct IdleWatch
{
	bool hadTold;
	unsigned lastTold;
};

inline void reset( IdleWatch &watch )
{
	memset( &watch, 0, sizeof( watch ) );
}

/// True when she should say it now: somebody stands (`standing`, from idleLong), the match is past its first
/// minutes and she did not say it a moment ago.
inline bool idleTick( IdleWatch &watch, int standing, unsigned frame, unsigned fps )
{
	if( standing <= 0 || frame < TIP_QUIET_SECONDS * fps )
		return false;
	if( watch.hadTold && frame - watch.lastTold < IDLE_GAP_SECONDS * fps )
		return false;
	watch.hadTold = true;
	watch.lastTold = frame;
	return true;
}

// ---- her reminders ----------------------------------------------------------------------------------------------

/// Promotion points that could buy something: told once they stood for a while, and again only when more came.
struct PointWatch
{
	int points;					///< 0: none, or nothing left to buy with them
	bool said;
	unsigned since;
};

inline void reset( PointWatch &watch )
{
	memset( &watch, 0, sizeof( watch ) );
}

/// Once a second. True as long as she should say it: pointsSaid() when she did.
inline bool pointsTick( PointWatch &watch, int points, unsigned frame, unsigned fps, unsigned seconds )
{
	if( points <= 0 || seconds == 0 )
	{
		reset( watch );
		return false;
	}
	if( points > watch.points )
	{
		watch.since = frame;
		watch.said = false;
	}
	watch.points = points;
	return !watch.said && frame >= watch.since && frame - watch.since >= seconds * fps;
}

inline void pointsSaid( PointWatch &watch )
{
	watch.said = true;
}

/// What stands unused now (ready powers, idle factories), since when, and whether she told it. Filled anew once a
/// second: standBegin, standSee for each, standEnd. What was used in between drops off and is news the next time.
struct StandList
{
	unsigned id[MAX_STAND];
	unsigned since[MAX_STAND];
	bool said[MAX_STAND];
	bool here[MAX_STAND];
	int count;
};

inline void reset( StandList &list )
{
	memset( &list, 0, sizeof( list ) );
}

inline void standBegin( StandList &list )
{
	for( int i = 0; i < list.count; ++i )
		list.here[i] = false;
}

inline void standSee( StandList &list, unsigned id, unsigned frame )
{
	for( int i = 0; i < list.count; ++i )
		if( list.id[i] == id )
		{
			list.here[i] = true;
			return;
		}
	if( list.count == MAX_STAND )
		return;
	list.id[list.count] = id;
	list.since[list.count] = frame;
	list.said[list.count] = false;
	list.here[list.count] = true;
	++list.count;
}

inline void standEnd( StandList &list )
{
	int kept = 0;
	for( int i = 0; i < list.count; ++i )
	{
		if( !list.here[i] )
			continue;
		list.id[kept] = list.id[i];
		list.since[kept] = list.since[i];
		list.said[kept] = list.said[i];
		list.here[kept] = true;
		++kept;
	}
	list.count = kept;
}

inline bool standIsDue( const StandList &list, int i, unsigned frame, unsigned fps, unsigned seconds )
{
	return seconds != 0 && !list.said[i] && frame >= list.since[i] && frame - list.since[i] >= seconds * fps;
}

/// How many stood for `seconds` or longer and were not told yet; `longest` gets the one standing longest.
inline int standDue( const StandList &list, unsigned frame, unsigned fps, unsigned seconds, unsigned *longest )
{
	int n = 0;
	unsigned oldest = 0;
	for( int i = 0; i < list.count; ++i )
		if( standIsDue( list, i, frame, fps, seconds ) )
		{
			if( n == 0 || list.since[i] < oldest )
			{
				oldest = list.since[i];
				if( longest != nullptr )
					*longest = list.id[i];
			}
			++n;
		}
	return n;
}

inline void standSaid( StandList &list, unsigned id )
{
	for( int i = 0; i < list.count; ++i )
		if( list.id[i] == id )
			list.said[i] = true;
}

/// Tells all that were not told yet, however long they stand; how many those are.
inline int standSayAll( StandList &list )
{
	int n = 0;
	for( int i = 0; i < list.count; ++i )
	{
		n += list.said[i] ? 0 : 1;
		list.said[i] = true;
	}
	return n;
}

struct RemindGate
{
	bool hadTold, hadPower;
	unsigned lastTold, lastPower;
};

inline void reset( RemindGate &gate )
{
	memset( &gate, 0, sizeof( gate ) );
}

/// May she remind of anything now? Not in a match's first minutes, not while a strike is shown, not right after
/// another reminder or a tip. What is due waits for the next time.
inline bool mayRemind( const RemindGate &gate, const State &state, unsigned frame, unsigned fps, bool dangerShowing )
{
	if( dangerShowing || frame < TIP_QUIET_SECONDS * fps )
		return false;
	if( gate.hadTold && frame - gate.lastTold < REMIND_GAP_SECONDS * fps )
		return false;
	for( int m = 0; m < M_COUNT; ++m )
		if( isTip( (Moment)m ) && state.hadNote[m] && frame - state.lastNote[m] < REMIND_AFTER_TIP_SECONDS * fps )
			return false;
	return true;
}

inline void reminded( RemindGate &gate, unsigned frame )
{
	gate.hadTold = true;
	gate.lastTold = frame;
}

/// In a long match some power is always coming ready: a note of them only now and then, for all that wait by then.
inline bool mayRemindPower( const RemindGate &gate, unsigned frame, unsigned fps )
{
	return !gate.hadPower || frame - gate.lastPower >= REMIND_POWER_GAP_SECONDS * fps;
}

inline void powerReminded( RemindGate &gate, unsigned frame )
{
	gate.hadPower = true;
	gate.lastPower = frame;
}

/// She told of an attack a moment ago: points and factories wait for a calm moment, a power does not.
inline bool fighting( const State &state, unsigned frame, unsigned fps )
{
	return state.hadNote[M_UNDER_ATTACK] && frame - state.lastNote[M_UNDER_ATTACK] < FIGHT_SECONDS * fps;
}

/// How long points and factories have to wait: in a fight longer, but not for good (some matches are one long fight).
inline unsigned waitSeconds( unsigned seconds, bool inFight )
{
	return inFight ? seconds * 3 : seconds;
}

/// A match's length for her report: "12:05", "2:03:09". `out` holds 16 characters.
inline void clockText( unsigned frame, unsigned fps, char *out )
{
	const unsigned total = fps != 0 ? frame / fps : 0;
	const unsigned h = total / 3600, m = total / 60 % 60, s = total % 60;
	char digits[16];
	int o = 0;
	out[0] = 0;
	const unsigned parts[3] = { h, m, s };
	for( int p = h != 0 ? 0 : 1; p < 3; ++p )
	{
		unsigned v = parts[p];
		int d = 0;
		do
		{
			digits[d++] = (char)( '0' + v % 10 );
			v /= 10;
		} while( v != 0 && d < 10 );
		const bool first = p == ( h != 0 ? 0 : 1 );
		if( !first && d < 2 )
			digits[d++] = '0';
		if( !first && o < 15 )
			out[o++] = ':';
		while( d > 0 && o < 15 )
			out[o++] = digits[--d];
	}
	out[o] = 0;
}

}	// namespace GXGirl
