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

// The flight recorder: a diary the game keeps while a match is played, read afterwards. Each watched feature writes
// one line the first time it really happens in a match ("[GXREC] f=5120 strike.soon SCUD STORM 60s"), a screenshot is
// taken a moment later, the player's own screenshot key leaves a mark line, and every few seconds a line says how
// long the pieces this fork draws took. Lines go to the game's own log (stderr).
// On only when the game is started with GX_REC in its environment (a launcher's switch); otherwise every call here is
// one branch on a constant. Display only: nothing the simulation reads.
// The sums (GXRecorder::Core) use nothing of the game, so this header can be built and tested on its own.

#pragma once

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <chrono>
#include <mutex>

namespace GXRecorder
{

enum
{
	MAX_KEYS = 96,					///< different first-time lines in one match
	KEY_CHARS = 32,
	MAX_SHOTS = 40,					///< screenshots the recorder takes in one match
	SHOT_DELAY = 20,				///< frames from a first-time line to its picture: the thing is on screen by then
	SHOT_GAP = 90,					///< frames between two pictures at least
	REPORT_FRAMES = 300			///< a timing line every 10 seconds of game time at 30 frames a second
};

enum Slot
{
	SLOT_HUD,								///< the player look: info row, plate, strike box
	SLOT_RINGS,							///< range rings and strike rings
	SLOT_SOON,							///< the pass over the superweapons
	SLOT_NAMES,							///< names drawn on buttons
	SLOT_COUNT
};

inline const char *slotName( int slot )
{
	static const char *const names[SLOT_COUNT] = { "hud", "rings", "soon", "names" };
	return slot >= 0 && slot < SLOT_COUNT ? names[slot] : "?";
}

struct Core
{
	char keys[MAX_KEYS][KEY_CHARS];
	int keyCount;
	unsigned shotAt;				///< the frame the pending picture is due, 0 for none
	unsigned lastShot;
	int shots;
	long long sumNs[SLOT_COUNT], maxNs[SLOT_COUNT];
	unsigned calls[SLOT_COUNT];
	unsigned reportFrom;		///< the frame the running timing window began
	unsigned frame;
};

inline void reset( Core &core )
{
	memset( &core, 0, sizeof( core ) );
}

/// Once a frame. A frame number that went back is a new match or a loaded game: first-time lines count again.
inline void tick( Core &core, unsigned frame )
{
	if( frame < core.frame )
		reset( core );
	core.frame = frame;
	if( core.reportFrom == 0 )
		core.reportFrom = frame;
}

/// True the first time `key` is seen in this match. A full list says no: better silent than a line every frame.
inline bool first( Core &core, const char *key )
{
	if( key == nullptr || key[0] == 0 )
		return false;
	char cut[KEY_CHARS];
	int n = 0;
	for( ; key[n] != 0 && n < KEY_CHARS - 1; ++n )
		cut[n] = key[n];
	cut[n] = 0;
	for( int i = 0; i < core.keyCount; ++i )
		if( strcmp( core.keys[i], cut ) == 0 )
			return false;
	if( core.keyCount >= MAX_KEYS )
		return false;
	memcpy( core.keys[core.keyCount++], cut, (size_t)n + 1 );
	return true;
}

/// Ask for a picture of what was just noted. Refused while one is pending, too soon after the last, or past the limit.
inline bool wantShot( Core &core )
{
	if( core.shotAt != 0 || core.shots >= MAX_SHOTS )
		return false;
	if( core.shots > 0 && core.frame < core.lastShot + SHOT_GAP )
		return false;
	core.shotAt = core.frame + SHOT_DELAY;
	return true;
}

/// True on the frame the pending picture is to be taken.
inline bool shotDue( Core &core )
{
	if( core.shotAt == 0 || core.frame < core.shotAt )
		return false;
	core.shotAt = 0;
	core.lastShot = core.frame;
	++core.shots;
	return true;
}

inline void spent( Core &core, int slot, long long ns )
{
	if( slot < 0 || slot >= SLOT_COUNT || ns < 0 )
		return;
	core.sumNs[slot] += ns;
	if( ns > core.maxNs[slot] )
		core.maxNs[slot] = ns;
	++core.calls[slot];
}

/// Every REPORT_FRAMES: the timing line of the window that just ended, "hud=0.212/1.904x300 rings=..." (mean / worst
/// in ms, times called), slots never called left out. False when it is not time yet or nothing was timed.
inline bool report( Core &core, char *out, size_t size )
{
	if( core.frame < core.reportFrom + REPORT_FRAMES )
		return false;
	core.reportFrom = core.frame;
	size_t len = 0;
	out[0] = 0;
	for( int s = 0; s < SLOT_COUNT; ++s )
	{
		if( core.calls[s] == 0 )
			continue;
		const double mean = (double)core.sumNs[s] / (double)core.calls[s] / 1.0e6;
		const double worst = (double)core.maxNs[s] / 1.0e6;
		const int wrote = snprintf( out + len, size - len, "%s%s=%.3f/%.3fx%u", len > 0 ? " " : "", slotName( s ), mean, worst, core.calls[s] );
		if( wrote < 0 || (size_t)wrote >= size - len )
			break;
		len += (size_t)wrote;
		core.sumNs[s] = 0;
		core.maxNs[s] = 0;
		core.calls[s] = 0;
	}
	return len > 0;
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

inline std::mutex &lock( void )
{
	static std::mutex s_lock;
	return s_lock;
}

/// One diary line, the first time `key` happens in this match; a picture follows. printf-style details.
inline void note( const char *key, const char *fmt, ... )
{
	if( !on() )
		return;
	std::lock_guard<std::mutex> hold( lock() );
	Core &c = core();
	if( !first( c, key ) )
		return;
	char text[160];
	va_list ap;
	va_start( ap, fmt );
	vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );
	fprintf( stderr, "[GXREC] f=%u %s %s\n", c.frame, key, text );
	fflush( stderr );
	wantShot( c );
}

/// A line every time: the player's own screenshot key.
inline void mark( const char *fmt, ... )
{
	if( !on() )
		return;
	std::lock_guard<std::mutex> hold( lock() );
	char text[200];
	va_list ap;
	va_start( ap, fmt );
	vsnprintf( text, sizeof( text ), fmt, ap );
	va_end( ap );
	fprintf( stderr, "[GXREC] f=%u MARK %s\n", core().frame, text );
	fflush( stderr );
}

/// Once an update, with the logic frame. True when the recorder's own picture is to be taken now.
inline bool update( unsigned frame )
{
	if( !on() )
		return false;
	std::lock_guard<std::mutex> hold( lock() );
	Core &c = core();
	if( c.frame == 0 && frame != 0 && c.keyCount == 0 && c.reportFrom == 0 )
		fprintf( stderr, "[GXREC] on: first-time lines, pictures, marks, timing every %d frames\n", (int)REPORT_FRAMES );
	tick( c, frame );
	char line[200];
	if( report( c, line, sizeof( line ) ) )
		fprintf( stderr, "[GXREC] f=%u t %s\n", c.frame, line );
	const bool due = shotDue( c );
	if( due )
		fprintf( stderr, "[GXREC] f=%u shot n=%d\n", c.frame, c.shots );
	return due;
}

/// Times its own life into a slot.
class Timed
{
public:
	explicit Timed( int slot ) : m_slot( slot ), m_on( on() )
	{
		if( m_on )
			m_from = std::chrono::steady_clock::now();
	}
	~Timed()
	{
		if( !m_on )
			return;
		const long long ns = std::chrono::duration_cast<std::chrono::nanoseconds>( std::chrono::steady_clock::now() - m_from ).count();
		std::lock_guard<std::mutex> hold( lock() );
		spent( core(), m_slot, ns );
	}
private:
	int m_slot;
	bool m_on;
	std::chrono::steady_clock::time_point m_from;
};

}	// namespace GXRecorder