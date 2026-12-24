// GeneralsX @feature Button names drawn by the game: the parts with no engine in them.
//
// A mod may ship Data\GXButtonNames.txt, one tab-separated row per line:
//
//   B <CommandButton name> <short name> <kind> <air> <ground> <detect> <hide> <power>
//   T <ThingTemplate name> <short name> <kind> <air> <ground> <detect> <hide> <power>
//   U <Upgrade name>       <short name>
//
// and the player may keep <user data>\GXNames.ini (Names, Badges, NameSize, NameFont). This header reads both and
// holds the rule that fits a name into a button's width. It includes nothing of the engine, so tests/gx can compile
// it alone; GXButtonNames.h (W3DDevice) does the drawing.
//
// DIGEST: GameClient/ is not in simsourcedigest_watcher.cmake's path list, and nothing here is read by the simulation.

#pragma once

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace gxnames
{

struct Row
{
	std::string name;	///< empty: draw no name
	std::string kind;	///< kind icon, or empty
	std::string air, ground;	///< can-hit badge: "now", "later", "off" or empty
	std::string detect, hide;	///< stealth tiles, or empty
	bool power = false;	///< switches off when its player's power runs low
	int energy = 0;	///< the power it gives (+) or uses (-) once built; 0: none, the badge keeps its icon
};

typedef std::unordered_map<std::string, Row> Table;

struct List
{
	Table buttons, things, upgrades;	///< keys lowercased
	bool loaded = false;	///< a list file was found (an empty one counts)
};

struct Settings
{
	bool names = true;
	bool badges = true;
	int nameSize = 100;	///< percent, 60..160
	std::string nameFont;	///< face name; empty: the default face
};

struct Fit
{
	int points = 0;
	std::vector<std::string> lines;
};

inline std::string lowered( const std::string &s )
{
	std::string out( s );
	for( size_t i = 0; i < out.size(); ++i )
		out[i] = (char)tolower( (unsigned char)out[i] );
	return out;
}

inline std::string trimmed( const std::string &s )
{
	size_t a = 0, b = s.size();
	while( a < b && isspace( (unsigned char)s[a] ) )
		++a;
	while( b > a && isspace( (unsigned char)s[b - 1] ) )
		--b;
	return s.substr( a, b - a );
}

/// The text cut into lines, without the line ends and without a leading UTF-8 byte order mark.
inline std::vector<std::string> linesOf( const char *text, size_t size )
{
	std::vector<std::string> lines;
	if( text == nullptr )
		return lines;
	size_t at = 0;
	if( size >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF )
		at = 3;
	while( at < size )
	{
		size_t end = at;
		while( end < size && text[end] != '\n' && text[end] != '\r' && text[end] != '\0' )
			++end;
		lines.push_back( std::string( text + at, end - at ) );
		at = end;
		if( at < size && text[at] == '\r' )
			++at;
		if( at < size && text[at] == '\n' )
			++at;
		else if( at < size && text[at] == '\0' )
			break;
	}
	return lines;
}

inline List parseList( const char *text, size_t size )
{
	List list;
	list.loaded = text != nullptr;
	const std::vector<std::string> lines = linesOf( text, size );
	for( size_t n = 0; n < lines.size(); ++n )
	{
		const std::string &line = lines[n];
		if( line.empty() || line[0] == '#' )
			continue;
		std::vector<std::string> f;
		size_t at = 0;
		for( ;; )
		{
			const size_t tab = line.find( '\t', at );
			f.push_back( trimmed( line.substr( at, tab == std::string::npos ? std::string::npos : tab - at ) ) );
			if( tab == std::string::npos )
				break;
			at = tab + 1;
		}
		if( f.size() < 2 || f[0].size() != 1 || f[1].empty() )
			continue;
		Table *table = f[0][0] == 'B' ? &list.buttons : f[0][0] == 'T' ? &list.things : f[0][0] == 'U' ? &list.upgrades : nullptr;
		if( table == nullptr )
			continue;
		f.resize( 10 );
		Row row;
		row.name = f[2];
		row.kind = lowered( f[3] );
		row.air = lowered( f[4] );
		row.ground = lowered( f[5] );
		row.detect = lowered( f[6] );
		row.hide = lowered( f[7] );
		row.power = f[8] == "1";
		const long energy = strtol( f[9].c_str(), nullptr, 10 );	// "+5", "-4"; text that starts with no number is 0
		row.energy = energy > 9999 ? 9999 : energy < -9999 ? -9999 : (int)energy;
		( *table )[ lowered( f[1] ) ] = row;	// a later row of the same key wins
	}
	return list;
}

inline const Row *find( const Table &table, const char *key )
{
	if( key == nullptr || table.empty() )
		return nullptr;
	const Table::const_iterator it = table.find( lowered( key ) );
	return it != table.end() ? &it->second : nullptr;
}

inline bool isOff( const std::string &value )
{
	const std::string v = lowered( value );
	return v == "off" || v == "no" || v == "false" || v == "0";
}

/// `Key = value` lines; ';' and '#' start a comment; keys are case-blind; unknown keys are ignored.
inline Settings parseSettings( const char *text, size_t size )
{
	Settings s;
	const std::vector<std::string> lines = linesOf( text, size );
	for( size_t n = 0; n < lines.size(); ++n )
	{
		std::string line = lines[n];
		const size_t note = line.find_first_of( ";#" );
		if( note != std::string::npos )
			line.erase( note );
		const size_t eq = line.find( '=' );
		if( eq == std::string::npos )
			continue;
		const std::string key = lowered( trimmed( line.substr( 0, eq ) ) );
		const std::string value = trimmed( line.substr( eq + 1 ) );
		if( value.empty() )
			continue;
		if( key == "names" )
			s.names = !isOff( value );
		else if( key == "badges" )
			s.badges = !isOff( value );
		else if( key == "namesize" )
		{
			const int n100 = atoi( value.c_str() );
			if( n100 > 0 )
				s.nameSize = n100 < 60 ? 60 : n100 > 160 ? 160 : n100;
		}
		else if( key == "namefont" )
			s.nameFont = value;
	}
	return s;
}

/// The name on two lines of about the same length, cut between words; a single word stays one line.
inline std::vector<std::string> twoLines( const std::string &name )
{
	std::vector<std::string> words;
	size_t at = 0;
	while( at < name.size() )
	{
		while( at < name.size() && isspace( (unsigned char)name[at] ) )
			++at;
		size_t end = at;
		while( end < name.size() && !isspace( (unsigned char)name[end] ) )
			++end;
		if( end > at )
			words.push_back( name.substr( at, end - at ) );
		at = end;
	}
	std::vector<std::string> out;
	if( words.size() < 2 )
	{
		out.push_back( name );
		return out;
	}
	size_t best = 1;
	long bestGap = -1;
	for( size_t k = 1; k < words.size(); ++k )
	{
		long left = (long)k - 1, right = (long)( words.size() - k ) - 1;	// the joining spaces
		for( size_t i = 0; i < k; ++i )
			left += (long)words[i].size();
		for( size_t i = k; i < words.size(); ++i )
			right += (long)words[i].size();
		const long gap = left > right ? left - right : right - left;
		if( bestGap < 0 || gap < bestGap )	// the first smallest, as the builder's min() picks
		{
			bestGap = gap;
			best = k;
		}
	}
	std::string a, b;
	for( size_t i = 0; i < words.size(); ++i )
	{
		std::string &into = i < best ? a : b;
		if( !into.empty() )
			into += ' ';
		into += words[i];
	}
	out.push_back( a );
	out.push_back( b );
	return out;
}

/// One line at the largest size, fullPoints down to onePoints, at which it fits `width`; else two balanced lines at
/// the largest size, fullPoints down to minPoints, at which both fit; else two lines at minPoints. A name is easier
/// to read a little smaller on one line than wrapped. widthOf( line, points ) gives a line's width.
template <class Measure>
inline Fit fit( const std::string &name, int width, int fullPoints, int onePoints, int minPoints, Measure widthOf )
{
	Fit f;
	if( minPoints > fullPoints )
		minPoints = fullPoints;
	if( onePoints > fullPoints )
		onePoints = fullPoints;
	if( onePoints < minPoints )
		onePoints = minPoints;
	for( int points = fullPoints; points >= onePoints; --points )
	{
		if( widthOf( name, points ) <= width )
		{
			f.points = points;
			f.lines.push_back( name );
			return f;
		}
	}
	f.lines = twoLines( name );
	for( int points = fullPoints; points >= minPoints; --points )
	{
		bool all = true;
		for( size_t i = 0; i < f.lines.size(); ++i )
			all = all && widthOf( f.lines[i], points ) <= width;
		if( all )
		{
			f.points = points;
			return f;
		}
	}
	f.points = minPoints;
	return f;
}

// A General's Power with science levels shows one shortcut button whose picture and text are copied from the level
// the player owns (CommandButton::copyImagesFrom). The button's name does not change, so the level is noted here:
// shortcut button -> the level's button. Pointers only; ControlBar::reset forgets them.
inline std::unordered_map<const void *, const void *> &levelTable()
{
	static std::unordered_map<const void *, const void *> s_levels;
	return s_levels;
}

inline void noteLevelButton( const void *shortcut, const void *level )
{
	if( shortcut != nullptr && level != nullptr )
		levelTable()[ shortcut ] = level;
}

inline const void *levelButtonOf( const void *shortcut )
{
	const std::unordered_map<const void *, const void *>::const_iterator it = levelTable().find( shortcut );
	return it != levelTable().end() ? it->second : nullptr;
}

/// Counts the control bar's resets (a new match, a loaded save). The drawing side keeps the list, the settings and
/// the badge pictures until this moves, then reads them again: another mod's list, a changed GXNames.ini.
inline unsigned &generation()
{
	static unsigned s_generation = 1;
	return s_generation;
}

inline void forgetLevels()
{
	levelTable().clear();
	++generation();
}

}	// namespace gxnames
