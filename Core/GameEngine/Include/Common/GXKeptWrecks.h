// GXKeptWrecks.h
// GeneralsX @feature Wrecks stay where they burnt out; past the wanted number the oldest sinks into the ground, the way the
// game lets every wreck go. The idea is Zero Hour Reforged's (GPL-3.0, olcayseygan); this is own code: the wreck is the
// game's own dead object, held just before it sinks (SlowDeathBehavior.cpp), so it is in saves, nothing bumps into it and a
// building put on it clears it. Vehicles and fallen aircraft (KINDOF_HULK), not buildings.
//   WrecksStay = 150    in GXHud.ini, also without the line: how many, 0 to 500; 0 is the game as it was.
// The list is pure (no engine types); the engine side is below it.

#pragma once

#include <algorithm>
#include <vector>

namespace GXKeptWrecks
{

const int USUAL = 150;
const int MOST = 500;

inline int wanted( int asked )
{
	return asked < 0 ? 0 : ( asked > MOST ? MOST : asked );
}

/// The numbers of the wrecks that stay, lowest first. The game numbers its objects as they are made: lowest is oldest.
typedef std::vector<unsigned int> List;

inline bool has( const List &list, unsigned int id )
{
	return std::binary_search( list.begin(), list.end(), id );
}

inline void add( List &list, unsigned int id )
{
	const List::iterator at = std::lower_bound( list.begin(), list.end(), id );
	if (at == list.end() || *at != id)
		list.insert( at, id );
}

inline void drop( List &list, unsigned int id )
{
	const List::iterator at = std::lower_bound( list.begin(), list.end(), id );
	if (at != list.end() && *at == id)
		list.erase( at );
}

/// Is this one among the `most` newest?
inline bool stays( const List &list, unsigned int id, int most )
{
	const List::const_iterator at = std::lower_bound( list.begin(), list.end(), id );
	return at != list.end() && *at == id && ( list.end() - at ) <= (List::difference_type)most;
}

}	// namespace GXKeptWrecks

class Object;

extern bool gxWreckIsKept( const Object *obj );		///< burnt out and staying (for the drawing side)
extern void gxKeptWrecksReset();									///< the match is over
