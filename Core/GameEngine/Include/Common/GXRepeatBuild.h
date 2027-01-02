/*
**	GeneralsX: repeat production. Alt + click on a unit's build button and its factory keeps making that unit: whenever none
**	of it is left in the queue, one more is ordered, at the usual price and time. Alt + click again, or taking the unit out of
**	the queue, ends it. No money, a full queue or full parking places only make it wait. One line in <user data>/GXHud.ini:
**
**	  RepeatBuild = 1     (also without the line) Alt + click switches repeat on and off. 0 is the game as it was.
**
**	The click travels as the build order it replaces (MSG_QUEUE_UNIT_CREATE), told apart by its second number, which nothing
**	reads any more: so a replay of a solo game repeats what the match did. A network match never repeats. Which units repeat is
**	the factory's own list (ProductionUpdate) and is not in a save: after a load every factory builds as it always did.
**
**	This header is pure (no engine types): tests/gx/repeat_build_test.cpp compiles it alone.
*/

#pragma once

namespace GXRepeatBuild
{

/// The second number of MSG_QUEUE_UNIT_CREATE that means "switch repeat for this unit". A production ID (what old replays
/// carry there) counts up from 1 and is never negative.
const int TOGGLE = -0x47585250;

/// At most this many kinds of unit repeat in one factory: its queue has nine places.
const int MAX_KINDS = 9;

/// A factory looks at its list once in this many logic frames.
const unsigned LOOK_EVERY = 8;

/// Does this click switch repeat, instead of ordering a unit? Shift and Ctrl are the batch keys: with them it is an order.
constexpr bool clickToggles( bool switchOn, bool networkMatch, bool alt, bool shift, bool ctrl )
{
	return switchOn && !networkMatch && alt && !shift && !ctrl;
}

/// Does the logic take this order as the switch?
constexpr bool orderToggles( int secondNumber, bool networkMatch )
{
	return !networkMatch && secondNumber == TOGGLE;
}

/// Is it this factory's turn to look at its list? Factories take turns by their id, so they never all look in one frame.
constexpr bool looksNow( unsigned frame, unsigned factoryId )
{
	return ( frame + factoryId ) % LOOK_EVERY == 0;
}

enum Step
{
	WAIT,			///< nothing now: one is still in the queue, or it cannot be ordered yet
	ORDER,		///< order one more
	FORGET		///< this unit may not be built any more: it leaves the list
};

/// What a factory does for one unit on its list. `inQueue`: how many of it wait or are being made. `allowed`: the player
/// may still build it at all (a script can take a unit away). `canNow`: an order would go through this moment.
constexpr Step step( int inQueue, bool allowed, bool canNow )
{
	return !allowed ? FORGET : inQueue > 0 ? WAIT : canNow ? ORDER : WAIT;
}

/// Switch `kind` in a list of `count` kinds (room for MAX_KINDS). Returns the new count; `*on` says what it is now. A full
/// list takes no more.
template<typename T>
inline int toggle( T *list, int count, T kind, bool *on )
{
	for( int i = 0; i < count; ++i )
	{
		if( list[i] == kind )
		{
			for( int k = i + 1; k < count; ++k )
				list[k - 1] = list[k];
			*on = false;
			return count - 1;
		}
	}
	if( count >= MAX_KINDS )
	{
		*on = false;
		return count;
	}
	list[count] = kind;
	*on = true;
	return count + 1;
}

/// Take `kind` out of the list, if it is there. Returns the new count.
template<typename T>
inline int forget( T *list, int count, T kind )
{
	bool on = false;
	for( int i = 0; i < count; ++i )
		if( list[i] == kind )
			return toggle( list, count, kind, &on );
	return count;
}

}	// namespace GXRepeatBuild
