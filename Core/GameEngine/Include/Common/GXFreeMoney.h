/*
**	GeneralsX: unlimited money. One line in <user data>/GXHud.ini:
**
**	  UnlimitedMoney = 0     the game as it was (also without the line)
**	  UnlimitedMoney = 1     your money never goes down
**	  UnlimitedMoney = 2     nobody's money goes down, the computer players' too
**
**	A price is still asked and "paid" (sounds, the build queue, refunds all work as before), but the money stays, and a
**	purse below FLOOR is filled up to it, so the most expensive thing can always be afforded. Never in a network match
**	or its replay: the file is not part of what players compare.
**
**	This header is pure (no engine types): tests/gx/free_money_test.cpp compiles it alone. The engine side is
**	Money::gxIsFree and Money::gxTopUp in Money.cpp; Player::update calls the top-up.
*/

#pragma once

namespace GXFreeMoney
{

enum Mode { OFF = 0, YOURS = 1, EVERYBODY = 2 };

const unsigned FLOOR = 50000;	// more than the dearest thing of any mod we play costs

/// The line's number as a mode; anything else is off.
inline int modeOf( int setting )
{
	return setting == YOURS || setting == EVERYBODY ? setting : OFF;
}

/// Is this player's money free?
inline bool applies( int mode, bool person, bool computerPlayer, bool networkMatch )
{
	if (networkMatch)
		return false;
	return (mode == YOURS && person) || (mode == EVERYBODY && (person || computerPlayer));
}

/// The purse after the top-up: never below FLOOR, and never lowered.
inline unsigned toppedUp( unsigned money )
{
	return money < FLOOR ? FLOOR : money;
}

}	// namespace GXFreeMoney
