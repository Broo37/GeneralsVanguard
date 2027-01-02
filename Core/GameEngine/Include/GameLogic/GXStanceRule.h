/*
**	GeneralsX: unit stances. A player's unit takes one of three: FREE (the game as it was), STAND (it shoots what comes
**	in reach but never leaves its spot to go after an attacker) or HOLD (it takes no target by itself; an attack the
**	player orders still goes). GameLogic/GXStance.h has the rest.
**
**	This header is pure (no engine types): tests/gx/stance_test.cpp compiles it alone.
*/

#pragma once

namespace GXStanceRule
{

enum Stance
{
	FREE,			///< free fire: the game as it was
	STAND,		///< stand ground: no step after an attacker
	HOLD,			///< hold fire: no target of its own
	STANCES
};

enum
{
	SHOW_NONE = -2,		///< nothing selected that takes a stance
	SHOW_MIXED = -1		///< the selection holds more than one stance
};

inline bool valid( int stance ) { return stance >= FREE && stance < STANCES; }

/// Does a unit in that stance look for a target by itself?
inline bool takesTargets( int stance ) { return stance != HOLD; }

/// Does it leave its spot to go after the one that shot it or a friend?
inline bool goesAfterAttackers( int stance ) { return stance == FREE; }

inline const wchar_t *name( int stance )
{
	return stance == STAND ? L"Stand ground" : stance == HOLD ? L"Hold fire" : L"Free fire";
}

inline const wchar_t *shortName( int stance )
{
	return stance == STAND ? L"STAND GROUND" : stance == HOLD ? L"HOLD FIRE" : L"FREE FIRE";
}

/// What the chip lights for a selection: how many selected units are in each stance. A stance, SHOW_MIXED or
/// SHOW_NONE.
inline int shown( const int count[STANCES] )
{
	int lit = SHOW_NONE;
	for (int i = 0; i < STANCES; ++i)
	{
		if (count[i] <= 0)
			continue;
		if (lit != SHOW_NONE)
			return SHOW_MIXED;
		lit = i;
	}
	return lit;
}

}	// namespace GXStanceRule
