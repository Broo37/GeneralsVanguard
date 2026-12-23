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

// GeneralsX @feature One font for the whole game, read from a font file the player names.
//
// <user data>/GXFont.ini (UTF-8, the "Key = value" lines of GXHud.ini):
//
//   FontFile = C:\Fonts\Rajdhani-SemiBold.ttf   full path of a .ttf or .otf; no key, no value or no file = stock fonts
//   Face     = Rajdhani SemiBold                optional: the face to ask the system for (default: read from the file)
//   Keep     = CCN*; Russo One                  optional: faces never replaced, a trailing * matches any ending
//                                               (default CCN*: a mod's icon fonts must keep their glyphs)
//
// The file is added to this process only (FR_PRIVATE), so nothing is installed and nothing outlives the game.
// FontLibrary::getFont then asks for that face whatever face a window or Language.ini named. Sizes are untouched.
// The choice is read once at start.
//
// The rules below use the standard library only, so they compile and are tested on their own. The loader at the end
// needs <windows.h> and is compiled only where GXFONTFILE_WITH_LOADER is defined before the include.
//
// Header only on purpose: no new translation unit, and no file of the simulation source digest is touched.

#pragma once

#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace gxfont
{

struct Settings
{
	std::string fontFile;							///< UTF-8 path; empty = stock fonts
	std::string face;									///< empty = read it from the file
	std::vector<std::string> keep;		///< faces never replaced
};

inline char lowerAscii( char c )
{
	return ( c >= 'A' && c <= 'Z' ) ? (char)( c - 'A' + 'a' ) : c;
}

inline bool equalsCI( std::string_view a, std::string_view b )
{
	if( a.size() != b.size() )
		return false;
	for( size_t i = 0; i < a.size(); ++i )
		if( lowerAscii( a[i] ) != lowerAscii( b[i] ) )
			return false;
	return true;
}

inline std::string_view trim( std::string_view s )
{
	while( !s.empty() && ( s.front() == ' ' || s.front() == '\t' || s.front() == '\r' || s.front() == '\n' ) )
		s.remove_prefix( 1 );
	while( !s.empty() && ( s.back() == ' ' || s.back() == '\t' || s.back() == '\r' || s.back() == '\n' ) )
		s.remove_suffix( 1 );
	return s;
}

/// The value of "key = value" when `line` is that key's line (key matched without case, "KeyX" is not "Key").
inline bool valueOf( std::string_view line, std::string_view key, std::string_view &value )
{
	if( line.size() < key.size() || !equalsCI( line.substr( 0, key.size() ), key ) )
		return false;
	std::string_view rest = trim( line.substr( key.size() ) );
	if( rest.empty() || rest.front() != '=' )
		return false;
	value = trim( rest.substr( 1 ) );
	return true;
}

inline Settings parseSettings( std::string_view text )
{
	Settings s;
	s.keep.push_back( "CCN*" );

	if( text.size() >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF )
		text.remove_prefix( 3 );

	while( !text.empty() )
	{
		const size_t eol = text.find( '\n' );
		const std::string_view line = trim( text.substr( 0, eol ) );
		text = ( eol == std::string_view::npos ) ? std::string_view() : text.substr( eol + 1 );

		if( line.empty() || line.front() == ';' || line.front() == '#' )
			continue;

		std::string_view value;
		if( valueOf( line, "FontFile", value ) )
		{
			// a path pasted from Explorer's "Copy as path" comes in quotes
			if( value.size() >= 2 && value.front() == '"' && value.back() == '"' )
				value = trim( value.substr( 1, value.size() - 2 ) );
			s.fontFile.assign( value );
		}
		else if( valueOf( line, "Face", value ) )
		{
			s.face.assign( value );
		}
		else if( valueOf( line, "Keep", value ) )
		{
			s.keep.clear();
			while( !value.empty() )
			{
				const size_t semi = value.find( ';' );
				const std::string_view one = trim( value.substr( 0, semi ) );
				if( !one.empty() )
					s.keep.emplace_back( one );
				value = ( semi == std::string_view::npos ) ? std::string_view() : value.substr( semi + 1 );
			}
		}
	}
	return s;
}

inline bool isKept( std::string_view face, const std::vector<std::string> &keep )
{
	for( const std::string &k : keep )
	{
		if( !k.empty() && k.back() == '*' )
		{
			const std::string_view prefix( k.data(), k.size() - 1 );
			if( face.size() >= prefix.size() && equalsCI( face.substr( 0, prefix.size() ), prefix ) )
				return true;
		}
		else if( equalsCI( face, k ) )
		{
			return true;
		}
	}
	return false;
}

/// The face to really ask for when a window asks for `asked`.
inline std::string choose( std::string_view asked, std::string_view chosenFace, const std::vector<std::string> &keep )
{
	if( chosenFace.empty() || isKept( asked, keep ) )
		return std::string( asked );
	return std::string( chosenFace );
}

enum class NameResult { Ok, NotAFont, Truncated, NoFamilyName, Collection };

inline const char *reason( NameResult r )
{
	switch( r )
	{
		case NameResult::Ok:						return "ok";
		case NameResult::NotAFont:			return "not a TrueType or OpenType font file";
		case NameResult::Truncated:			return "the font file is cut short or damaged";
		case NameResult::NoFamilyName:	return "the font file has no family name";
		case NameResult::Collection:		return "font collections (.ttc) are not supported, use a single .ttf or .otf";
	}
	return "unknown";
}

inline void appendUtf8( std::string &out, unsigned long cp )
{
	if( cp < 0x80 )
	{
		out += (char)cp;
	}
	else if( cp < 0x800 )
	{
		out += (char)( 0xC0 | ( cp >> 6 ) );
		out += (char)( 0x80 | ( cp & 0x3F ) );
	}
	else if( cp < 0x10000 )
	{
		out += (char)( 0xE0 | ( cp >> 12 ) );
		out += (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
		out += (char)( 0x80 | ( cp & 0x3F ) );
	}
	else
	{
		out += (char)( 0xF0 | ( cp >> 18 ) );
		out += (char)( 0x80 | ( ( cp >> 12 ) & 0x3F ) );
		out += (char)( 0x80 | ( ( cp >> 6 ) & 0x3F ) );
		out += (char)( 0x80 | ( cp & 0x3F ) );
	}
}

/// The family name (name id 1) of a single-font sfnt file. Every read is checked against `size`.
inline NameResult familyName( const unsigned char *data, size_t size, std::string &outUtf8 )
{
	outUtf8.clear();

	const auto u16 = [data]( size_t at ) -> unsigned long { return ( (unsigned long)data[at] << 8 ) | data[at + 1]; };
	const auto u32 = [data]( size_t at ) -> unsigned long {
		return ( (unsigned long)data[at] << 24 ) | ( (unsigned long)data[at + 1] << 16 ) | ( (unsigned long)data[at + 2] << 8 ) | data[at + 3];
	};

	if( data == nullptr || size < 4 )
		return NameResult::NotAFont;
	const unsigned long version = u32( 0 );
	if( version == 0x74746366UL )	// 'ttcf'
		return NameResult::Collection;
	if( version != 0x00010000UL && version != 0x4F54544FUL /* OTTO */ && version != 0x74727565UL /* true */ )
		return NameResult::NotAFont;
	if( size < 12 )
		return NameResult::Truncated;

	const size_t tableCount = u16( 4 );
	if( size < 12 + tableCount * 16 )
		return NameResult::Truncated;

	size_t nameAt = 0, nameLen = 0;
	bool found = false;
	for( size_t i = 0; i < tableCount && !found; ++i )
	{
		const size_t rec = 12 + i * 16;
		if( u32( rec ) == 0x6E616D65UL )	// 'name'
		{
			nameAt = u32( rec + 8 );
			nameLen = u32( rec + 12 );
			found = true;
		}
	}
	if( !found )
		return NameResult::NoFamilyName;
	if( nameAt > size || nameLen > size - nameAt || nameLen < 6 )
		return NameResult::Truncated;

	const size_t count = u16( nameAt + 2 );
	const size_t stringsAt = u16( nameAt + 4 );
	if( nameLen < 6 + count * 12 || stringsAt > nameLen )
		return NameResult::Truncated;

	int bestRank = 0;
	bool damaged = false;
	for( size_t i = 0; i < count; ++i )
	{
		const size_t rec = nameAt + 6 + i * 12;
		const unsigned long platform = u16( rec ), encoding = u16( rec + 2 ), language = u16( rec + 4 ), nameId = u16( rec + 6 );
		const size_t len = u16( rec + 8 ), off = u16( rec + 10 );
		if( nameId != 1 )
			continue;

		int rank = 0;
		if( platform == 3 )
			rank = ( language == 0x0409 ) ? 3 : 2;
		else if( platform == 0 )
			rank = 2;
		else if( platform == 1 && encoding == 0 )
			rank = 1;
		if( rank <= bestRank )
			continue;

		if( off > nameLen - stringsAt || len > nameLen - stringsAt - off )
		{
			damaged = true;
			continue;
		}
		const unsigned char *s = data + nameAt + stringsAt + off;

		std::string text;
		bool good = len > 0;
		if( platform == 1 )
		{
			// Mac Roman: only its ASCII half is taken, anything else would need a table
			for( size_t k = 0; k < len && good; ++k )
			{
				if( s[k] < 0x20 || s[k] >= 0x7F )
					good = false;
				else
					text += (char)s[k];
			}
		}
		else
		{
			if( len % 2 != 0 )
				good = false;
			for( size_t k = 0; k + 1 < len && good; k += 2 )
			{
				unsigned long cp = ( (unsigned long)s[k] << 8 ) | s[k + 1];
				if( cp >= 0xD800 && cp <= 0xDBFF )
				{
					if( k + 3 >= len )
					{
						good = false;
						break;
					}
					const unsigned long low = ( (unsigned long)s[k + 2] << 8 ) | s[k + 3];
					if( low < 0xDC00 || low > 0xDFFF )
					{
						good = false;
						break;
					}
					cp = 0x10000 + ( ( cp - 0xD800 ) << 10 ) + ( low - 0xDC00 );
					k += 2;
				}
				else if( ( cp >= 0xDC00 && cp <= 0xDFFF ) || cp < 0x20 )
				{
					good = false;
					break;
				}
				appendUtf8( text, cp );
			}
		}

		if( good && !text.empty() )
		{
			outUtf8 = text;
			bestRank = rank;
		}
	}

	if( bestRank > 0 )
		return NameResult::Ok;
	return damaged ? NameResult::Truncated : NameResult::NoFamilyName;
}

/// What the loader decided at start; empty face = stock fonts.
struct Active
{
	std::string face;
	std::vector<std::string> keep;
};

inline Active &active( void )
{
	static Active s_active;
	return s_active;
}

inline const std::string &activeFace( void ) { return active().face; }
inline const std::vector<std::string> &activeKeep( void ) { return active().keep; }

}	// namespace gxfont

#if defined(_WIN32) && defined(GXFONTFILE_WITH_LOADER)

namespace gxfont
{

enum { FONT_FILE_MAX_BYTES = 64 * 1024 * 1024, FACE_MAX_UNITS = LF_FACESIZE - 1 };

/// UTF-8 to wide; text that is not UTF-8 (a path typed in the system code page) is read in that code page instead.
inline std::wstring widen( const std::string &text )
{
	if( text.empty() )
		return std::wstring();
	UINT codePage = CP_UTF8;
	int n = MultiByteToWideChar( codePage, MB_ERR_INVALID_CHARS, text.data(), (int)text.size(), nullptr, 0 );
	if( n <= 0 )
	{
		codePage = CP_ACP;
		n = MultiByteToWideChar( codePage, 0, text.data(), (int)text.size(), nullptr, 0 );
	}
	if( n <= 0 )
		return std::wstring();
	std::wstring wide( (size_t)n, L'\0' );
	MultiByteToWideChar( codePage, 0, text.data(), (int)text.size(), &wide[0], n );
	return wide;
}

inline bool readWhole( const std::wstring &path, size_t maxBytes, std::string &out, bool &tooBig )
{
	out.clear();
	tooBig = false;
	FILE *f = _wfopen( path.c_str(), L"rb" );
	if( f == nullptr )
		return false;
	char chunk[65536];
	size_t got;
	while( ( got = fread( chunk, 1, sizeof( chunk ), f ) ) > 0 )
	{
		if( out.size() + got > maxBytes )
		{
			tooBig = true;
			break;
		}
		out.append( chunk, got );
	}
	fclose( f );
	return !tooBig;
}

/// Reads <userDataDir>GXFont.ini and, when it names a usable font file, makes that face the game's font.
/// Prints one [GXFONT] line when the ini asks for a font; a missing ini or an empty FontFile is silent.
inline void loadUserFont( const char *userDataDir )
{
	Active &now = active();
	now.face.clear();
	now.keep.clear();
	if( userDataDir == nullptr )
		return;

	std::string iniText;
	bool tooBig = false;
	if( !readWhole( widen( std::string( userDataDir ) + "GXFont.ini" ), 64 * 1024, iniText, tooBig ) )
		return;
	const Settings settings = parseSettings( iniText );
	if( settings.fontFile.empty() )
		return;

	const char *refused = nullptr;
	std::string face = settings.face;
	const std::wstring widePath = widen( settings.fontFile );

	std::string bytes;
	if( widePath.empty() || !readWhole( widePath, FONT_FILE_MAX_BYTES, bytes, tooBig ) )
	{
		refused = tooBig ? "the file is larger than 64 MB" : "the file cannot be opened";
	}
	else
	{
		std::string fromFile;
		const NameResult result = familyName( (const unsigned char *)bytes.data(), bytes.size(), fromFile );
		if( result != NameResult::Ok && !( result == NameResult::NoFamilyName && !face.empty() ) )
			refused = reason( result );
		else if( face.empty() )
			face = fromFile;
	}

	std::wstring wideFace;
	if( refused == nullptr )
	{
		wideFace = widen( face );
		if( wideFace.empty() || wideFace.size() > (size_t)FACE_MAX_UNITS )
			refused = "the font's name is longer than 31 letters";
	}
	if( refused == nullptr && AddFontResourceExW( widePath.c_str(), FR_PRIVATE, nullptr ) <= 0 )
		refused = "the system could not load the font file";

	if( refused != nullptr )
	{
		fprintf( stderr, "[GXFONT] user font file=%s REFUSED: %s\n", settings.fontFile.c_str(), refused );
		return;
	}

	// GDI takes the face in the system code page; a name it cannot hold would silently pick another font.
	char ansiFace[LF_FACESIZE * 4] = {};
	BOOL lossy = FALSE;
	const int n = WideCharToMultiByte( CP_ACP, WC_NO_BEST_FIT_CHARS, wideFace.c_str(), -1, ansiFace, (int)sizeof( ansiFace ) - 1, nullptr, &lossy );
	if( n <= 0 || lossy || strlen( ansiFace ) > (size_t)FACE_MAX_UNITS )
	{
		RemoveFontResourceExW( widePath.c_str(), FR_PRIVATE, nullptr );
		fprintf( stderr, "[GXFONT] user font file=%s REFUSED: %s\n", settings.fontFile.c_str(),
			"the font's name has letters this system's language setting cannot show" );
		return;
	}

	now.face = ansiFace;
	now.keep = settings.keep;

	std::string keepList;
	for( const std::string &k : now.keep )
	{
		if( !keepList.empty() )
			keepList += "; ";
		keepList += k;
	}
	fprintf( stderr, "[GXFONT] user font face='%s' file=%s OK keep=%s\n", face.c_str(), settings.fontFile.c_str(), keepList.c_str() );
}

}	// namespace gxfont

#endif	// _WIN32 && GXFONTFILE_WITH_LOADER
