/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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
// GXOwnGame.h
// GeneralsX: "Comrade and Conquest", our own game: a modified build of Generals Vanguard. Its name stands here once;
// the menu line, the window, the boxes and the exe's details (RTS.RC) read it from here.
//
// NOT renamed: generalszh.exe, the window class and Documents\GeneralsX (tools, saves, maps and mods are found by them),
// and Version::getUnicodeProductTitle (Common/version.cpp is in the SimID digest, a name must not move that).
//
// Online play needs Vanguard's own servers (sign-in, relay, its Discord application). This build stays off them unless
// GXHud.ini says OnlinePlay = 1. A match in the local network needs none of them and works either way.
#pragma once

#define GX_OWN_NAME "Comrade and Conquest"
#define GX_OWN_BASED_ON "Generals Vanguard 0.9.97"
#define GX_OWN_MODIFIED "A modified version of Generals Vanguard 0.9.97"	// one literal: rc.exe joins none

#ifndef RC_INVOKED

#define GX_OWN_WIDE2( s ) L##s
#define GX_OWN_WIDE( s ) GX_OWN_WIDE2( s )
#define GX_OWN_NAME_W GX_OWN_WIDE( GX_OWN_NAME )

/// OnlinePlay in GXHud.ini, 0 without the line; read once, with TheGlobalData up (GXLoginFlow.cpp).
extern bool gxOnlinePlayOn();
/// Once, in GameClient::init: with online play off no relay is ever looked up (OptionPreferences, GENERALSX_NO_RELAY).
extern void gxOnlinePlayInit();

#endif
