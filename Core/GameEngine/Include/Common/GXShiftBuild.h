/*
**	GeneralsX: build more with Shift, in every solo game. One line in <user data>/GXHud.ini:
**
**	  ShiftBuild = 1     (also without the line) Shift held while placing a building places more, and the same builder puts
**	                     them up one after the other; Shift on a unit's build button queues 5, Ctrl 20, both up to 100.
**	                     0 is the game as it was.
**
**	The two are Zero Hour Reforged's, in this engine since the Pro Rules (Common/GXProRules.h), where the host of a lobby or
**	a skirmish ticks them. Missions and the Generals Challenge have no such screen. The switch adds them to whatever the
**	match's own rules are, and never writes them into those: a save, a lobby and the score screen know nothing of it, and a
**	save made with it on plays without it once it is off. A network match keeps to the rules its host ticked.
**
**	This header is pure (no engine types): tests/gx/shift_build_test.cpp compiles it alone. The engine side is
**	GameLogic::gxShiftRules.
*/

#pragma once

#include "Common/GXProRules.h"

namespace GXShiftBuild
{

const unsigned RULES = GXProRules::SHIFT_PRODUCTION_QUEUE | GXProRules::SHIFT_PLACE_BUILDINGS;

/// What the switch adds to the match's rules.
inline unsigned added( bool on, bool networkMatch )
{
	return on && !networkMatch ? RULES : 0u;
}

/// Is `bit` in force, by the match's own rules or by the switch?
inline bool inForce( unsigned matchRules, unsigned added, unsigned bit )
{
	return ( ( matchRules | added ) & bit ) != 0;
}

/// A site nobody works on: does it wait for the builder that placed it with Shift?
inline bool waits( bool ruleInForce, bool underConstruction, bool hasBuilder, bool placerAlive, bool placerIsItsPlayers )
{
	return ruleInForce && underConstruction && !hasBuilder && placerAlive && placerIsItsPlayers;
}

/// A building stayed on the cursor because Shift was held: does it leave now? Not while the button is down on a spot.
inline bool placingEnds( bool onTheCursor, bool shiftHeld, bool buttonDown )
{
	return onTheCursor && !shiftHeld && !buttonDown;
}

}	// namespace GXShiftBuild
