/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 GeneralsX contributors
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

// GeneralsX: the skirmish medals, the game's side (the table, steps and texts are GameClient/GXHonors.h). On with a
// PlayerHonorLook other than 0 in GXHud.ini; without it nothing here does anything and the Skirmish menu shows the game's
// own Battle Honors. The counts are kept in GXHonors.ini in the user's folder. The game's own SkirmishStats.ini is only
// read, once, for the wins and losses it already holds.
// Client state only: the simulation tells what happened (InGameUI's gxNote... calls, deferred to the client's side) and
// nothing is read back into it.

#pragma once

#include "Lib/BaseType.h"

class GameWindow;

namespace GXHonorsBoard
{
	/// PlayerHonorLook is not 0 (read once a run).
	Bool on( void );

	/// Once per UI update: what the match's score sheet gained since the last look.
	void update( void );
	/// The local player fired a superweapon of this side (a GXHonors::Family).
	void superweaponFired( Int family );
	/// The match, or the mission, was won or lost. The first word counts.
	void matchEnded( Bool won );
	/// Another match or a loaded save begins, or the match is left.
	void matchChanged( void );

	/// The Skirmish menu's Battle Honors box shows the medals from now on.
	void showIn( GameWindow *list );
	struct Record { Int wins, losses, streak, bestStreak; };
	Record record( void );
}
