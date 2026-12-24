// GXKeyList.h
// The key list: the game writes its final key table to <user data>/GXKeyList.txt at every start, so a launcher can
// show which keys and key combinations this game really has. This file is the pure part (one row of that file, and
// the text conversions it needs); MetaEvent.cpp gathers the rows at the end of MetaMap::generateMetaMap.
//
// The file: UTF-8, '\n' lines, tab-separated.
//   # GXKeyList 1
//   # mod=<the -mod argument as given, empty for none>
//   <source>\t<action>\t<key>\t<mods>\t<transition>\t<usable>\t<category>\t<name>\t<description>
// source: "map" a meta-map record, "general" a chord held outside the meta map, "ours" a key of an added feature.
// Nothing here is read by the simulation.

#pragma once

#include <string>

namespace GXKeyList
{

inline const char *fileName( void ) { return "GXKeyList.txt"; }
inline const char *header( void ) { return "# GXKeyList 1"; }

/// A field may not hold what separates fields and rows: tabs and line breaks become spaces.
inline std::string field( const char *text )
{
	std::string out = text != nullptr ? text : "";
	for( size_t i = 0; i < out.size(); ++i )
	{
		if( out[i] == '\t' || out[i] == '\r' || out[i] == '\n' )
			out[i] = ' ';
	}
	return out;
}

/// One row, with its line break. An empty category is written "-".
inline std::string row( const char *source, const char *action, const char *key, const char *mods,
	const char *transition, const char *usable, const char *category, const char *name, const char *description )
{
	const std::string kind = field( category );
	std::string out = field( source );
	out += '\t'; out += field( action );
	out += '\t'; out += field( key );
	out += '\t'; out += field( mods );
	out += '\t'; out += field( transition );
	out += '\t'; out += field( usable );
	out += '\t'; out += kind.empty() ? std::string( "-" ) : kind;
	out += '\t'; out += field( name );
	out += '\t'; out += field( description );
	out += '\n';
	return out;
}

/// Wide text (UTF-16 on Windows, UTF-32 elsewhere) as UTF-8. A lone surrogate becomes '?'.
inline std::string utf8( const wchar_t *text )
{
	std::string out;
	if( text == nullptr )
		return out;
	for( size_t i = 0; text[i] != 0; ++i )
	{
		unsigned long c = (unsigned long)text[i] & ( sizeof( wchar_t ) == 2 ? 0xFFFFul : 0xFFFFFFFFul );
		if( c >= 0xD800 && c <= 0xDBFF )
		{
			const unsigned long low = (unsigned long)text[i + 1] & 0xFFFFul;
			if( low >= 0xDC00 && low <= 0xDFFF )
			{
				c = 0x10000 + ( ( c - 0xD800 ) << 10 ) + ( low - 0xDC00 );
				++i;
			}
			else
				c = '?';
		}
		else if( ( c >= 0xDC00 && c <= 0xDFFF ) || c > 0x10FFFF )
			c = '?';
		if( c < 0x80 )
			out += (char)c;
		else if( c < 0x800 )
		{
			out += (char)( 0xC0 | ( c >> 6 ) );
			out += (char)( 0x80 | ( c & 0x3F ) );
		}
		else if( c < 0x10000 )
		{
			out += (char)( 0xE0 | ( c >> 12 ) );
			out += (char)( 0x80 | ( ( c >> 6 ) & 0x3F ) );
			out += (char)( 0x80 | ( c & 0x3F ) );
		}
		else
		{
			out += (char)( 0xF0 | ( c >> 18 ) );
			out += (char)( 0x80 | ( ( c >> 12 ) & 0x3F ) );
			out += (char)( 0x80 | ( ( c >> 6 ) & 0x3F ) );
			out += (char)( 0x80 | ( c & 0x3F ) );
		}
	}
	return out;
}

/// A key an added feature reads by itself (not through the meta map). `key` and `mods` in the INI spelling.
struct Ours
{
	const char *action;
	const char *key;
	const char *mods;
	const char *name;
	const char *description;
};

/// The added features' own keys, ended by an entry without an action. A feature that reads a key adds its line here.
inline const Ours *ours( void )
{
	static const Ours s_ours[] =
	{
		{ "RingsHoldKey", "KEY_CAPSLOCK", "NONE", "Range rings of all your defenses", "While held: the reach of every armed building of yours." },
		{ "RingsToggleKey", "KEY_CAPSLOCK", "CTRL", "Range rings on or off", "Rings on selecting and placing, until the game is closed." },
		{ nullptr, nullptr, nullptr, nullptr, nullptr }
	};
	return s_ours;
}

}	// namespace GXKeyList
