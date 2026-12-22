// Draws the build tooltip's description part by part: each line in the colour GXTooltipParts.h gives it, a label or an
// upgraded number in its own colour inside a line, a colour picture where the Cameo Names Tactical look puts an icon
// letter (when the mod ships the picture), and a thin line for the blank row above the numbers. A text without those
// parts is drawn in the window's own colour, as the stock draw does.
// Header-only and included by ControlBarPopupDescription.cpp alone, so no CMake file changes.
#pragma once

#include <string>
#include <vector>

#include "Common/NameKeyGenerator.h"
#include "GameClient/Color.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GXTooltipParts.h"
#include "GameClient/Image.h"

namespace GXTooltipDraw
{
	struct Piece
	{
		DisplayString *text;		// nullptr for a picture alone
		Color color;
		Bool stock;					// drawn in the window's own text colour
		const Image *image;			// nullptr for text
		Int x;						// from the line's left edge
	};

	struct Row
	{
		Int height;
		Bool divider;
		Bool empty;
		std::vector<Piece> pieces;
	};

	struct Cache
	{
		UnicodeString source;
		GameFont *font = nullptr;
		Int wrap = 0;
		Int lineHeight = 0;			// how far one row sits below the last inside ONE string
		Int single = 0;				// height of a lone one-row string
		Int pictureSize = 0;
		Int pictureSpace = 0;		// width of the blanks a picture stands on
		Int blanks = 1;				// how many blanks that is
		Bool anyPicture = FALSE;	// the text had icon letters with pictures: the Tactical look
		std::vector<Row> rows;
	};

	inline Cache &cache()
	{
		static Cache c;
		return c;
	}

	inline void release()
	{
		Cache &c = cache();
		for( size_t i = 0; i < c.rows.size(); ++i )
		{
			for( size_t k = 0; k < c.rows[i].pieces.size(); ++k )
			{
				if( c.rows[i].pieces[k].text && TheDisplayStringManager )
					TheDisplayStringManager->freeDisplayString( c.rows[i].pieces[k].text );
			}
		}
		c.rows.clear();
		c.source.clear();
		c.font = nullptr;
		c.anyPicture = FALSE;
	}

	inline const Image *imageNamed( const char *name )
	{
		return ( TheMappedImageCollection && name ) ? TheMappedImageCollection->findImageByName( name ) : nullptr;
	}

	inline bool havePicture( const char *name )
	{
		return imageNamed( name ) != nullptr;
	}

	/// The width `text` takes in front of what follows it. Measured with a letter behind it, so blanks at its end count.
	inline Int widthBefore( DisplayString *probe, const std::wstring &text, Int closer )
	{
		if( text.empty() )
			return 0;
		const std::wstring closed = text + L"|";
		probe->setText( UnicodeString( closed.c_str() ) );
		const Int w = probe->getWidth() - closer;
		return w > 0 ? w : 0;
	}

	inline DisplayString *newString( GameFont *font, Int wrap, const std::wstring &text )
	{
		DisplayString *s = TheDisplayStringManager->newDisplayString();
		s->setFont( font );
		s->setWordWrap( wrap );
		s->setWordWrapCentered( FALSE );
		s->setUseHotkey( FALSE, 0 );
		s->setText( UnicodeString( text.c_str() ) );
		return s;
	}

	inline Color colorOf( GXTooltipParts::Tone tone )
	{
		const GXTooltipParts::Rgb c = GXTooltipParts::rgbOf( tone );
		return GameMakeColor( c.r, c.g, c.b, 255 );
	}

	inline void rebuild( const UnicodeString &source, GameFont *font, Int wrap )
	{
		release();
		Cache &c = cache();
		c.source = source;
		c.font = font;
		c.wrap = wrap;

		enum { NO_WRAP = 8192 };
		DisplayString *probe = TheDisplayStringManager->newDisplayString();
		probe->setFont( font );
		probe->setWordWrap( NO_WRAP );
		probe->setWordWrapCentered( FALSE );
		probe->setUseHotkey( FALSE, 0 );
		probe->setText( UnicodeString( L"Ag" ) );
		Int w = 0, h = 0;
		probe->getSize( &w, &h );
		const Int single = h > 0 ? h : 12;
		// The tooltip box is sized from the whole text as ONE string, so rows advance by the pitch inside one string, not by
		// a lone string's height (which is taller and pushed the last row out of the box).
		probe->setText( UnicodeString( L"Ag\nAg\nAg" ) );
		Int w3 = 0, h3 = 0;
		probe->getSize( &w3, &h3 );
		Int pitch = ( h3 - single ) / 2;
		if( pitch < 1 || pitch > single )
			pitch = single;
		c.lineHeight = pitch;
		c.single = single;
		probe->setText( UnicodeString( L"|" ) );
		const Int closer = probe->getWidth();
		Int blank = widthBefore( probe, L"    ", closer ) / 4;
		if( blank < 1 )
			blank = 1;
		c.pictureSize = c.lineHeight - 2;
		if( c.pictureSize < 4 )
			c.pictureSize = c.lineHeight;
		c.blanks = ( c.pictureSize + blank - 1 ) / blank;
		if( c.blanks < 1 )
			c.blanks = 1;
		c.pictureSpace = c.blanks * blank;

		const std::vector<GXTooltipParts::Line> lines = GXTooltipParts::parse( std::wstring( source.str(), (size_t)source.getLength() ), havePicture );
		for( size_t i = 0; i < lines.size() && !c.anyPicture; ++i )
		{
			for( size_t k = 0; k < lines[i].runs.size(); ++k )
			{
				if( lines[i].runs[k].picture )
				{
					c.anyPicture = TRUE;
					break;
				}
			}
		}
		// The requirement line has no icon letter; it gets its picture only beside the Tactical look's other pictures.
		const Image *requiresImage = c.anyPicture ? imageNamed( "CCNEmoji_Requires" ) : nullptr;

		c.rows.reserve( lines.size() );
		for( size_t i = 0; i < lines.size(); ++i )
		{
			const GXTooltipParts::Line &line = lines[i];
			Row row;
			row.height = c.lineHeight;
			row.divider = line.divider;
			row.empty = line.runs.empty();
			if( row.empty )
			{
				c.rows.push_back( row );
				continue;
			}

			// The line as it is shown: a picture's letter becomes the blanks the picture stands on.
			std::wstring shown;
			Bool lead = FALSE;
			if( requiresImage && line.part == GXTooltipParts::PART_REQUIRES )
			{
				lead = TRUE;
				shown.append( (size_t)c.blanks + 1, L' ' );
			}
			std::vector<size_t> starts;
			for( size_t k = 0; k < line.runs.size(); ++k )
			{
				starts.push_back( shown.size() );
				if( line.runs[k].picture )
					shown.append( (size_t)c.blanks, L' ' );
				else
					shown += line.runs[k].text;
			}
			// The blanks are wider than the icon letters the box was measured with. A line they push past the row's end
			// keeps its letters' own places instead, each picture drawn over its letter's slot.
			Bool tight = FALSE;
			if( widthBefore( probe, shown, closer ) > wrap )
			{
				tight = TRUE;
				lead = FALSE;
				shown.clear();
				for( size_t k = 0; k < line.runs.size(); ++k )
				{
					starts[k] = shown.size();
					shown += line.runs[k].text;
				}
			}

			// Does it fit one row? A line that wraps is drawn as one string in one colour, exactly as the box was measured.
			DisplayString *whole = newString( font, wrap, shown );
			Int lw = 0, lh = 0;
			whole->getSize( &lw, &lh );
			TheDisplayStringManager->freeDisplayString( whole );
			Int rowsTall = 1 + ( lh - c.single + c.lineHeight / 2 ) / c.lineHeight;
			if( rowsTall < 1 )
				rowsTall = 1;
			const Bool fits = rowsTall == 1 && widthBefore( probe, shown, closer ) <= wrap;

			if( !fits )
			{
				const GXTooltipParts::Line one = GXTooltipParts::collapsed( line );
				Piece piece;
				piece.text = newString( font, wrap, one.runs.empty() ? std::wstring() : one.runs[0].text );
				piece.color = colorOf( line.main );
				piece.stock = line.main == GXTooltipParts::TONE_STOCK;
				piece.image = nullptr;
				piece.x = 0;
				Int cw = 0, ch = 0;
				piece.text->getSize( &cw, &ch );
				rowsTall = 1 + ( ch - c.single + c.lineHeight / 2 ) / c.lineHeight;
				if( rowsTall < 1 )
					rowsTall = 1;
				row.height = rowsTall * c.lineHeight;
				row.pieces.push_back( piece );
				c.rows.push_back( row );
				continue;
			}

			if( lead )
			{
				Piece piece;
				piece.text = nullptr;
				piece.color = 0;
				piece.stock = FALSE;
				piece.image = requiresImage;
				piece.x = ( c.pictureSpace - c.pictureSize ) / 2;
				row.pieces.push_back( piece );
			}
			for( size_t k = 0; k < line.runs.size(); ++k )
			{
				const GXTooltipParts::Run &run = line.runs[k];
				Piece piece;
				piece.text = nullptr;
				piece.color = colorOf( run.tone );
				piece.stock = run.tone == GXTooltipParts::TONE_STOCK;
				piece.image = nullptr;
				if( run.picture )
				{
					piece.image = imageNamed( run.picture );
					const Int slotLeft = widthBefore( probe, shown.substr( 0, starts[k] ), closer );
					const Int slot = tight ? widthBefore( probe, shown.substr( 0, starts[k] + 1 ), closer ) - slotLeft : c.pictureSpace;
					piece.x = slotLeft + ( slot - c.pictureSize ) / 2;
					if( piece.image )
						row.pieces.push_back( piece );
					continue;
				}
				// blanks at a run's start go into its position, so the string itself starts on ink
				size_t ink = 0;
				while( ink < run.text.size() && run.text[ink] == L' ' )
					++ink;
				if( ink == run.text.size() )
					continue;
				piece.x = widthBefore( probe, shown.substr( 0, starts[k] + ink ), closer );
				piece.text = newString( font, NO_WRAP, run.text.substr( ink ) );
				row.pieces.push_back( piece );
			}
			c.rows.push_back( row );
		}
		TheDisplayStringManager->freeDisplayString( probe );
	}

	/// Where a static text gadget's own text starts (as W3DGadgetStaticTextDraw places it), and its size.
	inline Bool textBox( GameWindow *window, IRegion2D *box )
	{
		if( !window || window->winIsHidden() )
			return FALSE;
		const TextData *data = (const TextData *)window->winGetUserData();
		if( !data || !data->text || data->text->getTextLength() == 0 )
			return FALSE;
		ICoord2D origin, size;
		window->winGetScreenPosition( &origin.x, &origin.y );
		window->winGetSize( &size.x, &size.y );
		Int w = 0, h = 0;
		data->text->getSize( &w, &h );
		box->lo.x = data->centered ? origin.x + size.x / 2 - w / 2 : origin.x + data->leftMargin;
		box->lo.y = data->centeredVertically ? origin.y + size.y / 2 - h / 2 : origin.y + data->topMargin;
		box->hi.x = box->lo.x + w;
		box->hi.y = box->lo.y + h;
		return TRUE;
	}

	/// The money picture left of the cost, only where there is room for it.
	inline void drawCostPicture( GameWindow *costWindow )
	{
		const Cache &c = cache();
		if( !c.anyPicture || !costWindow || !TheWindowManager || !TheNameKeyGenerator )
			return;
		const Image *image = imageNamed( "CCNEmoji_Cost" );
		IRegion2D cost;
		if( !image || !textBox( costWindow, &cost ) )
			return;
		const Int size = c.pictureSize;
		const Int right = cost.lo.x - 2;
		const Int left = right - size;
		const Int top = cost.lo.y + ( cost.hi.y - cost.lo.y - size ) / 2;
		GameWindow *parent = costWindow->winGetParent();
		if( parent )
		{
			ICoord2D origin;
			parent->winGetScreenPosition( &origin.x, &origin.y );
			if( left < origin.x )
				return;
		}
		static const NameKeyType nameKey = TheNameKeyGenerator->nameToKey( "ControlBarPopupDescription.wnd:StaticTextName" );
		IRegion2D name;
		if( parent && textBox( TheWindowManager->winGetWindowFromId( parent, nameKey ), &name ) )
		{
			const Bool sameRows = name.lo.y < top + size && name.hi.y > top;
			if( sameRows && name.hi.x + 2 > left && name.lo.x < right )
				return;
		}
		TheDisplay->drawImage( image, left, top, left + size, top + size );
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
		size_t used = c.rows.size();
		while( used > 0 && c.rows[used - 1].empty )
			--used;
		Int total = 0;
		for( size_t i = 0; i < used; ++i )
			total += c.rows[i].height;
		// Start where the gadget's own text starts, then pull up if the last row would leave the box: the box is exactly as
		// tall as the measured text, so a top margin would push the last row out of it.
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
		const Color stock = window->winGetEnabledTextColor();
		const Color drop = window->winGetEnabledTextBorderColor();
		const Color rule = GameMakeColor( 176, 182, 192, 128 );

		for( size_t i = 0; i < used; ++i )
		{
			Row &row = c.rows[i];
			if( row.divider )
			{
				const Int mid = y + row.height / 2;
				if( mid < clip.hi.y )
					TheDisplay->drawLine( left, mid, left + wrap, mid, 1.0f, rule );
			}
			for( size_t k = 0; k < row.pieces.size(); ++k )
			{
				Piece &piece = row.pieces[k];
				if( piece.text )
				{
					piece.text->setClipRegion( &clip );
					piece.text->draw( left + piece.x, y, piece.stock ? stock : piece.color, drop );
				}
				else if( piece.image )
				{
					const Int x = left + piece.x;
					const Int top = y + ( c.lineHeight - c.pictureSize ) / 2;
					if( top + c.pictureSize <= clip.hi.y && x + c.pictureSize <= clip.hi.x )
						TheDisplay->drawImage( piece.image, x, top, x + c.pictureSize, top + c.pictureSize );
				}
			}
			// still taller than the box: squeeze the rows so the last one stays inside
			y += ( total > size.y && total > 0 ) ? row.height * size.y / total : row.height;
		}

		GameWindow *parent = window->winGetParent();
		if( parent && TheWindowManager && TheNameKeyGenerator )
		{
			static const NameKeyType costKey = TheNameKeyGenerator->nameToKey( "ControlBarPopupDescription.wnd:StaticTextCost" );
			drawCostPicture( TheWindowManager->winGetWindowFromId( parent, costKey ) );
		}
	}
}
