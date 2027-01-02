// GXPackLists.h
// GeneralsX: the lists of a pack, gxlists.txt in the mod folder (-mod or -pack). The engine's looks know the plain game's effects,
// particle systems and units by name; a mod names its own here. Without the file the looks know the plain game's names only.
// For drawing only: nothing the simulation reads may ask these lists.
//
// One name a line, what it is after '='. ';' starts a comment. The case of names, words and sections does not matter. A name that is
// not understood is left out, so a newer file does not break an older exe. A name given twice: the last one. A name the engine knows
// itself: the file's line counts ("None" = it is nothing special). Where a section says so, a '*' at the end of a name stands for any
// ending; a line with the whole name goes first, then the first line with a '*' that fits.
//
//     [NukeBlasts]                    ; effect lists that raise a mushroom cloud
//     My_BigNuke = Big 1.3            ; as the nuclear missile's, this size (1 without a number)
//     My_Shell = Small 0.46 2.0       ; a smaller one: its size, and how much faster it lives (1 without a number)
//
//     [NukeParts]                     ; the particle systems a big one takes the place of. '*' allowed
//     My_MushroomStem = Cloud         ; Cloud, Haze (the radiation's glow: comes back as the smoke goes) or Flash
//     My_NukeFlash* = Flash
//
//     [SmallNukeParts]                ; the same for the smaller ones. '*' allowed
//     My_Flare = Flash Shared         ; Shared: other explosions use it too, so it counts only right at the blast
//     My_Truck = Family               ; the start of names: with every ending (MushroomStem, Ring, Shockwave, ... and Flare) it is a part
//     RingOfMine = Ending             ; one more such ending, for every family
//
//     [FuelBombs]                     ; effect lists of a fuel air bomb
//     My_GasBomb = Burning            ; Open, Burning (opens already lit), Ignite, Blast (ends one that is there), BlastAlone;
//     My_BigGasBlast = Blast Moab     ; + Moab for the bigger bomb
//
//     [Gas]                           ; particle systems of poison gas, by their whole name. '*' allowed
//     My_Mist = Viral Cloud           ; the gas (Toxin, Anthrax, Gamma, Viral) and what it does (Field, Ring, Cloud, Puddle): both
//
//     [GasWords]                      ; the same by a word in the name, for the names no line of [Gas] has
//     Nerve = Viral Field             ; the gas the word stands for, and / or where it makes gas of a system: Field (in a name with
//     Fog = Cloud                     ; "Field"), Puddle (in a name with "Puddle"), Cloud (in every name without "Field")
//
//     [GasPictures]                   ; a word in the name of a gas system's picture, and that picture's own colour
//     MyRedSmoke = 1.0 0.2 0.2        ; red, green, blue, the strongest 1. The first line that fits
//
//     [Helicopters]                   ; a word in the name of an aircraft
//     Gyro = Yes                      ; Yes: a helicopter. No: never one, whatever else its name says
//
//     [Fire]                          ; the fires and embers on wrecks
//     GreyFirePicture = Yes           ; the mod's fire pictures have no colour: the engine colours them
//     EmberColour = 1.0 0.25 0.05     ; ... with these (may be left out)
//     FireColour = 1.0 0.55 0.15
//     FirstFire = My_TankFire         ; the particle system tried first for a burning tank
//
// The next ones are for the pictures a launcher puts in the user's Textures folder (GameClient/GXUserPictures.h): the mod's image that
// shows one. "None": the image stays the game's own.
//
//     [LogoPictures]                  ; faction logos (GXHud.ini PlayerLogoLook)
//     My_BigLogo = GXLogo_usa.tga 512 ; the file, its side in pixels, and the empty edge around the picture in it (0 without)
//
//     [GeneralPictures]               ; generals' icons (PlayerGeneralLook), the same way
//     My_TankIcon = GXGeneral_tank.tga 128 16
//
//     [MedalPictures]                 ; round buttons of the Generals Challenge menu (PlayerMedalLook): a medal without its ending
//     My_Medal = tank                 ; My_Medal_slvr, _blue and _orng show GXMedal_tank.tga, GXMedal_tank_over.tga and ..._picked.tga
//
//     [PortraitPictures]              ; generals' portraits (PlayerPortraitLook), as the logos. A general with one image for every pose:
//     My_Tank_L = GXPortrait_tank.tga 1024    ; the front picture; the engine finds ..._lost and ..._won beside it
//
//     [PortraitFacing]                ; which way a general looks in the image for a loss and for a win. '*' allowed
//     My_Tank_* = Left Front          ; Left, Right or Front (at the viewer); one word: the same for both
//
// Only the standard library here, nothing of the engine: tests/gx/pack_lists_test.cpp. Read by CommandLine::parseCommandLineForMod.

#pragma once

#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace GXPackLists
{

enum { MAX_FILE_BYTES = 256 * 1024 };

enum Section
{
	NUKE_BLASTS = 0, NUKE_PARTS, SMALL_NUKE_PARTS, FUEL_BOMBS, GAS, GAS_WORDS, GAS_PICTURES, HELICOPTERS, FIRE,
	LOGO_PICTURES, GENERAL_PICTURES, MEDAL_PICTURES, PORTRAIT_PICTURES, PORTRAIT_FACING,
	SECTION_COUNT
};

inline const char *sectionName( int section )
{
	static const char *const names[SECTION_COUNT] = { "NukeBlasts", "NukeParts", "SmallNukeParts", "FuelBombs", "Gas", "GasWords", "GasPictures",
		"Helicopters", "Fire", "LogoPictures", "GeneralPictures", "MedalPictures", "PortraitPictures", "PortraitFacing" };
	return names[section];
}

inline char lower( char c ) { return c >= 'A' && c <= 'Z' ? static_cast<char>( c - 'A' + 'a' ) : c; }

/// The first n characters of both, in any case (n = npos: all of them)
inline bool same( const char *a, const char *b, std::size_t n = std::string::npos )
{
	for( std::size_t i = 0; i < n; ++i )
	{
		if( lower( a[i] ) != lower( b[i] ) )
			return false;
		if( a[i] == '\0' )
			return true;
	}
	return true;
}

/// "1", "0.25", ".5": the same in every language of the system. False = not such a number
inline bool toNumber( const std::string &text, float &out )
{
	double whole = 0.0, scale = 1.0;
	bool digits = false, point = false;
	for( const char c : text )
	{
		if( c == '.' && !point )
			point = true;
		else if( c >= '0' && c <= '9' && text.size() <= 12 )
		{
			digits = true;
			whole = whole * 10.0 + ( c - '0' );
			scale = point ? scale * 10.0 : scale;
		}
		else
			return false;
	}
	if( digits )
		out = static_cast<float>( whole / scale );
	return digits;
}

struct Entry
{
	std::string name;
	std::vector<std::string> values;	///< the words after '=', as written

	bool has( const char *word ) const
	{
		for( const std::string &v : values )
		{
			if( same( v.c_str(), word ) )
				return true;
		}
		return false;
	}

	/// The numbers among the words, in order; returns how many there are (out takes the first `most`)
	int numbers( float *out, int most ) const
	{
		int n = 0;
		float value = 0.0f;
		for( const std::string &v : values )
		{
			if( !toNumber( v, value ) )
				continue;
			if( n < most )
				out[n] = value;
			++n;
		}
		return n;
	}
};

struct Lists
{
	std::vector<Entry> of[SECTION_COUNT];

	/// The line with just this name; nullptr = none
	const Entry *exact( Section section, const char *name ) const
	{
		if( name == nullptr )
			return nullptr;
		for( const Entry &e : of[section] )
		{
			if( same( e.name.c_str(), name ) )
				return &e;
		}
		return nullptr;
	}

	/// The line for this name, one with a '*' too; nullptr = none
	const Entry *find( Section section, const char *name ) const
	{
		const Entry *whole = exact( section, name );
		if( whole != nullptr || name == nullptr )
			return whole;
		for( const Entry &e : of[section] )
		{
			if( e.name.size() > 1 && e.name.back() == '*' && same( e.name.c_str(), name, e.name.size() - 1 ) )
				return &e;
		}
		return nullptr;
	}

	int names() const
	{
		std::size_t n = 0;
		for( const std::vector<Entry> &list : of )
			n += list.size();
		return static_cast<int>( n );
	}

	int sections() const		///< with something in them
	{
		int n = 0;
		for( const std::vector<Entry> &list : of )
			n += list.empty() ? 0 : 1;
		return n;
	}
};

/// This start's lists: empty until the mod folder's file is read, and for good without one.
inline Lists &lists()
{
	static Lists s;
	return s;
}

/// The lists in a file's text. Never fails: what is not understood is left out.
inline Lists parse( const std::string &text )
{
	const char *const blanks = " \t\r\n";
	const auto trimmed = [blanks]( const std::string &s )
	{
		const std::string::size_type first = s.find_first_not_of( blanks );
		return first == std::string::npos ? std::string() : s.substr( first, s.find_last_not_of( blanks ) - first + 1 );
	};

	Lists out;
	int section = SECTION_COUNT;		// SECTION_COUNT: none, or one this exe does not know
	std::string::size_type at = text.compare( 0, 3, "\xEF\xBB\xBF" ) == 0 ? 3 : 0;		// Notepad's UTF-8 mark
	while( at < text.size() )
	{
		std::string::size_type end = text.find( '\n', at );
		if( end == std::string::npos )
			end = text.size();
		std::string line = text.substr( at, end - at );
		at = end + 1;

		line = trimmed( line.substr( 0, line.find( ';' ) ) );
		if( line.empty() )
			continue;
		if( line[0] == '[' )
		{
			const std::string name = trimmed( line.substr( 1, line.find( ']' ) - 1 ) );
			for( section = 0; section < SECTION_COUNT && !same( name.c_str(), sectionName( section ) ); )
				++section;
			continue;
		}

		const std::string::size_type equals = line.find( '=' );
		if( section == SECTION_COUNT || equals == std::string::npos )
			continue;
		Entry entry;
		entry.name = trimmed( line.substr( 0, equals ) );
		for( std::string::size_type from = line.find_first_not_of( blanks, equals + 1 ); from != std::string::npos; )
		{
			const std::string::size_type to = line.find_first_of( blanks, from );
			entry.values.push_back( line.substr( from, to == std::string::npos ? to : to - from ) );
			from = to == std::string::npos ? to : line.find_first_not_of( blanks, to );
		}
		if( entry.name.empty() || entry.values.empty() )
			continue;

		std::vector<Entry> &list = out.of[section];
		std::size_t i = 0;
		while( i < list.size() && !same( list[i].name.c_str(), entry.name.c_str() ) )
			++i;
		if( i < list.size() )
			list[i] = entry;
		else
			list.push_back( entry );
	}
	return out;
}

/// How a wreck's embers and fires are coloured, and the fire tried first
struct Fire
{
	bool tint = false;			///< off: the pictures keep their own colour
	float ember[3] = { 1.0f, 0.25f, 0.05f };
	float fire[3] = { 1.0f, 0.55f, 0.15f };
	std::string first;			///< empty: the engine's own order
};

inline Fire fireOf( const Lists &from )
{
	Fire is;
	if( const Entry *e = from.exact( FIRE, "GreyFirePicture" ) )
		is.tint = e->has( "Yes" );
	float colour[3];
	const Entry *e = from.exact( FIRE, "EmberColour" );
	if( e != nullptr && e->numbers( colour, 3 ) == 3 )
		std::memcpy( is.ember, colour, sizeof( colour ) );
	e = from.exact( FIRE, "FireColour" );
	if( e != nullptr && e->numbers( colour, 3 ) == 3 )
		std::memcpy( is.fire, colour, sizeof( colour ) );
	if( ( e = from.exact( FIRE, "FirstFire" ) ) != nullptr )
		is.first = e->values[0];
	return is;
}

}  // namespace GXPackLists
