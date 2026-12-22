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

// GeneralsX: MODS on the main menu: a small button that opens a list of what this start loaded - the mod picked with -mod
// and its archives (named by the mod folder's optional gxmodlist.txt), Generals Vanguard's own patch archives, and a count
// of the game's. Read only: nothing is switched here. The rows are GameClient/GXModList.h's; this file is the window.
// The button is a child of the main menu and goes with it; the open panel is a modal root window, as the game's own popups
// are, so nothing behind it takes a click or a key while it is open (Esc or its X close it). destroy() closes it.

#pragma once

#include "Lib/BaseType.h"

class GameWindow;

namespace GXModsPanel
{
	/// Build the MODS button in the main menu's parent window. Safe to call again: the old pointers are dropped first.
	void createButton( GameWindow *parent );
	/// Main menu shutdown: close the panel (a root window, it does not go with the menu) and destroy the button.
	void destroy( void );
	/// A GBM_SELECTED on the main menu: TRUE when it was the MODS button (the panel opens).
	Bool handleSelected( GameWindow *control );
	Bool isOpen( void );
}
