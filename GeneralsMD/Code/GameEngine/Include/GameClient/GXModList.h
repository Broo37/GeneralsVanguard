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

// GeneralsX: The rows of the main menu's MODS list (GXModsPanel): what this start mounted, in groups. No window and no
// engine type here, so the rules can be compiled and tested alone.
//
// The rows are built from the MOUNTED archives, never from a file's say-so. A mod folder may carry "gxmodlist.txt", which
// only gives its archives readable names:
//
//     ; a comment
//     <archive file name> | <group> | <display name>
//     <archive file name> | <group> | <display name> | <a note: what it changes>
//
// Lines sharing a group and a display name fold into one row that counts its archives and keeps the first note given. A line whose archive is not mounted
// is ignored; a mounted mod archive without a line is listed by its file name under "Other". The file is somebody's text:
// at most MAX_FILE_BYTES of it are read, MAX_LINES lines kept, each field cut to MAX_FIELD characters, and a byte that is
// not printable ASCII is shown as '?'.

#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace GXModList
{
	enum { MAX_FILE_BYTES = 64 * 1024, MAX_LINES = 256, MAX_FIELD = 96 };

	/// An archive the game mounted: its path as the file system keyed it, and whether it is one of Generals Vanguard's own.
	struct Mounted { std::string path; bool overlay; };
	/// One line of gxmodlist.txt.
	struct NameLine { std::string archive, group, name, note; };
	/// One row of the list; `archives` is how many mounted archives it stands for (0 for a heading-only row), `note` a
	/// line on what it changes (may be empty).
	struct Row { std::string group, name, note; int archives; };

	inline const char *groupMod( void ) { return "Mod"; }
	inline const char *groupOther( void ) { return "Other"; }
	inline const char *groupVanguard( void ) { return "Vanguard"; }
	inline const char *groupGame( void ) { return "Game"; }

	inline char lowerAscii( char c )
	{
		return ( c >= 'A' && c <= 'Z' ) ? (char)( c - 'A' + 'a' ) : c;
	}

	/// A path for comparing: lower case, '\' for '/', no separator at the end.
	inline std::string canonPath( const std::string &path )
	{
		std::string out;
		out.reserve( path.size() );
		for( size_t i = 0; i < path.size(); ++i )
			out.push_back( path[i] == '/' ? '\\' : lowerAscii( path[i] ) );
		while( !out.empty() && out.back() == '\\' )
			out.pop_back();
		return out;
	}

	/// The file name of a path, as written.
	inline std::string leaf( const std::string &path )
	{
		const std::string::size_type slash = path.find_last_of( "\\/" );
		return slash == std::string::npos ? path : path.substr( slash + 1 );
	}

	/// Text fit to show: no blanks at the ends, '?' for a byte that is not printable ASCII, at most MAX_FIELD characters.
	inline std::string cleanField( const char *begin, const char *end )
	{
		while( begin < end && ( *begin == ' ' || *begin == '\t' ) )
			++begin;
		while( end > begin && ( end[-1] == ' ' || end[-1] == '\t' ) )
			--end;
		std::string out;
		for( const char *p = begin; p < end && out.size() < (size_t)MAX_FIELD; ++p )
		{
			const unsigned char c = (unsigned char)*p;
			out.push_back( ( c >= 0x20 && c <= 0x7E ) ? (char)c : '?' );
		}
		return out;
	}

	inline std::string cleanField( const std::string &text )
	{
		return cleanField( text.data(), text.data() + text.size() );
	}

	/// The name lines of a gxmodlist.txt. Never fails: a line that is not "a | b | c" or "a | b | c | note" with the first
	/// three fields non-empty is skipped.
	inline std::vector<NameLine> parseNames( const char *text, size_t length )
	{
		std::vector<NameLine> out;
		if( text == nullptr )
			return out;
		const bool cut = length > (size_t)MAX_FILE_BYTES;
		if( cut )
			length = (size_t)MAX_FILE_BYTES;
		const char *p = text;
		const char *const end = text + length;
		if( length >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF )
			p += 3;
		while( p < end && out.size() < (size_t)MAX_LINES )
		{
			const char *lineEnd = p;
			while( lineEnd < end && *lineEnd != '\n' )
				++lineEnd;
			if( cut && lineEnd == end )
				break;		// the cap fell inside this line: half a line is not a line
			const char *stop = lineEnd;
			if( stop > p && stop[-1] == '\r' )
				--stop;
			const char *first = p;
			while( first < stop && ( *first == ' ' || *first == '\t' ) )
				++first;
			if( first < stop && *first != ';' )
			{
				// Three fields, or four with the note; anything else is not a name line.
				const char *from[5] = {};
				const char *to[5] = {};
				int fields = 0;
				const char *q = first;
				for( ;; )
				{
					const char *bar = q;
					while( bar < stop && *bar != '|' )
						++bar;
					if( fields < 5 )
					{
						from[fields] = q;
						to[fields] = bar;
					}
					++fields;
					if( bar == stop )
						break;
					q = bar + 1;
				}
				if( fields == 3 || fields == 4 )
				{
					NameLine line;
					line.archive = cleanField( from[0], to[0] );
					line.group = cleanField( from[1], to[1] );
					line.name = cleanField( from[2], to[2] );
					if( fields == 4 )
						line.note = cleanField( from[3], to[3] );
					if( !line.archive.empty() && !line.group.empty() && !line.name.empty() )
						out.push_back( line );
				}
			}
			p = lineEnd < end ? lineEnd + 1 : end;
		}
		return out;
	}

	/// What one of Generals Vanguard's own patch archives changes, by its file name; empty for a name not known here.
	inline const char *overlayNote( const std::string &archiveLeaf )
	{
		static const char *const known[][2] = {
			{ "500_900_communitypatch_coreini.big", "Community patch: game rules and balance" },
			{ "!!gxcameohd.big", "HD button pictures" },
			{ "!!gxemblemhd.big", "HD emblems" },
			{ "!!gxmodelshd.big", "HD 3D models" },
			{ "!!gxpropshd.big", "HD props" },
			{ "!gxui.big", "Generals Vanguard's interface" },
			{ "!gxuihd.big", "Generals Vanguard's interface, HD" },
			{ "!gxuiside.big", "Generals Vanguard's interface, side bar" },
			{ "340_controlbarprozh.big", "Control Bar Pro: the bottom bar" },
			{ "340_controlbarpro1440zh.big", "Control Bar Pro: the bottom bar at 1440p" },
			{ "340_controlbarpro-fix1440zh.big", "Control Bar Pro: 1440p fix" },
			{ "!hotkeysleikezezh.big", "Leikeze hotkeys" },
			{ "!hotkeysleikezeindicatorszh.big", "Leikeze hotkeys: the letters on the buttons" } };
		const std::string name = canonPath( archiveLeaf );
		for( size_t i = 0; i < sizeof( known ) / sizeof( known[0] ); ++i )
		{
			if( name == known[i][0] )
				return known[i][1];
		}
		return "";
	}

	/// Is `canonFile` inside the folder `canonDir` (both from canonPath)?
	inline bool isUnder( const std::string &canonFile, const std::string &canonDir )
	{
		return !canonDir.empty() && canonFile.size() > canonDir.size() + 1
			&& canonFile.compare( 0, canonDir.size(), canonDir ) == 0 && canonFile[canonDir.size()] == '\\';
	}

	inline bool lessNoCase( const std::string &a, const std::string &b )
	{
		const std::string la = canonPath( a ), lb = canonPath( b );
		return la != lb ? la < lb : a < b;
	}

	/// The list. `modDir` is the -mod folder, `modBig` a single -mod archive, `modName` the mod's name to show; all three
	/// empty for a game started without a mod. Order: the "Mod" group, the names file's other groups as they first appear,
	/// then "Other", "Vanguard" (Generals Vanguard's own patch archives) and one "Game" row for the rest.
	inline std::vector<Row> build( const std::vector<Mounted> &mounted, const std::string &modDir, const std::string &modBig,
		const std::string &modName, const std::vector<NameLine> &names )
	{
		const std::string dir = canonPath( modDir ), big = canonPath( modBig );
		const bool hasMod = !dir.empty() || !big.empty();

		std::vector<std::string> modLeaves, overlayLeaves;
		int game = 0;
		for( size_t i = 0; i < mounted.size(); ++i )
		{
			const std::string file = canonPath( mounted[i].path );
			if( hasMod && ( isUnder( file, dir ) || ( !big.empty() && file == big ) ) )
				modLeaves.push_back( leaf( mounted[i].path ) );
			else if( mounted[i].overlay )
				overlayLeaves.push_back( leaf( mounted[i].path ) );
			else
				++game;
		}
		std::sort( modLeaves.begin(), modLeaves.end(), lessNoCase );
		std::sort( overlayLeaves.begin(), overlayLeaves.end(), lessNoCase );

		std::vector<std::string> groups;		// in the order they are shown
		std::vector<Row> rows;							// in the order they were made
		groups.push_back( groupMod() );

		// Named rows, in the names file's order. An archive is counted once, by its first line.
		std::vector<bool> named( modLeaves.size(), false );
		for( size_t n = 0; n < names.size(); ++n )
		{
			const std::string want = canonPath( names[n].archive );
			size_t hit = modLeaves.size();
			for( size_t i = 0; i < modLeaves.size(); ++i )
			{
				if( !named[i] && canonPath( modLeaves[i] ) == want )
				{
					hit = i;
					break;
				}
			}
			if( hit == modLeaves.size() )
				continue;		// not mounted, or already counted
			named[hit] = true;
			size_t r = 0;
			while( r < rows.size() && !( rows[r].group == names[n].group && rows[r].name == names[n].name ) )
				++r;
			if( r == rows.size() )
			{
				Row row;
				row.group = names[n].group;
				row.name = names[n].name;
				row.archives = 0;
				rows.push_back( row );
				if( std::find( groups.begin(), groups.end(), row.group ) == groups.end() )
					groups.push_back( row.group );
			}
			++rows[r].archives;
			if( rows[r].note.empty() )
				rows[r].note = names[n].note;
		}

		// The mod's heading row, when no line gave it one.
		bool modRow = false;
		for( size_t r = 0; r < rows.size(); ++r )
			modRow = modRow || rows[r].group == groupMod();
		if( !modRow )
		{
			Row row;
			row.group = groupMod();
			row.name = hasMod ? cleanField( modName ) : std::string( "none" );
			if( row.name.empty() )
				row.name = "(no name)";
			row.archives = 0;
			rows.insert( rows.begin(), row );
		}

		const char *const tail[3] = { groupOther(), groupVanguard(), groupGame() };
		for( int t = 0; t < 3; ++t )
		{
			if( std::find( groups.begin(), groups.end(), std::string( tail[t] ) ) == groups.end() )
				groups.push_back( tail[t] );
		}
		for( size_t i = 0; i < modLeaves.size(); ++i )
		{
			if( !named[i] )
			{
				Row row;
				row.group = groupOther();
				row.name = cleanField( modLeaves[i] );
				row.archives = 1;
				rows.push_back( row );
			}
		}
		for( size_t i = 0; i < overlayLeaves.size(); ++i )
		{
			Row row;
			row.group = groupVanguard();
			row.name = cleanField( overlayLeaves[i] );
			row.note = overlayNote( overlayLeaves[i] );
			row.archives = 1;
			rows.push_back( row );
		}
		if( game > 0 )
		{
			Row row;
			row.group = groupGame();
			row.name = "Zero Hour's own files";
			row.archives = game;
			rows.push_back( row );
		}

		std::vector<Row> out;
		out.reserve( rows.size() );
		for( size_t g = 0; g < groups.size(); ++g )
		{
			for( size_t r = 0; r < rows.size(); ++r )
			{
				if( rows[r].group == groups[g] )
					out.push_back( rows[r] );
			}
		}
		return out;
	}
}
