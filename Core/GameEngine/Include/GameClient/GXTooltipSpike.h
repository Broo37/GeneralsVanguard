// THROWAWAY TEST (tooltip-spike): draws the build tooltip's description line by line, each line in a colour picked from
// what it holds, with a small colour picture where the Cameo Names Tactical look puts an icon letter. Not for merging.
// Header-only and included by ControlBarPopupDescription.cpp alone, so no CMake file changes.
#pragma once

#include <string>
#include <vector>

#include "GameClient/Color.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/Image.h"

namespace GXTooltipSpike
{
	struct Icon { Int chars; const Image *image; };		// `chars`: how many letters of the line sit left of the picture
	struct Line { DisplayString *text; Color color; Int height; std::vector<Icon> icons; };
	struct Cache
	{
		UnicodeString source;
		GameFont *font = nullptr;
		Int wrap = 0;
		Int lineHeight = 0;
		Int pictureSize = 0;
		Int pictureSpace = 0;		// width of the blanks a picture stands on
		Int single = 0;				// height of a lone one-row string
		std::vector<Line> lines;
	};

	inline Cache &cache()
	{
		static Cache c;
		return c;
	}

	inline void release()
	{
		Cache &c = cache();
		for( size_t i = 0; i < c.lines.size(); ++i )
		{
			if( c.lines[i].text && TheDisplayStringManager )
				TheDisplayStringManager->freeDisplayString( c.lines[i].text );
		}
		c.lines.clear();
		c.source.clear();
		c.font = nullptr;
	}

	/// The picture for one of the Tactical look's icon letters, or nullptr.
	inline const Image *pictureFor( WideChar ch )
	{
		static const struct { WideChar ch; const char *name; } known[] = {
			{ 0x00A6, "CCNEmoji_Strong" }, { 0x00A8, "CCNEmoji_Weak" }, { 0x00AC, "CCNEmoji_HP" },
			{ 0x00AF, "CCNEmoji_Speed" }, { 0x00B4, "CCNEmoji_Build" }, { 0x00B6, "CCNEmoji_Range" },
			{ 0x00B8, "CCNEmoji_Dmg" }, { 0x00DE, "CCNEmoji_Research" }, { 0x00FE, "CCNEmoji_Cooldown" },
			{ 0x00D0, "CCNEmoji_Power" }, { 0x00A2, "CCNEmoji_Seats" }, { 0x00A5, "CCNEmoji_Garrison" },
			{ 0x00A7, "CCNEmoji_Max" }, { 0x00AA, "CCNEmoji_Affects" } };
		if( !TheMappedImageCollection )
			return nullptr;
		for( size_t i = 0; i < sizeof( known ) / sizeof( known[0] ); ++i )
		{
			if( known[i].ch == ch )
				return TheMappedImageCollection->findImageByName( known[i].name );
		}
		return nullptr;
	}

	inline Bool has( const std::wstring &line, const wchar_t *word )
	{
		return line.find( word ) != std::wstring::npos;
	}

	inline Bool hasAny( const std::wstring &line, const wchar_t *letters )
	{
		return line.find_first_of( letters ) != std::wstring::npos;
	}

	enum Kind { KIND_PLAIN, KIND_STRONG, KIND_WEAK, KIND_STATS, KIND_WEAPON, KIND_EXTRA };

	inline Kind kindOf( const std::wstring &line )
	{
		if( has( line, L"STRONG vs" ) || has( line, L"Strong vs" ) )
			return KIND_STRONG;
		if( has( line, L"WEAK vs" ) || has( line, L"Weak vs" ) )
			return KIND_WEAK;
		if( hasAny( line, L"\x00B6\x00B8" ) || has( line, L"Range " ) || has( line, L"Dmg " ) )
			return KIND_WEAPON;
		if( hasAny( line, L"\x00AC\x00AF\x00B4\x00D0" ) || has( line, L"HP " ) )
			return KIND_STATS;
		if( hasAny( line, L"\x00DE\x00FE\x00A2\x00A5\x00A7\x00AA" ) || has( line, L"Cooldown " ) || has( line, L"Research " )
				|| has( line, L"Affects:" ) || has( line, L"Seats " ) )
			return KIND_EXTRA;
		return KIND_PLAIN;
	}

	inline void rebuild( const UnicodeString &source, GameFont *font, Int wrap )
	{
		release();
		Cache &c = cache();
		c.source = source;
		c.font = font;
		c.wrap = wrap;

		// One line's height and a blank's width, measured with the font in use.
		DisplayString *probe = TheDisplayStringManager->newDisplayString();
		probe->setFont( font );
		probe->setText( UnicodeString( L"Ag" ) );
		Int w = 0, h = 0;
		probe->getSize( &w, &h );
		const Int single = h > 0 ? h : 12;
		// How far one row sits below the last inside ONE string: the tooltip box is sized from the whole text as one string,
		// so rows must advance by that, not by a lone string's height (which came out taller and cut the last line).
		probe->setText( UnicodeString( L"Ag\nAg\nAg" ) );
		Int w3 = 0, h3 = 0;
		probe->getSize( &w3, &h3 );
		Int pitch = ( h3 - single ) / 2;
		if( pitch < 1 || pitch > single )
			pitch = single;
		c.lineHeight = pitch;
		c.single = single;
		probe->setText( UnicodeString( L"A    A" ) );
		Int wide = probe->getWidth();
		probe->setText( UnicodeString( L"AA" ) );
		Int narrow = probe->getWidth();
		TheDisplayStringManager->freeDisplayString( probe );
		Int blank = ( wide - narrow ) / 4;
		if( blank < 1 )
			blank = 1;
		c.pictureSize = c.lineHeight - 2;
		Int blanks = ( c.pictureSize + blank - 1 ) / blank;
		if( blanks < 1 )
			blanks = 1;
		c.pictureSpace = blanks * blank;

		const Color white = GameMakeColor( 255, 255, 255, 255 ), grey = GameMakeColor( 176, 182, 192, 255 );
		const Color green = GameMakeColor( 96, 224, 96, 255 ), red = GameMakeColor( 255, 96, 88, 255 );
		const Color gold = GameMakeColor( 255, 208, 64, 255 ), blue = GameMakeColor( 120, 200, 255, 255 );
		const Color purple = GameMakeColor( 200, 160, 255, 255 ), orange = GameMakeColor( 255, 160, 48, 255 );

		const WideChar *p = source.str();
		const Int length = source.getLength();
		Int at = 0;
		Bool first = TRUE, seenOurs = FALSE;
		while( at <= length )
		{
			std::wstring raw;
			while( at < length && p[at] != L'\n' )
				raw.push_back( p[at++] );
			++at;		// past the line break (or past the end)

			Line line;
			line.text = nullptr;
			line.height = c.lineHeight;
			const Kind kind = kindOf( raw );
			if( kind != KIND_PLAIN )
				seenOurs = TRUE;
			switch( kind )
			{
				case KIND_STRONG: line.color = green; break;
				case KIND_WEAK: line.color = red; break;
				case KIND_STATS: line.color = gold; break;
				case KIND_WEAPON: line.color = blue; break;
				case KIND_EXTRA: line.color = purple; break;
				default: line.color = first ? white : ( seenOurs ? orange : grey ); break;
			}

			// An icon letter with a picture becomes blanks the picture is drawn on.
			std::wstring shown;
			for( size_t i = 0; i < raw.size(); ++i )
			{
				const Image *picture = pictureFor( raw[i] );
				if( picture )
				{
					Icon icon;
					icon.chars = (Int)shown.size();
					icon.image = picture;
					line.icons.push_back( icon );
					shown.append( (size_t)blanks, L' ' );
				}
				else
					shown.push_back( raw[i] );
			}

			if( shown.find_first_not_of( L" \r" ) != std::wstring::npos )
			{
				first = FALSE;
				line.text = TheDisplayStringManager->newDisplayString();
				line.text->setFont( font );
				line.text->setWordWrap( wrap );
				line.text->setWordWrapCentered( FALSE );
				line.text->setUseHotkey( FALSE, 0 );
				line.text->setText( UnicodeString( shown.c_str() ) );
				Int lw = 0, lh = 0;
				line.text->getSize( &lw, &lh );
				// rows this line wrapped into, each one pitch tall
				Int rows = 1 + ( lh - c.single + c.lineHeight / 2 ) / c.lineHeight;
				if( rows < 1 )
					rows = 1;
				line.height = rows * c.lineHeight;
			}
			c.lines.push_back( line );
		}
	}

	/// The draw callback for ControlBarPopupDescription.wnd:StaticTextDescription.
	inline void draw( GameWindow *window, WinInstanceData * )
	{
		if( !window || !TheDisplayStringManager || !TheDisplay )
			return;
		const UnicodeString source = GadgetStaticTextGetText( window );
		// The font the gadget's own text draws with (the tooltip code sets it there), not the window's .wnd font.
		const TextData *data = (const TextData *)window->winGetUserData();
		GameFont *font = ( data && data->text ) ? data->text->getFont() : nullptr;
		if( !font )
			font = window->winGetFont();
		if( source.isEmpty() || !font )
			return;

		ICoord2D origin, size;
		window->winGetScreenPosition( &origin.x, &origin.y );
		window->winGetSize( &size.x, &size.y );
		const Int wrap = size.x - 10;

		Cache &c = cache();
		if( c.font != font || c.wrap != wrap || c.source.compare( source ) != 0 )
			rebuild( source, font, wrap );

		const Int left = origin.x + ( data ? data->leftMargin : 0 );
		// Rows we draw, without empty rows at the end.
		size_t used = c.lines.size();
		while( used > 0 && !c.lines[used - 1].text )
			--used;
		Int total = 0;
		for( size_t i = 0; i < used; ++i )
			total += c.lines[i].height;
		// Start where the gadget's own text starts (W3DGadgetStaticTextDraw), then pull up if the last row would leave the box:
		// the box is exactly as tall as the measured text, so a top margin pushed our last row out of it.
		Int y = ( data && data->centeredVertically ) ? origin.y + ( size.y - total ) / 2 : origin.y + ( data ? data->topMargin : 0 );
		if( y + total > origin.y + size.y )
			y = origin.y + size.y - total;
		if( y < origin.y )
			y = origin.y;
		IRegion2D clip;
		clip.lo.x = origin.x;
		clip.lo.y = origin.y;
		clip.hi.x = origin.x + size.x;
		clip.hi.y = origin.y + size.y;
		const Color drop = window->winGetEnabledTextBorderColor();

		for( size_t i = 0; i < c.lines.size(); ++i )
		{
			Line &line = c.lines[i];
			if( line.text )
			{
				line.text->setClipRegion( &clip );
				line.text->draw( left, y, line.color, drop );
				for( size_t k = 0; k < line.icons.size(); ++k )
				{
					const Int x = left + ( line.icons[k].chars > 0 ? line.text->getWidth( line.icons[k].chars ) : 0 )
						+ ( c.pictureSpace - c.pictureSize ) / 2;
					const Int top = y + ( c.lineHeight - c.pictureSize ) / 2;
					if( top < clip.hi.y )
						TheDisplay->drawImage( line.icons[k].image, x, top, x + c.pictureSize, top + c.pictureSize );
				}
			}
			// still taller than the box: squeeze the rows so the last one stays inside
			y += ( total > size.y && total > 0 ) ? line.height * size.y / total : line.height;
		}
	}
}
