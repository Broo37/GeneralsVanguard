// THROWAWAY TEST, never for a build that is played: names what made a logic tick slow.
//
// Every logic tick is timed in parts (scripts, terrain, orders, object updates, AI and route searches, partition, the
// rest). Inside it, each object update, each route search and each map script that takes 1 ms or more is remembered.
// When the whole tick took SLOW_TICK_MS or more, one [GXHICCUP] block goes to stderr (generals-stderr.log): the parts,
// then the slowest five things with the object's kind, id, owner and place. Observation only: nothing here writes
// game state. The clock calls are in simulation files, so this build's source id differs from a normal build's.

#pragma once

#include <chrono>
#include <stdio.h>
#include <string.h>

#include "Common/Player.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/Object.h"

namespace gxhiccup
{

enum { PARTS = 7, TOP = 10 };
const double SLOW_TICK_MS = 20.0;
const double WORTH_NOTING_MS = 1.0;

struct Entry
{
	double ms;
	char what[12];
	char name[72];
	char extra[72];
	char side[40];
	unsigned id;
	float x, y;
};

struct State
{
	std::chrono::steady_clock::time_point tickStart, lastMark;
	double part[PARTS];
	Entry top[TOP];
	int count;
	int noted;			///< things of 1 ms or more this tick, kept or not
	double sum[4];		///< added-up time of many small things: 0 team rule, 1 can-build check, 2 factory search, 3 make-unit test
	int sumCount[4];
	bool running;
};

inline State &state()
{
	static State s;
	return s;
}

inline double msSince( std::chrono::steady_clock::time_point from )
{
	return std::chrono::duration<double, std::milli>( std::chrono::steady_clock::now() - from ).count();
}

inline std::chrono::steady_clock::time_point clockNow()
{
	return std::chrono::steady_clock::now();
}

inline void copyText( char *to, size_t size, const char *from )
{
	if( from == nullptr )
		from = "";
	strncpy( to, from, size - 1 );
	to[size - 1] = 0;
}

inline void begin()
{
	State &s = state();
	s.tickStart = s.lastMark = clockNow();
	for( int i = 0; i < PARTS; ++i )
		s.part[i] = 0.0;
	s.count = 0;
	s.noted = 0;
	for( int i = 0; i < 4; ++i ) { s.sum[i] = 0.0; s.sumCount[i] = 0; }
	s.running = true;
}

/// The time since the last mark belongs to part `index`.
inline void mark( int index )
{
	State &s = state();
	if( !s.running || index < 0 || index >= PARTS )
		return;
	const std::chrono::steady_clock::time_point now = clockNow();
	s.part[index] += std::chrono::duration<double, std::milli>( now - s.lastMark ).count();
	s.lastMark = now;
}

/// One thing that took `ms`. `obj` may be null (a map script has none).
inline void note( const char *what, const Object *obj, const char *extra, double ms )
{
	State &s = state();
	if( !s.running || ms < WORTH_NOTING_MS )
		return;
	++s.noted;
	int at = s.count;
	if( s.count == TOP )
	{
		if( ms <= s.top[TOP - 1].ms )
			return;
		at = TOP - 1;
	}
	else
		++s.count;
	while( at > 0 && s.top[at - 1].ms < ms )
	{
		s.top[at] = s.top[at - 1];
		--at;
	}
	Entry &e = s.top[at];
	e.ms = ms;
	copyText( e.what, sizeof( e.what ), what );
	copyText( e.extra, sizeof( e.extra ), extra );
	e.name[0] = 0;
	e.side[0] = 0;
	e.id = 0;
	e.x = e.y = 0.0f;
	if( obj != nullptr )
	{
		copyText( e.name, sizeof( e.name ), obj->getTemplate() != nullptr ? obj->getTemplate()->getName().str() : "?" );
		const Player *owner = obj->getControllingPlayer();
		if( owner != nullptr )
			copyText( e.side, sizeof( e.side ), owner->getSide().str() );
		e.id = (unsigned)obj->getID();
		if( obj->getPosition() != nullptr )
		{
			e.x = obj->getPosition()->x;
			e.y = obj->getPosition()->y;
		}
	}
}

/// Times one call and notes it when it ends.
struct Scope
{
	const char *what;
	const Object *obj;
	const char *extra;
	std::chrono::steady_clock::time_point start;
	Scope( const char *w, const Object *o, const char *x ) : what( w ), obj( o ), extra( x ), start( clockNow() ) {}
	~Scope() { note( what, obj, extra, msSince( start ) ); }
};

/// Adds its lifetime to sum index: for things too small to note one by one.
struct Sum
{
	int index;
	std::chrono::steady_clock::time_point start;
	explicit Sum( int i ) : index( i ), start( clockNow() ) {}
	~Sum() { State &s = state(); if( s.running ) { s.sum[index] += msSince( start ); ++s.sumCount[index]; } }
};

inline void endTick( unsigned frame )
{
	State &s = state();
	if( !s.running )
		return;
	s.running = false;
	const double total = msSince( s.tickStart );
	if( total < SLOW_TICK_MS )
		return;
	fprintf( stderr, "[GXHICCUP] f=%u total=%.1f scripts=%.1f terrain=%.1f orders=%.1f updates=%.1f ai=%.1f partition=%.1f rest=%.1f noted=%d\n",
		frame, total, s.part[0], s.part[1], s.part[2], s.part[3], s.part[4], s.part[5], s.part[6], s.noted );
	for( int i = 0; i < s.count; ++i )
	{
		const Entry &e = s.top[i];
		fprintf( stderr, "[GXHICCUP]   %.1f ms %s %s%s%s id=%u owner=%s at=%.0f,%.0f\n",
			e.ms, e.what, e.name, e.extra[0] ? " / " : "", e.extra, e.id, e.side, e.x, e.y );
	}
	fprintf( stderr, "[GXHICCUP]   sums: set-lookup=%.1f ms (%d) player-canBuild=%.1f ms (%d) factory-search=%.1f ms (%d) make-unit-test=%.1f ms (%d)\n",
		s.sum[0], s.sumCount[0], s.sum[1], s.sumCount[1], s.sum[2], s.sumCount[2], s.sum[3], s.sumCount[3] );
	fflush( stderr );
}

}	// namespace gxhiccup
