// GXArmyBox.h
// GeneralsX: a box drawn over army and workers takes the army. Alt + box takes everyone, as the game did; Ctrl + box takes the
// selected units in it out of the selection. An idea of Zero Hour Reforged (olcayseygan, GPL-3.0), written anew.
//
// Here are the rules (pure, tests/gx/army_box_test.cpp); InGameUI.cpp looks at the units, SelectionXlat.cpp asks.

#pragma once

#include <vector>

namespace GXArmyBox
{
	enum Kind { OTHER, WORKER, ARMY };

	/// One of the player's own units. A supply helicopter with soldiers in it is on a mission, not at work.
	/// `noOrders`: what the select-all key leaves out, like the drone that follows a tank; it makes no army.
	inline Kind kindOf( bool builds, bool gathers, bool carries, bool noOrders )
	{
		if( noOrders )
			return OTHER;
		if( builds || ( gathers && !carries ) )
			return WORKER;
		return ARMY;
	}

	/// The workers leave the box only when somebody of the army stays in it.
	inline bool workersLeave( const std::vector<Kind> &box )
	{
		bool worker = false, army = false;
		for( Kind kind : box )
		{
			worker = worker || kind == WORKER;
			army = army || kind == ARMY;
		}
		return worker && army;
	}
}
