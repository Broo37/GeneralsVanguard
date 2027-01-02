// GXPackCard.h
// GeneralsX: the card of a pack, GXPack.ini in the folder given with -pack. A pack is a mod folder that also says who it is and
// what it wants from the game under it.
//
//     ; a comment
//     Name = My Pack
//     Version = 1.0
//     CommunityPatch = No     ; the overlay folder's community patch archive is not mounted under this pack
//
// One "Key = Value" a line, keys in any case, unknown keys and lines without '=' ignored.
// Only the standard library here, nothing of the engine: tests/gx/pack_card_test.cpp. Read by CommandLine::parseCommandLineForPack.

#pragma once

#include <cstddef>
#include <string>

namespace GXPackCard
{

enum { MAX_FILE_BYTES = 64 * 1024 };

struct Card
{
	std::string name;							///< shown to the player
	std::string version;
	bool communityPatch = true;		///< mount the community patch archive under this pack
};

/// What this start was given. Without -pack it stays as it is made here, and the game is the game without packs.
struct Started
{
	bool folderGiven = false;			///< -pack named a folder that exists; it is the mod folder
	bool hasCard = false;					///< ...and a GXPack.ini was read from it
	Card card;
};

inline Started &started()
{
	static Started s;
	return s;
}

inline std::string trimmed( const std::string &text )
{
	const char *const blanks = " \t\r\n";
	const std::string::size_type first = text.find_first_not_of( blanks );
	if( first == std::string::npos )
		return std::string();
	return text.substr( first, text.find_last_not_of( blanks ) - first + 1 );
}

inline std::string lowered( std::string text )
{
	for( char &c : text )
	{
		if( c >= 'A' && c <= 'Z' )
			c = static_cast<char>( c - 'A' + 'a' );
	}
	return text;
}

/// The card in a file's text. Never fails: what is missing or not understood keeps its default. A key given twice: the last one.
inline Card parse( const std::string &text )
{
	Card card;
	std::string::size_type at = text.compare( 0, 3, "\xEF\xBB\xBF" ) == 0 ? 3 : 0;		// Notepad's UTF-8 mark
	while( at < text.size() )
	{
		std::string::size_type end = text.find( '\n', at );
		if( end == std::string::npos )
			end = text.size();
		std::string line = text.substr( at, end - at );
		at = end + 1;

		line = line.substr( 0, line.find( ';' ) );
		const std::string::size_type equals = line.find( '=' );
		if( equals == std::string::npos )
			continue;

		const std::string key = lowered( trimmed( line.substr( 0, equals ) ) );
		const std::string value = trimmed( line.substr( equals + 1 ) );
		if( key == "name" )
			card.name = value;
		else if( key == "version" )
			card.version = value;
		else if( key == "communitypatch" )
		{
			const std::string answer = lowered( value );
			if( answer == "yes" )
				card.communityPatch = true;
			else if( answer == "no" )
				card.communityPatch = false;
		}
	}
	return card;
}

/// "<Name> <Version>", or the name alone; empty for a card without a name.
inline std::string title( const Card &card )
{
	if( card.name.empty() || card.version.empty() )
		return card.name;
	return card.name + " " + card.version;
}

}  // namespace GXPackCard
