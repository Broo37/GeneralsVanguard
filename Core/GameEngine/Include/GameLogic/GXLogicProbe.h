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

// The flight recorder's stopwatch on the simulation: where one logic frame's time went. The frame probe (GX_GFX)
// times the drawing; a slow second with cheap drawing is the simulation, and nothing said which part of it.
// One Tick lives through GameLogic::update. A slow frame writes one diary line that splits its time over the
// update's parts and names the single slowest module call ("[GXREC] f=53301 tick 18.4 ms: scripts 0.3 ... slowest
// AmericaTankPaladin/AIUpdateInterface 6.1 ms"); every REPORT_FRAMES frames a line gives the average and the worst.
// On only with GX_REC in the environment (the recorder's own switch); otherwise a Tick is one branch on a constant.
// It reads the clock and writes to the log: nothing the simulation reads.
// The sums (GXLogicProbe::Core) use nothing of the game, so this header can be built and tested on its own.

#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <chrono>

namespace GXLogicProbe
{

enum
{
	SLOW_TENTHS = 100,			///< a logic frame this long (tenths of a millisecond: 10 ms) gets a line
	LINE_GAP = 30,					///< frames between two slow-frame lines at least: a slow minute is 60 lines, not 1800
	REPORT_FRAMES = 300,		///< the average line: every 10 seconds of game time at 30 frames a second
	NAME_CHARS = 96
};

enum Part
{
	PART_SCRIPTS,						///< the map's scripts
	PART_TERRAIN,						///< bridges, water
	PART_COMMANDS,					///< orders, the replay recorder, the frame's checksum
	PART_OBJECTS,						///< every unit's and building's update modules
	PART_AI,								///< the computer players and the path finder's queue
	PART_PARTITION,					///< who is near whom, collisions, shroud
	PART_REST,							///< clean-up, weapons, victory checks
	PART_COUNT
};

inline const char *partName( int part )
{
	static const char *const names[PART_COUNT] = { "scripts", "terrain", "commands", "objects", "ai", "partition", "rest" };
	return part >= 0 && part < PART_COUNT ? names[part] : "?";
}

struct Core
{
	long long partNs[PART_COUNT];	///< this frame
	long long slowestNs;					///< this frame's slowest module call
	char slowest[NAME_CHARS];
	unsigned calls;								///< this frame's module calls
	unsigned lastLine;						///< the frame of the last slow-frame line
	bool anyLine;
	long long sumNs, maxNs;				///< the running window
	unsigned frames, slowFrames, reportFrom, frame;
};

inline void reset( Core &core )
{
	memset( &core, 0, sizeof( core ) );
}

/// A frame begins. A frame number that went back is a new match or a loaded game.
inline void begin( Core &core, unsigned frame )
{
	if( frame < core.frame )
		reset( core );
	core.frame = frame;
	if( core.frames == 0 )
		core.reportFrom = frame;
	memset( core.partNs, 0, sizeof( core.partNs ) );
	core.slowestNs = 0;
	core.slowest[0] = 0;
	core.calls = 0;
}

inline void spent( Core &core, int part, long long ns )
{
	if( part >= 0 && part < PART_COUNT && ns > 0 )
		core.partNs[part] += ns;
}

/// One module call took `ns`. True when it is this frame's slowest so far: the caller then gives its name.
inline bool called( Core &core, long long ns )
{
	++core.calls;
	if( ns <= core.slowestNs )
		return false;
	core.slowestNs = ns;
	return true;
}

inline void name( Core &core, const char *thing, const char *module )
{
	snprintf( core.slowest, sizeof( core.slowest ), "%s/%s", thing != nullptr ? thing : "?", module != nullptr ? module : "?" );
}

inline long long total( const Core &core )
{
	long long ns = 0;
	for( int i = 0; i < PART_COUNT; ++i )
		ns += core.partNs[i];
	return ns;
}

/// The frame ended. Writes the slow-frame line into `out` when this frame earns one; true then.
inline bool end( Core &core, char *out, size_t size )
{
	const long long ns = total( core );
	core.sumNs += ns;
	if( ns > core.maxNs )
		core.maxNs = ns;
	++core.frames;
	if( ns < (long long)SLOW_TENTHS * 100000 )
		return false;
	++core.slowFrames;
	if( core.anyLine && core.frame < core.lastLine + LINE_GAP )
		return false;
	core.anyLine = true;
	core.lastLine = core.frame;
	int at = snprintf( out, size, "tick %.1f ms:", (double)ns / 1e6 );
	for( int i = 0; i < PART_COUNT && at > 0 && (size_t)at < size; ++i )
		at += snprintf( out + at, size - (size_t)at, " %s %.1f", partName( i ), (double)core.partNs[i] / 1e6 );
	if( at > 0 && (size_t)at < size )
		snprintf( out + at, size - (size_t)at, "; %u module calls, slowest %s %.1f ms", core.calls,
			core.slowest[0] != 0 ? core.slowest : "-", (double)core.slowestNs / 1e6 );
	return true;
}

/// The average line, once the window is full; true when `out` holds it. The window then starts again.
inline bool report( Core &core, char *out, size_t size )
{
	if( core.frames == 0 || core.frame < core.reportFrom + REPORT_FRAMES )
		return false;
	snprintf( out, size, "logic avg %.2f ms, worst %.1f ms, %u of %u frames over %d ms",
		(double)core.sumNs / 1e6 / (double)core.frames, (double)core.maxNs / 1e6, core.slowFrames, core.frames, SLOW_TENTHS / 10 );
	core.sumNs = core.maxNs = 0;
	core.frames = core.slowFrames = 0;
	return true;
}

// ---- the game's side -------------------------------------------------------------------------------------------------

inline bool on( void )
{
	static const bool s_on = getenv( "GX_REC" ) != nullptr;
	return s_on;
}

inline Core &core( void )
{
	static Core s_core = {};
	return s_core;
}

/// Lives through one GameLogic::update; the simulation runs on one thread.
class Tick
{
public:
	explicit Tick( unsigned frame ) : m_on( on() )
	{
		if( !m_on )
			return;
		begin( core(), frame );
		m_last = std::chrono::steady_clock::now();
	}

	~Tick()
	{
		if( !m_on )
			return;
		done( PART_REST );
		char text[320];
		Core &c = core();
		if( end( c, text, sizeof( text ) ) )
			fprintf( stderr, "[GXREC] f=%u %s\n", c.frame, text );
		if( report( c, text, sizeof( text ) ) )
		{
			fprintf( stderr, "[GXREC] f=%u %s\n", c.frame, text );
			fflush( stderr );
		}
	}

	/// The time since the last done() (or the frame's start) went to `part`.
	void done( int part )
	{
		if( !m_on )
			return;
		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
		spent( core(), part, std::chrono::duration_cast<std::chrono::nanoseconds>( now - m_last ).count() );
		m_last = now;
	}

	bool isOn( void ) const { return m_on; }

	void moduleBegin( void )
	{
		if( m_on )
			m_module = std::chrono::steady_clock::now();
	}

	/// True when the call just ended is the frame's slowest so far: give its name with moduleName().
	bool moduleEnd( void )
	{
		if( !m_on )
			return false;
		return called( core(), std::chrono::duration_cast<std::chrono::nanoseconds>( std::chrono::steady_clock::now() - m_module ).count() );
	}

	void moduleName( const char *thing, const char *module )
	{
		if( m_on )
			name( core(), thing, module );
	}

private:
	bool m_on;
	std::chrono::steady_clock::time_point m_last, m_module;
};

}	// namespace GXLogicProbe
