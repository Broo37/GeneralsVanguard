/*
**	GeneralsX: the Full Salvage upgrade. A player upgrade on the GLA Black Market (every GLA general's, and the Salvage
**	general's Scrap Yard): when it is bought, every vehicle of that player that can use salvage crates gets its full
**	salvage level at once, and so does every such vehicle the player gets later.
**
**	Retail gives salvage levels through crates only (SalvageCrateCollide), so no INI file can make this upgrade: the
**	effect is in Object::updateUpgradeModules, the button is put on the Black Market's command sets by
**	ControlBar::gxInstallFullSalvage, and its words are in gxCodeText below. Three lines of <user data>/GXHud.ini,
**	which the launcher writes:
**
**	  FullSalvageUpgrade = 1     the button is on the Black Market. Off unless set.
**	  FullSalvageCost    = 4000  its price.
**	  FullSalvageSeconds = 60    how long it takes.
**
**	The upgrade itself is known to the game in every run, with the switch or without: a saved game that holds it loads
**	either way. Without the button nobody can buy it, so nothing changes for a match that never asked for it.
**
**	This header is pure (no engine types): the rule test compiles it alone. The file is read by
**	GXFullSalvage::current() in Common/GXFullSalvageLoad.h.
*/

#pragma once

#include <cctype>
#include <cstdlib>
#include <cstring>

#define GX_FULL_SALVAGE_UPGRADE "Upgrade_GXFullSalvage"
#define GX_FULL_SALVAGE_BUTTON "Command_GXFullSalvage"
#define GX_FULL_SALVAGE_PICTURE "GXFullSalvage.tga"

namespace GXFullSalvage
{

struct Settings
{
	bool on = false;
	int cost = 4000;
	int seconds = 60;
};

/// One "Key = number" line out of the file's text; the last line of a key wins. A value that is no number keeps what
/// was there. A key is matched whole: "FullSalvageCost" is not read from a "FullSalvageCostly" line.
inline int readNumber( const char *text, const char *key, int fallback )
{
	int value = fallback;
	if (text == nullptr || key == nullptr)
		return value;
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
					value = (int)v;
			}
		}
		p = *end == '\0' ? end : end + 1;
	}
	return value;
}

inline int clamp( int v, int low, int high )
{
	return v < low ? low : (v > high ? high : v);
}

inline Settings parse( const char *text )
{
	Settings s;
	s.on = readNumber( text, "FullSalvageUpgrade", 0 ) != 0;
	s.cost = clamp( readNumber( text, "FullSalvageCost", s.cost ), 0, 100000 );
	s.seconds = clamp( readNumber( text, "FullSalvageSeconds", s.seconds ), 1, 3600 );
	return s;
}

/// Is this command set a Black Market's? Every GLA general has its own ("GLABlackMarketCommandSet",
/// "Slth_GLABlackMarketCommandSet", "Demo_GLABlackMarketCommandSetUpgrade" ...). The fake building's set
/// ("FakeGLABlackMarketCommandSet") is not one: a fake researches nothing.
inline bool isBlackMarketSet( const char *name )
{
	if (name == nullptr)
		return false;
	static const char want[] = "glablackmarketcommandset";
	static const char fake[] = "fake";
	const size_t wantLen = sizeof( want ) - 1;
	const size_t len = strlen( name );
	bool found = false;
	for (size_t at = 0; at + wantLen <= len && !found; ++at)
	{
		size_t i = 0;
		while (i < wantLen && tolower( (unsigned char)name[at + i] ) == want[i])
			++i;
		found = i == wantLen;
	}
	if (!found)
		return false;
	for (size_t at = 0; at + 4 <= len; ++at)
	{
		size_t i = 0;
		while (i < 4 && tolower( (unsigned char)name[at + i] ) == fake[i])
			++i;
		if (i == 4)
			return false;
	}
	return true;
}

/// The first free slot for the button, or -1: `used[i]` says slot i holds a button. Only the first `visible` slots
/// are looked at (the bar shows 12 buttons of a building, then Stop and Sell).
inline int freeSlot( const bool *used, int count, int visible )
{
	if (used == nullptr)
		return -1;
	for (int i = 0; i < count && i < visible; ++i)
		if (!used[i])
			return i;
	return -1;
}

/// The words of the upgrade, by string label; null for any other label. They live in the code: the game's string file
/// belongs to the mod, and a copy of it would hide the mod's own changes.
inline const wchar_t *codeText( const char *label )
{
	if (label == nullptr)
		return nullptr;
	if (strcmp( label, "UPGRADE:GXFullSalvage" ) == 0 || strcmp( label, "CONTROLBAR:GXFullSalvage" ) == 0)
		return L"Full Salvage";
	if (strcmp( label, "CONTROLBAR:ToolTipGXFullSalvage" ) == 0)
		return L"Every vehicle that can use salvage gets its full salvage level at once.\n \n Vehicles you build or capture later get it too.";
	return nullptr;
}

}	// namespace GXFullSalvage
