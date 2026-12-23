// GeneralsX: the player HUD's faction theme - which faction a side belongs to, its colours, the crest picture, the
// general's name and how wide the plate at the end of the economy row may be. No engine types, so it is tested
// stand-alone. Display only: nothing here touches the simulation.

#pragma once

namespace GXFactionTheme
{

enum Faction { FACTION_NONE, FACTION_USA, FACTION_CHINA, FACTION_GLA };

inline char lowerAscii( char c ) { return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c; }

inline bool equalsNoCase( const char *a, const char *b )
{
	if (a == nullptr || b == nullptr)
		return false;
	while (*a != 0 && *b != 0 && lowerAscii( *a ) == lowerAscii( *b ))
	{
		++a;
		++b;
	}
	return *a == 0 && *b == 0;
}

inline bool startsNoCase( const char *text, const char *prefix )
{
	if (text == nullptr || prefix == nullptr)
		return false;
	while (*prefix != 0)
	{
		if (lowerAscii( *text ) != lowerAscii( *prefix ))
			return false;
		++text;
		++prefix;
	}
	return true;
}

inline Faction factionOfName( const char *name )
{
	if (startsNoCase( name, "USA" ) || startsNoCase( name, "America" ))
		return FACTION_USA;
	if (startsNoCase( name, "China" ))
		return FACTION_CHINA;
	if (startsNoCase( name, "GLA" ))
		return FACTION_GLA;
	return FACTION_NONE;
}

/// A player template's faction: its base side (USA, China, GLA) decides; without a known one, the side's own name
/// (AmericaLaserGeneral, ChinaTankGeneral, GLA...). Anything else (an observer, a civilian side) has no theme.
inline Faction faction( const char *baseSide, const char *side )
{
	const Faction f = factionOfName( baseSide );
	return f != FACTION_NONE ? f : factionOfName( side );
}

struct Rgb { int r, g, b; };

/// The frame round the bar and the line under the economy row.
inline Rgb frame( Faction f )
{
	switch (f)
	{
		case FACTION_USA:		return Rgb{ 64, 132, 240 };
		case FACTION_CHINA:	return Rgb{ 224, 52, 52 };
		case FACTION_GLA:		return Rgb{ 64, 200, 88 };
		default:						return Rgb{ 118, 158, 214 };
	}
}

/// The tint of the glass under the command buttons.
inline Rgb glass( Faction f )
{
	switch (f)
	{
		case FACTION_USA:		return Rgb{ 24, 52, 128 };
		case FACTION_CHINA:	return Rgb{ 128, 22, 22 };
		case FACTION_GLA:		return Rgb{ 22, 96, 40 };
		default:						return Rgb{ 4, 13, 30 };
	}
}

/// The plate's own ground: the faction colour, dark enough for white text.
inline Rgb deep( Faction f )
{
	switch (f)
	{
		case FACTION_USA:		return Rgb{ 10, 26, 72 };
		case FACTION_CHINA:	return Rgb{ 72, 10, 10 };
		case FACTION_GLA:		return Rgb{ 10, 54, 20 };
		default:						return Rgb{ 4, 13, 30 };
	}
}

/// The faction's crest among the game's own mapped images.
inline const char *crestImage( Faction f )
{
	switch (f)
	{
		case FACTION_USA:		return "SAFactionLogoLg_US";
		case FACTION_CHINA:	return "SNFactionLogoLg_China";
		case FACTION_GLA:		return "SUFactionLogoLg_GLA";
		default:						return nullptr;
	}
}

struct General { const char *side; const wchar_t *name; const wchar_t *title; };

inline const General *general( const char *side )
{
	static const General known[] = {
		{ "AmericaAirForceGeneral", L"GENERAL GRANGER", L"AIR FORCE GENERAL" },
		{ "AmericaLaserGeneral", L"GENERAL TOWNES", L"LASER GENERAL" },
		{ "AmericaSuperWeaponGeneral", L"GENERAL ALEXANDER", L"SUPER WEAPON GENERAL" },
		{ "ChinaTankGeneral", L"GENERAL KWAI", L"TANK GENERAL" },
		{ "ChinaInfantryGeneral", L"GENERAL SHIN FAI", L"INFANTRY GENERAL" },
		{ "ChinaNukeGeneral", L"GENERAL TAO", L"NUKE GENERAL" },
		{ "GLAToxinGeneral", L"DR. THRAX", L"TOXIN GENERAL" },
		{ "GLADemolitionGeneral", L"GENERAL JUHZIZ", L"DEMOLITION GENERAL" },
		{ "GLAStealthGeneral", L"PRINCE KASSAD", L"STEALTH GENERAL" },
	};
	for (const General &g : known)
		if (equalsNoCase( side, g.side ))
			return &g;
	return nullptr;
}

/// Zero Hour's nine generals by their side; nullptr for any other side (its display name is shown instead).
inline const wchar_t *generalName( const char *side ) { const General *g = general( side ); return g ? g->name : nullptr; }
inline const wchar_t *generalTitle( const char *side ) { const General *g = general( side ); return g ? g->title : nullptr; }

enum PlateKind { PLATE_NONE, PLATE_PICTURES, PLATE_FULL };
struct PlateFit { PlateKind kind; int width; };

/// The plate at the right end of a half `half` wide whose own content needs `need`: whole (`full` wide, pictures and
/// name) when the content keeps its room, only its pictures (`pictures` wide) when not, nothing when even those would
/// cover the content. A width of 0 means there is nothing of that kind to show.
inline PlateFit fit( int half, int need, int full, int pictures )
{
	if (full > 0 && half - full >= need)
		return PlateFit{ PLATE_FULL, full };
	if (pictures > 0 && half - pictures >= need)
		return PlateFit{ PLATE_PICTURES, pictures };
	return PlateFit{ PLATE_NONE, 0 };
}

}	// namespace GXFactionTheme
