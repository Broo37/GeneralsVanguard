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

// The sums behind the attack alerts: which of the player's things are being hit, grouped into fronts (one alert for one
// fight), which front the jump key shows next, where on the screen's edge an arrow points to a front that is out of
// view, and the setting that switches it off. The game's own alert goes quiet for the whole map for ten seconds after
// any hit; these fronts do not, so a second attack somewhere else is told.
// Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <string.h>

#include "GameClient/GXStrikeWarn.h"		// valueOf and sameWord, to read the same small settings file

namespace GXAttackAlert
{

enum
{
	MAX_FRONTS = 8,
	HOLD_FRAMES = 300,			///< a front stays this long after its last hit (10 s at 30 frames a second)
	FLASH_FRAMES = 150,			///< its arrow and words show this long after its last hit
	CYCLE_FRAMES = 90				///< a second press of the jump key inside this goes to the front before
};

const float SAME_FRONT = 700.0f;		///< hits this close together are one fight

enum Kind
{
	UNITS,
	SUPPLY,		///< a supply truck, worker or other collector
	BASE			///< a building
};

inline const char *words( int kind )
{
	return kind == BASE ? "BASE UNDER ATTACK" : kind == SUPPLY ? "SUPPLY UNDER ATTACK" : "UNITS UNDER ATTACK";
}

struct Front
{
	float x, y;
	int kind;
	unsigned from, last;		///< frames of its first and newest hit
};

struct State
{
	Front fronts[MAX_FRONTS];	///< oldest first
	int count;
	unsigned lastFrame;
	unsigned pressed;					///< the frame the jump key was last pressed
	int cursor;								///< how many fronts back from the newest that press showed
};

inline void reset( State &state )
{
	memset( &state, 0, sizeof( state ) );
}

inline State &state( void )
{
	static State s_state = {};
	return s_state;
}

/// Once a frame. A frame number that went back is a new match or a loaded game.
inline void tick( State &state, unsigned frame )
{
	if( frame < state.lastFrame )
		reset( state );
	state.lastFrame = frame;
	int kept = 0;
	for( int i = 0; i < state.count; ++i )
		if( state.fronts[i].last + HOLD_FRAMES > frame )
			state.fronts[kept++] = state.fronts[i];
	state.count = kept;
}

/// One of the player's things took a hit. True when this opens a new front: the moment for the sound and the ping.
/// A hit inside a live front only keeps it alive (and a building hit there makes it a BASE front).
inline bool hit( State &state, float x, float y, int kind, unsigned frame )
{
	for( int i = 0; i < state.count; ++i )
	{
		Front &front = state.fronts[i];
		const float dx = front.x - x, dy = front.y - y;
		if( front.last + HOLD_FRAMES > frame && dx * dx + dy * dy <= SAME_FRONT * SAME_FRONT )
		{
			front.last = frame;
			if( kind > front.kind )
				front.kind = kind;
			return false;
		}
	}
	if( state.count >= MAX_FRONTS )
	{
		for( int i = 1; i < MAX_FRONTS; ++i )
			state.fronts[i - 1] = state.fronts[i];
		state.count = MAX_FRONTS - 1;
	}
	Front &front = state.fronts[state.count++];
	front.x = x;
	front.y = y;
	front.kind = kind;
	front.from = frame;
	front.last = frame;
	return true;
}

/// Is this front's arrow still to be shown?
inline bool flashing( const Front &front, unsigned frame )
{
	return front.last + FLASH_FRAMES > frame;
}

/// The jump key. The first press is the game's own jump (to the newest ping): -1. A press again soon after shows the
/// front before the one just shown, then the one before that, and round again: its index in `fronts`.
inline int jump( State &state, unsigned frame )
{
	const bool again = state.pressed != 0 && frame >= state.pressed && frame - state.pressed < CYCLE_FRAMES;
	state.pressed = frame == 0 ? 1 : frame;
	if( !again || state.count < 2 )
	{
		state.cursor = 0;
		return -1;
	}
	state.cursor = ( state.cursor + 1 ) % state.count;
	return state.count - 1 - state.cursor;
}

/// Where an arrow sits on the screen's edge for something off screen in direction (dx, dy) from the middle
/// (screen pixels, y down), kept `margin` inside a screen of width x height. False when there is no direction.
inline bool edgePoint( float dx, float dy, float width, float height, float margin, float &x, float &y )
{
	const float halfW = width * 0.5f - margin, halfH = height * 0.5f - margin;
	const float ax = dx < 0.0f ? -dx : dx, ay = dy < 0.0f ? -dy : dy;
	if( halfW <= 0.0f || halfH <= 0.0f || ( ax < 0.0001f && ay < 0.0001f ) )
		return false;
	float scale = ax > 0.0001f ? halfW / ax : 1.0e9f;
	if( ay > 0.0001f && halfH / ay < scale )
		scale = halfH / ay;
	x = width * 0.5f + dx * scale;
	y = height * 0.5f + dy * scale;
	return true;
}

/// "Attacks = Off" (also No, False, 0) in the settings text switches the alerts off. The first such line counts.
inline bool onIn( const char *text )
{
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		const char *value = GXStrikeWarn::valueOf( line, "attacks" );
		if( value != nullptr )
			return !( GXStrikeWarn::sameWord( value, "off" ) || GXStrikeWarn::sameWord( value, "no" )
					|| GXStrikeWarn::sameWord( value, "false" ) || *value == '0' );
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
	return true;
}

}	// namespace GXAttackAlert