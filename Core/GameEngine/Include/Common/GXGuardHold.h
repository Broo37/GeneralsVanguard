/*
**	GeneralsX: how the player's own guard orders behave. Two switches in <user data>/GXHud.ini, both off unless set:
**
**	  GuardNoChase = 1     the Guard button gives the Guard Close order (the game's "guard without pursuit").
**	                       Client side only: it changes which retail order the button sends.
**	  GuardHoldGround = 1  a unit of a human player under a Guard Close order never leaves its spot: it fires at what
**	                       its weapon reaches from where it stands and lets everything else be. Game logic, so it is
**	                       never applied in a LAN or internet match (the file is not part of what players compare).
**
**	This header is pure (no engine types): ci/gxguardhold_test.cpp compiles it alone. The file is read by
**	GXGuardHold::current() in Common/GXGuardHoldLoad.h.
*/

#pragma once

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace GXGuardHold
{

struct Settings
{
	bool noChase = false;
	bool holdGround = false;
};

/// One "Key = value" switch out of the file's text; the last line of a key wins, as for every key of that file.
/// A value that is no number keeps what was there. ';' and '#' lines are comments.
inline bool readSwitch( const char *text, const char *key, bool fallback )
{
	bool on = fallback;
	if (text == nullptr || key == nullptr)
		return on;
	const size_t keyLen = strlen( key );
	const char *p = text;
	if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
		p += 3;		// a byte order mark an editor put in front
	while (*p != '\0')
	{
		const char *end = p;
		while (*end != '\0' && *end != '\n')
			++end;
		const char *s = p;
		while (s < end && (*s == ' ' || *s == '\t'))
			++s;
		size_t i = 0;
		while (i < keyLen && s + i < end && tolower( (unsigned char)s[i] ) == tolower( (unsigned char)key[i] ))
			++i;
		if (i == keyLen)
		{
			s += keyLen;
			while (s < end && (*s == ' ' || *s == '\t'))
				++s;
			if (s < end && *s == '=')
			{
				char number[16];
				size_t n = 0;
				for (++s; s < end && n + 1 < sizeof( number ); ++s)
					number[n++] = *s;
				number[n] = '\0';
				char *stop = nullptr;
				const long v = strtol( number, &stop, 10 );
				if (stop != number)
					on = v != 0;
			}
		}
		p = *end == '\0' ? end : end + 1;
	}
	return on;
}

inline Settings parse( const char *text )
{
	Settings s;
	s.noChase = readSwitch( text, "GuardNoChase", false );
	s.holdGround = readSwitch( text, "GuardHoldGround", false );
	return s;
}

/// Does this guarding unit hold its ground? Only a human player's unit under a Guard Close order of a position or an
/// object, outside network matches, and never a unit that must touch its target to hit it.
inline bool holds( const Settings &s, bool guardingSpot, bool closeOrder, bool humanPlayer, bool networkMatch, bool contactWeapon )
{
	return s.holdGround && guardingSpot && closeOrder && humanPlayer && !networkMatch && !contactWeapon;
}

}	// namespace GXGuardHold
