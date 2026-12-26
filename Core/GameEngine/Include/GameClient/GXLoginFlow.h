/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 GeneralsX contributors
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

// Discord login, in the engine, on every platform: a single-shot listener on 127.0.0.1, the browser opened at the
// login service, and the service POSTs the signed assertion back to it (the security argument is in GXLoopback.h).
// No HTTP client or worker thread: the game opens a socket and a URL and verifies a signature, so it builds
// everywhere. LAN and offline play never require it; every failure lands in unauthenticated play.
//
// ONE OWNER. This file alone owns the attempt (at most one), the rule for the sign-in held, and what happens afterwards (open
// the lobby, say why not, nothing). The main menu shows the boxes and opens the lobby when told; it keeps no notes of its own.

#ifndef GX_LOGIN_FLOW_H
#define GX_LOGIN_FLOW_H

#include "Common/GameCommon.h"
#include "GameClient/Color.h"
#include "Common/UnicodeString.h"
#include "GameClient/GXOnlineGate.h"

enum GXLoginState
{
	GX_LOGIN_IDLE = 0,	///< nothing in progress. Also the state after a result has been consumed
	GX_LOGIN_WAITING,	///< the browser is open and the listener is armed
	GX_LOGIN_OK,		///< verified, written, and held by GXPlayerIdentity
	GX_LOGIN_FAILED,	///< the service refused, or what came back did not verify
	GX_LOGIN_TIMEOUT,	///< the player never finished. Not an error, and not logged as one
	GX_LOGIN_CANCELLED
};

namespace GXLoginFlow
{
	/// Open the browser page, arming the listener. While an attempt is WAITING this opens THAT attempt's page again and gives
	/// it ten new minutes: there is never a second one. FALSE if no page could be opened (no trust anchor, no socket, no
	/// browser, bot mode), with the reason queued. A failure to open it again leaves the attempt waiting.
	Bool start(void);

	/// Abandon the attempt: closes the listener and wipes the nonce. Safe when idle. Also called
	/// at teardown, because a listening socket must not outlive the engine.
	void cancel(void);

	/// Main-thread tick. One non-blocking accept; on a delivery, verifies the assertion, writes it
	/// and refreshes GXPlayerIdentity. Cheap and safe to call every frame.
	void update(void);

	GXLoginState state(void);

	/// The sign-in held, judged now (GXOnlineGate::judge).
	GXOnlineGate::Held held(void);

	// --- the main menu's side. Calls from a message box only record the answer; menuNext() acts, once the box is gone. ---
	GXOnlineGate::Press onlinePressed(void);
	void answer(Bool yes);				///< to the box onlinePressed() asked for
	void leftMenu(void);				///< the main menu is being left: a sign-in that finishes now opens nothing
	GXOnlineGate::Next menuNext(Bool menuFree);

	/// Take one queued UI line, if any. Queued rather than pushed because this module sits below
	/// the GUI and a login outlives the screen that started it.
	Bool takeMessage(UnicodeString *line, Color *color);
}

#endif	// GX_LOGIN_FLOW_H
