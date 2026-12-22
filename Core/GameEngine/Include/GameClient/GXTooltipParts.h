// Which part of a build tooltip each line is, and the coloured runs inside it. Pure text logic: no engine types, so it
// is tested on its own (ci/gxtooltipparts_test.cpp on the fork's main branch). GXTooltipDraw.h draws what this returns.
//
// The parts are recognised from the words and icon letters the Cameo Names add-on writes ("STRONG vs.", "HP 480",
// "Ground: Range 150", the Tactical look's Latin-1 icon letters). A text with none of them is returned as PART_PLAIN
// lines in TONE_STOCK, so every other tooltip keeps the stock look.
#pragma once

#include <string>
#include <vector>

namespace GXTooltipParts
{
	enum Part { PART_PLAIN, PART_ROLE, PART_DESCRIPTION, PART_STRONG, PART_WEAK, PART_BODY, PART_WEAPON, PART_EXTRA, PART_REQUIRES, PART_BLANK };
	enum Tone { TONE_STOCK, TONE_WHITE, TONE_GREY, TONE_GREEN, TONE_RED, TONE_GOLD, TONE_BLUE, TONE_PURPLE, TONE_ORANGE, TONE_BRIGHT_GREEN };

	struct Rgb { unsigned char r, g, b; };

	/// TONE_STOCK gives white; the drawer uses the window's own text colour for it.
	inline Rgb rgbOf( Tone tone )
	{
		static const Rgb table[] = {
			{ 255, 255, 255 },	// TONE_STOCK
			{ 255, 255, 255 },	// TONE_WHITE
			{ 176, 182, 192 },	// TONE_GREY
			{ 96, 224, 96 },	// TONE_GREEN
			{ 255, 96, 88 },	// TONE_RED
			{ 255, 208, 64 },	// TONE_GOLD
			{ 120, 200, 255 },	// TONE_BLUE
			{ 200, 160, 255 },	// TONE_PURPLE
			{ 255, 160, 48 },	// TONE_ORANGE
			{ 144, 255, 144 } };	// TONE_BRIGHT_GREEN
		const size_t count = sizeof( table ) / sizeof( table[0] );
		return table[(size_t)tone < count ? (size_t)tone : 0];
	}

	/// The mapped image for one of the Tactical look's icon letters, or nullptr.
	inline const char *pictureName( wchar_t iconLetter )
	{
		switch( iconLetter )
		{
			case 0x00A6: return "CCNEmoji_Strong";
			case 0x00A8: return "CCNEmoji_Weak";
			case 0x00AC: return "CCNEmoji_HP";
			case 0x00AF: return "CCNEmoji_Speed";
			case 0x00B4: return "CCNEmoji_Build";
			case 0x00B6: return "CCNEmoji_Range";
			case 0x00B8: return "CCNEmoji_Dmg";
			case 0x00DE: return "CCNEmoji_Research";
			case 0x00FE: return "CCNEmoji_Cooldown";
			case 0x00D0: return "CCNEmoji_Power";
			case 0x00A2: return "CCNEmoji_Seats";
			case 0x00A5: return "CCNEmoji_Garrison";
			case 0x00A7: return "CCNEmoji_Max";
			case 0x00AA: return "CCNEmoji_Affects";
			default: return nullptr;
		}
	}

	struct Run
	{
		std::wstring text;
		Tone tone;
		const char *picture;		// not nullptr: the run is one icon letter and this image stands for it
	};

	struct Line
	{
		Part part;
		Tone main;					// the line's own colour (a run may differ: label, upgraded number)
		std::vector<Run> runs;
		bool divider;				// a blank row drawn as a thin line
	};

	typedef bool (*HavePicture)( const char *name );

	namespace detail
	{
		inline bool isBlankChar( wchar_t c ) { return c == L' ' || c == L'\t' || c == L'\r'; }
		inline bool isDigit( wchar_t c ) { return c >= L'0' && c <= L'9'; }
		inline bool isArrow( wchar_t c ) { return c == 0x00BB || c == 0x00A4; }

		inline bool isBlank( const std::wstring &line )
		{
			for( size_t i = 0; i < line.size(); ++i )
			{
				if( !isBlankChar( line[i] ) )
					return false;
			}
			return true;
		}

		inline bool startsAt( const std::wstring &line, size_t at, const wchar_t *word )
		{
			size_t i = 0;
			for( ; word[i]; ++i )
			{
				if( at + i >= line.size() || line[at + i] != word[i] )
					return false;
			}
			return true;
		}

		inline bool has( const std::wstring &line, const wchar_t *word )
		{
			return line.find( word ) != std::wstring::npos;
		}

		inline bool hasAny( const std::wstring &line, const wchar_t *letters )
		{
			return line.find_first_of( letters ) != std::wstring::npos;
		}

		inline size_t firstInk( const std::wstring &line )
		{
			size_t i = 0;
			while( i < line.size() && isBlankChar( line[i] ) )
				++i;
			return i;
		}

		/// `word` as a number field: at the line's start or after a blank, and followed by a blank and a number.
		inline bool hasField( const std::wstring &line, const wchar_t *word )
		{
			size_t length = 0;
			while( word[length] )
				++length;
			for( size_t at = line.find( word ); at != std::wstring::npos; at = line.find( word, at + 1 ) )
			{
				if( at > 0 && !isBlankChar( line[at - 1] ) )
					continue;
				size_t next = at + length;
				if( next >= line.size() || line[next] != L' ' )
					continue;
				++next;
				if( next < line.size() && ( line[next] == L'-' || line[next] == L'+' ) )
					++next;
				if( next < line.size() && isDigit( line[next] ) )
					return true;
			}
			return false;
		}

		/// The length of a weapon line's label with its colon ("Ground:", "Air:", "Ground + Air:", "Inside:"), or 0.
		inline size_t weaponLabel( const std::wstring &line )
		{
			static const wchar_t *const labels[] = { L"Ground + Air:", L"Ground:", L"Air:", L"Inside:" };
			const size_t at = firstInk( line );
			for( size_t i = 0; i < sizeof( labels ) / sizeof( labels[0] ); ++i )
			{
				if( startsAt( line, at, labels[i] ) )
				{
					size_t length = 0;
					while( labels[i][length] )
						++length;
					return at + length;
				}
			}
			return 0;
		}

		/// The line's part by its own words; PART_PLAIN when it has none of them.
		inline Part partOf( const std::wstring &line )
		{
			if( isBlank( line ) )
				return PART_BLANK;
			if( has( line, L"STRONG vs" ) || has( line, L"Strong vs" ) || hasAny( line, L"\x00A6" ) )
				return PART_STRONG;
			if( has( line, L"WEAK vs" ) || has( line, L"Weak vs" ) || hasAny( line, L"\x00A8" ) )
				return PART_WEAK;
			const size_t ink = firstInk( line );
			if( hasAny( line, L"\x00B6\x00B8" ) || hasField( line, L"Range" ) || hasField( line, L"Dmg" ) || startsAt( line, ink, L"Inside:" ) )
				return PART_WEAPON;
			if( hasAny( line, L"\x00AC\x00AF\x00B4\x00D0" ) || hasField( line, L"HP" ) || hasField( line, L"Power" ) )
				return PART_BODY;
			if( hasAny( line, L"\x00DE\x00FE\x00A2\x00A5\x00A7\x00AA" ) || hasField( line, L"Cooldown" ) || hasField( line, L"Research" )
					|| startsAt( line, ink, L"Affects:" ) || hasField( line, L"Seats" ) || hasField( line, L"Garrison" ) || hasField( line, L"Max" ) )
				return PART_EXTRA;
			if( startsAt( line, ink, L"Requires" ) )
				return PART_REQUIRES;
			return PART_PLAIN;
		}

		inline Tone toneOf( Part part )
		{
			switch( part )
			{
				case PART_ROLE: return TONE_WHITE;
				case PART_DESCRIPTION: return TONE_GREY;
				case PART_STRONG: return TONE_GREEN;
				case PART_WEAK: return TONE_RED;
				case PART_BODY: return TONE_GOLD;
				case PART_WEAPON: return TONE_BLUE;
				case PART_EXTRA: return TONE_PURPLE;
				case PART_REQUIRES: return TONE_ORANGE;
				default: return TONE_STOCK;
			}
		}

		inline bool isOurs( Part part )
		{
			return part == PART_STRONG || part == PART_WEAK || part == PART_BODY || part == PART_WEAPON || part == PART_EXTRA;
		}

		inline void addRuns( Line &line, const std::wstring &raw, HavePicture havePicture )
		{
			// one tone per letter, then letters of one tone become a run
			std::vector<Tone> tones( raw.size(), line.main );
			if( line.part != PART_PLAIN )
			{
				if( line.part == PART_WEAPON )
				{
					const size_t label = weaponLabel( raw );
					for( size_t i = 0; i < label; ++i )
						tones[i] = TONE_WHITE;
				}
				for( size_t i = 0; i < raw.size(); ++i )
				{
					if( !isArrow( raw[i] ) )
						continue;
					size_t at = i + 1;
					while( at < raw.size() && raw[at] == L' ' )
						++at;
					size_t end = at;
					if( end < raw.size() && ( raw[end] == L'-' || raw[end] == L'+' ) )
						++end;
					if( end >= raw.size() || !isDigit( raw[end] ) )
						continue;
					while( end < raw.size() && ( isDigit( raw[end] ) || raw[end] == L'.' || raw[end] == L':' || raw[end] == L',' ) )
						++end;
					// a number never ends in punctuation ("100." at a sentence's end)
					while( end > at && !isDigit( raw[end - 1] ) )
						--end;
					for( size_t k = at; k < end; ++k )
						tones[k] = TONE_BRIGHT_GREEN;
				}
			}
			for( size_t i = 0; i < raw.size(); ++i )
			{
				const char *picture = line.part != PART_PLAIN ? pictureName( raw[i] ) : nullptr;
				if( picture && !( havePicture && havePicture( picture ) ) )
					picture = nullptr;
				if( picture )
				{
					Run run;
					run.text.assign( 1, raw[i] );
					run.tone = tones[i];
					run.picture = picture;
					line.runs.push_back( run );
					continue;
				}
				if( line.runs.empty() || line.runs.back().picture || line.runs.back().tone != tones[i] )
				{
					Run run;
					run.tone = tones[i];
					run.picture = nullptr;
					line.runs.push_back( run );
				}
				line.runs.back().text.push_back( raw[i] );
			}
		}
	}

	/// The tooltip text as lines (split at line breaks, a trailing break gives a last blank line) with their runs.
	/// `havePicture` says whether a mapped image exists; without it (or with nullptr) every icon letter stays text.
	inline std::vector<Line> parse( const std::wstring &text, HavePicture havePicture )
	{
		std::vector<Line> lines;
		if( text.empty() )
			return lines;
		std::vector<std::wstring> raws;
		size_t at = 0;
		for( ;; )
		{
			const size_t end = text.find( L'\n', at );
			std::wstring raw = text.substr( at, end == std::wstring::npos ? std::wstring::npos : end - at );
			while( !raw.empty() && raw.back() == L'\r' )
				raw.pop_back();
			raws.push_back( raw );
			if( end == std::wstring::npos )
				break;
			at = end + 1;
		}

		std::vector<Part> parts( raws.size() );
		bool anyOurs = false;
		for( size_t i = 0; i < raws.size(); ++i )
		{
			parts[i] = detail::partOf( raws[i] );
			anyOurs = anyOurs || detail::isOurs( parts[i] );
		}
		// Only a text with our lines gets a role and a description colour; any other text stays stock.
		// Plain text under the last of our lines is the engine's own: a requirement, "not enough money", "queue full".
		size_t firstOurs = raws.size();
		if( anyOurs )
		{
			size_t lastOurs = 0;
			for( size_t i = 0; i < raws.size(); ++i )
			{
				if( detail::isOurs( parts[i] ) )
					lastOurs = i;
			}
			bool first = true;
			for( size_t i = 0; i < raws.size(); ++i )
			{
				if( parts[i] == PART_BLANK )
					continue;
				if( parts[i] == PART_PLAIN )
					parts[i] = i > lastOurs ? PART_REQUIRES : ( first ? PART_ROLE : PART_DESCRIPTION );
				else if( firstOurs == raws.size() && parts[i] != PART_REQUIRES )
					firstOurs = i;
				first = false;
			}
		}
		// The divider: the blank row right above the first of our lines, when text stands above it.
		size_t divider = raws.size();
		if( firstOurs < raws.size() && firstOurs > 0 && parts[firstOurs - 1] == PART_BLANK )
		{
			for( size_t i = 0; i + 1 < firstOurs; ++i )
			{
				if( parts[i] != PART_BLANK )
				{
					divider = firstOurs - 1;
					break;
				}
			}
		}

		lines.reserve( raws.size() );
		for( size_t i = 0; i < raws.size(); ++i )
		{
			Line line;
			line.part = parts[i];
			line.main = detail::toneOf( parts[i] );
			line.divider = i == divider;
			if( parts[i] != PART_BLANK )
				detail::addRuns( line, raws[i], havePicture );
			lines.push_back( line );
		}
		return lines;
	}

	/// The line as one run in its own colour, icon letters as text: how a line that wraps is drawn.
	inline Line collapsed( const Line &line )
	{
		Line out;
		out.part = line.part;
		out.main = line.main;
		out.divider = line.divider;
		Run run;
		run.tone = line.main;
		run.picture = nullptr;
		for( size_t i = 0; i < line.runs.size(); ++i )
			run.text += line.runs[i].text;
		if( !run.text.empty() )
			out.runs.push_back( run );
		return out;
	}
}
