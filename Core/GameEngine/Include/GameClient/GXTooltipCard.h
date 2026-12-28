// The numbers of a build tooltip, read from the lines the Cameo Names add-on writes ("HP 1100 . Speed 20 . Build 20s",
// "Ground: Range 175 . Dmg 80 [40/s]"), and the text that is left for the card's lower part. Pure text logic: no engine
// types, so it is tested on its own (ci/gxtooltipcard_test.cpp on the fork's main branch). GXTooltipDraw.h draws the
// card: a bar per number, GND / AIR badges, then the rest of the text.
#pragma once

#include <string>
#include <vector>

#include "GameClient/GXTooltipParts.h"

namespace GXTooltipCard
{
	enum Stat { STAT_HP, STAT_ATTACK, STAT_RANGE, STAT_SPEED, STAT_COUNT };

	struct Stats
	{
		bool has[STAT_COUNT];
		double value[STAT_COUNT];	// STAT_ATTACK is damage per second
		bool ground, air;			// what its weapons can hit, from the weapon lines' labels
		bool labelled;				// a weapon line had a Ground / Air label: the badges can be shown

		Stats() : ground( false ), air( false ), labelled( false )
		{
			for( int i = 0; i < STAT_COUNT; ++i )
			{
				has[i] = false;
				value[i] = 0.0;
			}
		}

		/// A unit or building with its own numbers line: only such a tooltip is drawn as a card.
		bool card() const { return has[STAT_HP]; }
	};

	namespace detail
	{
		using GXTooltipParts::detail::isBlankChar;
		using GXTooltipParts::detail::isDigit;

		/// The number that starts at `at` ("1100", "37.5"); false when there is none. `at` moves past it.
		inline bool readNumber( const std::wstring &line, size_t &at, double &out )
		{
			size_t i = at;
			if( i >= line.size() || !isDigit( line[i] ) )
				return false;
			double v = 0.0;
			while( i < line.size() && isDigit( line[i] ) )
				v = v * 10.0 + (double)( line[i++] - L'0' );
			if( i + 1 < line.size() && line[i] == L'.' && isDigit( line[i + 1] ) )
			{
				++i;
				double place = 0.1;
				while( i < line.size() && isDigit( line[i] ) )
				{
					v += place * (double)( line[i++] - L'0' );
					place *= 0.1;
				}
			}
			out = v;
			at = i;
			return true;
		}

		/// The first number of the field `word` ("HP 1100": 1100; an upgraded "175 > 200" gives the 175).
		inline bool field( const std::wstring &line, const wchar_t *word, double &out )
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
				if( readNumber( line, next, out ) )
					return true;
			}
			return false;
		}

		/// Damage per second of one weapon line: every "[n/s]" in it, times the "xN" that follows one.
		inline bool perSecond( const std::wstring &line, double &out )
		{
			bool any = false;
			double sum = 0.0;
			for( size_t at = line.find( L'[' ); at != std::wstring::npos; at = line.find( L'[', at + 1 ) )
			{
				size_t i = at + 1;
				double v = 0.0;
				if( !readNumber( line, i, v ) || i + 2 >= line.size() || line[i] != L'/' || line[i + 1] != L's' || line[i + 2] != L']' )
					continue;
				i += 3;
				while( i < line.size() && line[i] == L' ' )
					++i;
				double times = 1.0;
				if( i < line.size() && ( line[i] == 0x00D7 || line[i] == L'x' ) )
				{
					size_t n = i + 1;
					double t = 0.0;
					if( readNumber( line, n, t ) && t > 0.0 )
						times = t;
				}
				sum += v * times;
				any = true;
			}
			if( any )
				out = sum;
			return any;
		}

		enum Label { LABEL_NONE, LABEL_GROUND, LABEL_AIR, LABEL_BOTH, LABEL_INSIDE };

		inline Label labelOf( const std::wstring &line )
		{
			using GXTooltipParts::detail::startsAt;
			const size_t at = GXTooltipParts::detail::firstInk( line );
			if( startsAt( line, at, L"Ground + Air:" ) )
				return LABEL_BOTH;
			if( startsAt( line, at, L"Ground:" ) )
				return LABEL_GROUND;
			if( startsAt( line, at, L"Air:" ) )
				return LABEL_AIR;
			if( startsAt( line, at, L"Inside:" ) )
				return LABEL_INSIDE;
			return LABEL_NONE;
		}

		inline std::vector<std::wstring> split( const std::wstring &text )
		{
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
			return raws;
		}

		/// A weapon line: one with a range or a damage, or a label alone above a weapon list ("Ground:").
		inline bool isWeapon( const std::wstring &line )
		{
			const GXTooltipParts::Part part = GXTooltipParts::detail::partOf( line );
			return part == GXTooltipParts::PART_WEAPON || ( part == GXTooltipParts::PART_PLAIN && labelOf( line ) != LABEL_NONE );
		}

		inline bool isArrowIn( const std::wstring &line )
		{
			return line.find_first_of( L"\x00BB\x00A4" ) != std::wstring::npos;
		}
	}

	/// The numbers of one tooltip text. Riders' weapons ("Inside:") are not the unit's own and are left out.
	inline Stats statsOf( const std::wstring &text )
	{
		Stats s;
		const std::vector<std::wstring> raws = detail::split( text );
		detail::Label label = detail::LABEL_NONE;
		for( size_t i = 0; i < raws.size(); ++i )
		{
			const std::wstring &raw = raws[i];
			const GXTooltipParts::Part part = GXTooltipParts::detail::partOf( raw );
			if( part == GXTooltipParts::PART_BODY )
			{
				double v = 0.0;
				if( !s.has[STAT_HP] && detail::field( raw, L"HP", v ) )
				{
					s.has[STAT_HP] = true;
					s.value[STAT_HP] = v;
				}
				if( !s.has[STAT_SPEED] && detail::field( raw, L"Speed", v ) )
				{
					s.has[STAT_SPEED] = true;
					s.value[STAT_SPEED] = v;
				}
				continue;
			}
			if( !detail::isWeapon( raw ) )
			{
				label = detail::LABEL_NONE;
				continue;
			}
			const detail::Label own = detail::labelOf( raw );
			if( own != detail::LABEL_NONE )
				label = own;		// a line without a label continues the one above it
			if( label == detail::LABEL_INSIDE )
				continue;
			if( label == detail::LABEL_GROUND || label == detail::LABEL_BOTH )
				s.ground = s.labelled = true;
			if( label == detail::LABEL_AIR || label == detail::LABEL_BOTH )
				s.air = s.labelled = true;
			double v = 0.0;
			if( detail::field( raw, L"Range", v ) && ( !s.has[STAT_RANGE] || v > s.value[STAT_RANGE] ) )
			{
				s.has[STAT_RANGE] = true;
				s.value[STAT_RANGE] = v;
			}
			if( detail::perSecond( raw, v ) && ( !s.has[STAT_ATTACK] || v > s.value[STAT_ATTACK] ) )
			{
				s.has[STAT_ATTACK] = true;
				s.value[STAT_ATTACK] = v;
			}
		}
		return s;
	}

	/// The best of each number over several tooltips, and how many of them have it (a crown needs two).
	struct Best
	{
		double value[STAT_COUNT];
		int count[STAT_COUNT];

		Best()
		{
			for( int i = 0; i < STAT_COUNT; ++i )
			{
				value[i] = 0.0;
				count[i] = 0;
			}
		}

		void add( const Stats &s )
		{
			for( int i = 0; i < STAT_COUNT; ++i )
			{
				if( !s.has[i] )
					continue;
				++count[i];
				if( s.value[i] > value[i] )
					value[i] = s.value[i];
			}
		}

		/// How much of the bar is filled, 0..1: against the best of the menu, a lone number fills it.
		double share( const Stats &s, int stat ) const
		{
			if( !s.has[stat] )
				return 0.0;
			const double top = value[stat] > s.value[stat] ? value[stat] : s.value[stat];
			if( top <= 0.0 )
				return 0.0;
			const double part = s.value[stat] / top;
			return part < 0.02 ? 0.02 : part;
		}

		bool crown( const Stats &s, int stat ) const
		{
			return s.has[stat] && count[stat] >= 2 && s.value[stat] > 0.0 && s.value[stat] >= value[stat];
		}
	};

	/// A number as the card writes it: "1100", "37.5" (one decimal, only when it has one).
	inline std::wstring numberText( double v )
	{
		long long tenths = (long long)( v * 10.0 + 0.5 );
		std::wstring out = std::to_wstring( tenths / 10 );
		if( tenths % 10 )
		{
			out.push_back( L'.' );
			out.push_back( (wchar_t)( L'0' + tenths % 10 ) );
		}
		return out;
	}

	/// The text under the bars: the tooltip without what the card already shows. The numbers line goes unless it has
	/// more than HP, Speed and Build (a Power figure stays). A weapon line goes when the bars and badges say all of it:
	/// it stays with an upgraded number, several weapons ("+"), riders ("Inside:"), or when ground and air have a line
	/// each (two ranges). "STRONG vs." and "WEAK vs." lose their words for the icon letter, which is drawn as a picture.
	inline std::wstring lowerText( const std::wstring &text )
	{
		using namespace GXTooltipParts;
		const std::vector<std::wstring> raws = detail::split( text );
		int labelledLines = 0;
		for( size_t i = 0; i < raws.size(); ++i )
		{
			const detail::Label l = detail::labelOf( raws[i] );
			if( detail::isWeapon( raws[i] ) && ( l == detail::LABEL_GROUND || l == detail::LABEL_AIR || l == detail::LABEL_BOTH ) )
				++labelledLines;
		}
		std::vector<std::wstring> kept;
		bool keepFollowing = false;		// the weapon line above was kept, so its unlabelled next rows are too
		for( size_t i = 0; i < raws.size(); ++i )
		{
			std::wstring raw = raws[i];
			const Part part = GXTooltipParts::detail::partOf( raw );
			if( part == PART_BODY )
			{
				keepFollowing = false;
				if( !GXTooltipParts::detail::hasField( raw, L"Power" ) )
					continue;
			}
			else if( detail::isWeapon( raw ) )
			{
				const detail::Label l = detail::labelOf( raw );
				bool keep;
				if( l == detail::LABEL_NONE )
					keep = keepFollowing || detail::isArrowIn( raw ) || raw.find( L" + " ) != std::wstring::npos;
				else
				{
					bool more = false;		// rows under it without a label: a weapon list
					for( size_t k = i + 1; k < raws.size() && detail::isWeapon( raws[k] )
							&& detail::labelOf( raws[k] ) == detail::LABEL_NONE; ++k )
						more = true;
					keep = l == detail::LABEL_INSIDE || labelledLines > 1 || more || detail::isArrowIn( raw )
							|| raw.find( L" + ", GXTooltipParts::detail::weaponLabel( raw ) ) != std::wstring::npos;
				}
				keepFollowing = keep;
				if( !keep )
					continue;
			}
			else
			{
				keepFollowing = false;
				if( part == PART_STRONG || part == PART_WEAK )
				{
					static const wchar_t *const words[] = { L"STRONG vs.", L"Strong vs.", L"WEAK vs.", L"Weak vs." };
					for( size_t w = 0; w < 4; ++w )
					{
						const size_t at = raw.find( words[w] );
						if( at == std::wstring::npos )
							continue;
						size_t end = at;
						while( words[w][end - at] )
							++end;
						while( end < raw.size() && raw[end] == L' ' )
							++end;
						raw = std::wstring( 1, part == PART_STRONG ? (wchar_t)0x00A6 : (wchar_t)0x00A8 ) + L" " + raw.substr( end );
						break;
					}
				}
			}
			kept.push_back( raw );
		}
		// no blank rows at the start or the end, and never two in a row
		std::wstring out;
		bool lastBlank = true;
		for( size_t i = 0; i < kept.size(); ++i )
		{
			const bool blank = GXTooltipParts::detail::isBlank( kept[i] );
			if( blank && lastBlank )
				continue;
			if( !out.empty() )
				out.push_back( L'\n' );
			out += kept[i];
			lastBlank = blank;
		}
		while( !out.empty() && ( out.back() == L'\n' || out.back() == L' ' ) )
			out.pop_back();
		return out;
	}

	/// The sizes of the card ("TooltipCardSize" in GXHud.ini). 0 is the first card, the largest; each next one is smaller.
	enum { SIZE_LARGE, SIZE_TIGHT, SIZE_COMPACT, SIZE_SMALL, SIZE_COUNT, SIZE_USUAL = SIZE_COMPACT };

	struct Size
	{
		int widthPct;		// of the tooltip box's own width
		int fontPct;		// of the tooltip's own letters
		int headerPct;		// the header's height, of one text row
		int rowPct;			// a bar's row
		int padDivisor;		// the gaps: one text row divided by this
		int headRows;		// the side of the girl's picture, in text rows
		bool pairs;			// two bars side by side
		bool badgesInHeader;	// GND / AIR stand in the header, not on a row of their own
		bool joined;		// the description runs on as one paragraph, without blank rows
	};

	inline Size sizeOf( int size )
	{
		static const Size sizes[SIZE_COUNT] = {
			{ 100, 100, 200, 150, 3, 4, false, false, false },
			{ 100, 100, 150, 115, 4, 3, false, true, true },
			{ 80, 100, 150, 115, 4, 3, true, true, true },
			{ 66, 82, 150, 115, 4, 3, true, true, true },
		};
		return sizes[size < 0 || size >= SIZE_COUNT ? (int)SIZE_USUAL : size];
	}

	/// lowerText() for the smaller cards: rows of plain words that follow each other become one paragraph, and the blank
	/// rows go. Our own rows (strong, weak, weapons, numbers) keep a row each.
	inline std::wstring joinedText( const std::wstring &lower )
	{
		const std::vector<std::wstring> raws = detail::split( lower );
		std::wstring out;
		bool lastPlain = false;
		for( size_t i = 0; i < raws.size(); ++i )
		{
			const GXTooltipParts::Part part = GXTooltipParts::detail::partOf( raws[i] );
			if( part == GXTooltipParts::PART_BLANK )
			{
				lastPlain = false;
				continue;
			}
			const bool plain = part == GXTooltipParts::PART_PLAIN && !detail::isWeapon( raws[i] );
			size_t from = 0;
			if( plain && lastPlain )
			{
				from = GXTooltipParts::detail::firstInk( raws[i] );
				out.push_back( L' ' );
			}
			else if( !out.empty() )
				out.push_back( L'\n' );
			out += raws[i].substr( from < raws[i].size() ? from : 0 );
			while( !out.empty() && out.back() == L' ' )
				out.pop_back();
			lastPlain = plain;
		}
		return out;
	}
}
