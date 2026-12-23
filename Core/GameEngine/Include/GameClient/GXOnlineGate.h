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

/*
**	Who may open the Online lobby, and what a sign-in leads to. Pure: the clocks and the attempt come in as arguments, so
**	scripts/test/online-gate-test.cpp covers every case. GXLoginFlow holds the one Owner; the main menu only asks it.
**
**	THE GATE IS NOT THE LOCK. The relay decides who is let in, by its own clock. The clocks here only decide when to ASK for a
**	new sign-in. A verified sign-in that is held always gets in after a No, however little time it seems to have left: this
**	machine's clock may be wrong, and if it is right the lobby says "Sign in ... /login".
*/

#pragma once

#ifndef GX_ONLINE_GATE_H
#define GX_ONLINE_GATE_H

namespace GXOnlineGate
{

// A sign-in is good for 30 days and only a bot's is renewed by itself. One that runs out during a match costs the player that
// match (the relay drops a connection without an account), so Online asks for a new one while less than this is left.
static const long long MIN_LEFT_S = 12 * 3600;

/// The sign-in this client holds.
enum Held
{
	HELD_NONE,		///< none
	HELD_SHORT,		///< one that will not last MIN_LEFT_S, or has run out
	HELD_GOOD
};

/*
 * expS: when it runs out in unix seconds, 0 = not known (or a bot's, renewed underneath): no rule.
 * pcNowS: this PC's clock. realNowS: the PC clock when the sign-in was checked plus the time that has really passed since.
 * They differ when the PC clock was changed; either one is enough to ask.
 */
inline Held judge( bool has, long long expS, long long pcNowS, long long realNowS )
{
	if (!has)
		return HELD_NONE;
	return expS > 0 && (expS - pcNowS < MIN_LEFT_S || expS - realNowS < MIN_LEFT_S) ? HELD_SHORT : HELD_GOOD;
}

/// THE ONLY RULE THAT OPENS THE LOBBY, for every way there. A declined or failed attempt is never a way in by itself.
inline bool mayEnter( Held h ) { return h != HELD_NONE; }

/// The one attempt at signing in, as far as this file cares.
enum Attempt
{
	ATTEMPT_NONE,		///< none running: never started, failed, timed out or cancelled
	ATTEMPT_WAITING,	///< the browser page is open
	ATTEMPT_OK			///< finished: the sign-in held is the new one
};

/// What the ONLINE button does.
enum Press
{
	PRESS_ENTER,			///< open the lobby
	PRESS_ASK_SIGN_IN,		///< "Sign in?"
	PRESS_ASK_RENEW,		///< "Sign in again?": Yes opens the page (the same one, if one is open), No goes in with the one held
	PRESS_ASK_PAGE_AGAIN	///< "Page closed?": Yes opens the same page again, No keeps waiting
};

/// What the main menu does now.
enum Next
{
	NEXT_NOTHING,
	NEXT_LOBBY,				///< open the lobby
	NEXT_SAY_NEEDED,		///< say that Online needs an account
	NEXT_SAY_NOT_DONE		///< say that this sign-in did not work
};

/// What happens after the player's answer or the attempt. The only copy: the main menu keeps none.
class Owner
{
public:
	Press onlinePressed( Attempt a, Held h )
	{
		m_after = AFTER_NOTHING;
		if (h == HELD_GOOD)
			return PRESS_ENTER;
		if (h == HELD_SHORT)
			return PRESS_ASK_RENEW;
		if (a != ATTEMPT_WAITING)
			return PRESS_ASK_SIGN_IN;
		m_after = AFTER_ATTEMPT;
		return PRESS_ASK_PAGE_AGAIN;
	}

	/// Yes was pressed; `pageOpened` = the browser took the page.
	void saidYes( bool pageOpened ) { m_after = pageOpened ? AFTER_ATTEMPT : AFTER_NO_PAGE; }
	/// No to signing in means "not now". No to "Page closed?" means "I am still on it".
	void saidNo() { if (!onAttempt()) m_after = AFTER_NO; }
	/// The lobby is waiting for the attempt.
	bool onAttempt() const { return m_after == AFTER_ATTEMPT; }
	bool idle() const { return m_after == AFTER_NOTHING; }
	/// The player left the main menu, or signed out. The attempt itself goes on; it opens nothing any more.
	void forget() { m_after = AFTER_NOTHING; }

	/// Asked every frame of the main menu. `menuFree`: nothing is open over it and it is not on its way elsewhere.
	Next next( Attempt a, Held h, bool menuFree )
	{
		if (!menuFree || m_after == AFTER_NOTHING || (m_after == AFTER_ATTEMPT && a == ATTEMPT_WAITING))
			return NEXT_NOTHING;
		const After was = m_after;
		// A page that could not be opened AGAIN is said once, and the attempt goes on: the first page may still be there.
		m_after = was == AFTER_NO_PAGE && a == ATTEMPT_WAITING && !mayEnter(h) ? AFTER_ATTEMPT : AFTER_NOTHING;
		// An attempt that did not finish says so, even to somebody whose old sign-in still gets them in on the next press.
		if (mayEnter(h) && (was != AFTER_ATTEMPT || a == ATTEMPT_OK))
			return NEXT_LOBBY;
		return was == AFTER_NO ? NEXT_SAY_NEEDED : NEXT_SAY_NOT_DONE;
	}

private:
	enum After { AFTER_NOTHING, AFTER_ATTEMPT, AFTER_NO, AFTER_NO_PAGE };
	After m_after = AFTER_NOTHING;
};

}	// namespace GXOnlineGate

#endif	// GX_ONLINE_GATE_H
