/*
**	GeneralsX: fair eyes. One line in <user data>/GXHud.ini:
**
**	  FairEyes = 1     enemy units only pick targets that their own side can see; 0 (also without the line) is the
**	                   game as it was.
**
**	A person's units never open fire by themselves on something in the fog. The computer's did: retail asks the fog only
**	for people. With the switch on the same question is asked for the computer players that are at war with a person. A
**	unit may still turn on whoever hit it, as a person's units do. What a mission orders (attack this, hunt) is not a
**	pick of the unit's own and stays as it was.
**
**	This header is pure (no engine types): tests/gx/fair_eyes_test.cpp compiles it alone. The engine side is
**	AI::gxFairEyes in AI.cpp and PartitionFilterGXSeen in PartitionManager.cpp.
*/

#pragma once

namespace GXFairEyes
{

const unsigned NEVER = 0xffffffffu;		// the frame of the last hit of a unit that was never hit
const unsigned REMEMBER_SECONDS = 10;	// how long a unit knows who hit it

/// Whose units: a computer player's that is at war with a person, outside network matches and their replays (the file is
/// not part of what players compare).
inline bool applies( bool on, bool computerPlayer, bool enemyOfAPerson, bool networkMatch )
{
	return on && computerPlayer && enemyOfAPerson && !networkMatch;
}

/// Was the unit hit so lately that it still knows by whom?
inline bool remembersHit( unsigned hitFrame, unsigned now, unsigned framesPerSecond )
{
	return hitFrame != NEVER && hitFrame <= now && now - hitFrame <= REMEMBER_SECONDS * framesPerSecond;
}

/// May the unit pick this target?
inline bool mayPick( bool sideSeesIt, bool itHitMeLately )
{
	return sideSeesIt || itHitMeLately;
}

}	// namespace GXFairEyes
