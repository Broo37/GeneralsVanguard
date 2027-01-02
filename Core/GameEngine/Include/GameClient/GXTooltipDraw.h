// Draws the build tooltip's description part by part: each line in the colour GXTooltipParts.h gives it, a label or an
// upgraded number in its own colour inside a line, a colour picture where the Cameo Names Tactical look puts an icon
// letter (when the mod ships the picture), and a thin line for the blank row above the numbers. A text without those
// parts is drawn in the window's own colour, as the stock draw does.
// Header-only and included by ControlBarPopupDescription.cpp alone, so no CMake file changes.
#pragma once

#include <cstdio>
#include <cstdlib>
#include <cwctype>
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
#include "Common/GlobalData.h"
#include "GameClient/GameFont.h"
#include "GameClient/GXBattlefieldLooks.h"	// GXForgetSwitch
#include "GameClient/GXTooltipCard.h"
#include "GameClient/GXTooltipParts.h"
#include "GameClient/GXTooltipSay.h"
#include "GameClient/Image.h"

#if RTS_ZEROHOUR
// The faction girl (InGameUI.cpp, GXSpectatorHud.inl): whose girl may talk now (a GXGirl::Girl or -1), and her head.
namespace GXSpecHud
{
	Int gxGirlForTooltip();
	void gxGirlDrawForTooltip( Int x, Int y, Int size );
}
#endif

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

	inline void releaseRows()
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
		releaseRows();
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

	/// The rows of the cache from `y` down. `fit` > 0 squeezes them into that height, so the last one stays inside.
	inline void drawRows( size_t used, Int left, Int y, Int wrap, const IRegion2D &clip, Color stock, Color drop, Int fit )
	{
		Cache &c = cache();
		const Color rule = GameMakeColor( 176, 182, 192, 128 );
		Int total = 0;
		for( size_t i = 0; i < used; ++i )
			total += c.rows[i].height;
		IRegion2D region = clip;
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
					piece.text->setClipRegion( &region );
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
			y += ( fit > 0 && total > 0 ) ? row.height * fit / total : row.height;
		}
	}

	// ------------------------------------------------------------------------------------------------------------------
	// The card: a unit's or a building's tooltip as a header (kind, name, build time, cost), GND / AIR badges, a bar per
	// number measured against the best of the open build menu, then the rest of the text. GXTooltipCard.h reads the
	// numbers from the tooltip's own lines; a tooltip without a numbers line keeps the look above.

	enum { CARD_KIND_NONE, CARD_KIND_VEHICLE, CARD_KIND_AIRCRAFT, CARD_KIND_INFANTRY, CARD_KIND_BUILDING };

	struct Card
	{
		Bool on = FALSE;
		GXTooltipCard::Stats stats;
		GXTooltipCard::Best best;
		Int kind = CARD_KIND_NONE;
		GXTooltipCard::Size size = GXTooltipCard::sizeOf( GXTooltipCard::SIZE_LARGE );
		Color strip = 0;
		Int unit = 12;						// one text row: every size of the card follows it
		Int wrap = 0;
		Int height = 0;						// what the whole box needs
		UnicodeString lower;				// the text under the bars
		GameFont *font = nullptr;
		DisplayString *name = nullptr;
		DisplayString *cost = nullptr;
		DisplayString *time = nullptr;
		DisplayString *label[GXTooltipCard::STAT_COUNT] = {};
		DisplayString *number[GXTooltipCard::STAT_COUNT] = {};
		DisplayString *chip[2] = {};		// GND, AIR
		DisplayString *say = nullptr;		// what the faction girl says about it
		Int sayHead = 0;					// the side of her picture
	};

	inline Card &card()
	{
		static Card c;
		return c;
	}

	inline void freeString( DisplayString *&s )
	{
		if( s && TheDisplayStringManager )
			TheDisplayStringManager->freeDisplayString( s );
		s = nullptr;
	}

	inline void releaseCard()
	{
		Card &k = card();
		freeString( k.name );
		freeString( k.cost );
		freeString( k.time );
		for( Int i = 0; i < GXTooltipCard::STAT_COUNT; ++i )
		{
			freeString( k.label[i] );
			freeString( k.number[i] );
		}
		freeString( k.chip[0] );
		freeString( k.chip[1] );
		freeString( k.say );
		k.sayHead = 0;
		k.on = FALSE;
		k.lower.clear();
	}

	inline void release()
	{
		releaseRows();
		releaseCard();
	}

	/// A switch in GXHud.ini of the user's settings folder: on unless it is there as 0. Read once. `key` in small letters.
	inline Bool hudSwitch( const char *key, Int &setting )
	{
		if( setting >= 0 )
			return setting == 1;
		setting = 1;
		if( !TheGlobalData )
			return TRUE;
		AsciiString path = TheGlobalData->getPath_UserData();
		path.concat( "GXHud.ini" );
		FILE *f = fopen( path.str(), "r" );
		if( !f )
			return TRUE;
		char line[256];
		while( fgets( line, sizeof( line ), f ) )
		{
			const char *p = line;
			while( *p == ' ' || *p == '\t' )
				++p;
			size_t i = 0;
			while( key[i] && ( p[i] | 0x20 ) == key[i] )
				++i;
			if( key[i] )
				continue;
			p += i;
			while( *p == ' ' || *p == '\t' )
				++p;
			if( *p != '=' )
				continue;
			char *end = nullptr;
			const long v = strtol( p + 1, &end, 10 );
			if( end != p + 1 )
				setting = v != 0 ? 1 : 0;
		}
		fclose( f );
		fprintf( stderr, "[GXTIP] %s %d\n", key, setting );
		return setting == 1;
	}

	/// "TooltipCard": the card look of a unit's or building's tooltip.
	inline Bool cardSetting()
	{
		static Int setting = -1;
		static const GXForgetSwitch again( &setting );
		return hudSwitch( "tooltipcard", setting );
	}

	/// "TooltipGirl": the faction girl's line on the card.
	inline Bool girlSetting()
	{
		static Int setting = -1;
		static const GXForgetSwitch again( &setting );
		return hudSwitch( "tooltipgirl", setting );
	}

	/// "TooltipCardSize": which of the card's sizes, 0 the largest (GXTooltipCard::sizeOf). Read once.
	inline Int cardSize()
	{
		static Int size = -1;
		static const GXForgetSwitch again( &size );
		if( size >= 0 )
			return size;
		size = GXTooltipCard::SIZE_USUAL;
		if( !TheGlobalData )
			return size;
		AsciiString path = TheGlobalData->getPath_UserData();
		path.concat( "GXHud.ini" );
		FILE *f = fopen( path.str(), "r" );
		if( !f )
			return size;
		static const char key[] = "tooltipcardsize";
		char line[256];
		while( fgets( line, sizeof( line ), f ) )
		{
			const char *p = line;
			while( *p == ' ' || *p == '\t' )
				++p;
			size_t i = 0;
			while( key[i] && ( p[i] | 0x20 ) == key[i] )
				++i;
			if( key[i] )
				continue;
			p += i;
			while( *p == ' ' || *p == '\t' )
				++p;
			if( *p != '=' )
				continue;
			char *end = nullptr;
			const long v = strtol( p + 1, &end, 10 );
			if( end != p + 1 && v >= 0 && v < GXTooltipCard::SIZE_COUNT )
				size = (Int)v;
		}
		fclose( f );
		fprintf( stderr, "[GXTIP] tooltipcardsize %d\n", size );
		return size;
	}

	/// The width of the card's box when the tooltip's own box is `full` wide.
	inline Int cardWidth( Int full )
	{
		return full * GXTooltipCard::sizeOf( cardSize() ).widthPct / 100;
	}

	inline Int textWidth( DisplayString *s )
	{
		return s ? s->getWidth() : 0;
	}

	inline Int textHeight( DisplayString *s )
	{
		Int w = 0, h = 0;
		if( s )
			s->getSize( &w, &h );
		return h;
	}

	inline Int headerHeight( const Card &k ) { return k.unit * k.size.headerPct / 100; }
	inline Int padding( const Card &k ) { return k.unit / k.size.padDivisor > 3 ? k.unit / k.size.padDivisor : 3; }
	inline Int chipHeight( const Card &k ) { return k.size.badgesInHeader ? k.unit * 11 / 10 : k.unit * 5 / 4; }
	inline Int barRow( const Card &k ) { return k.unit * k.size.rowPct / 100; }
	/// The height of her strip: her picture, or her words in their bubble when they are taller.
	inline Int sayHeight( const Card &k )
	{
		const Int words = textHeight( k.say ) + padding( k ) * 2;
		return words > k.sayHead ? words : k.sayHead;
	}

	/// Builds the card of one tooltip and returns the height its box needs. `wrap` is the width the description wraps at.
	inline Int prepareCard( const UnicodeString &name, const UnicodeString &descrip, const GXTooltipCard::Best &best, Int kind,
			UnsignedInt cost, Int buildTenths, Color strip, GameFont *font, Int wrap )
	{
		releaseCard();
		Card &k = card();
		const std::wstring text( descrip.str(), (size_t)descrip.getLength() );
		k.stats = GXTooltipCard::statsOf( text );
		k.best = best;
		k.kind = kind;
		k.strip = strip;
		k.font = font;
		k.wrap = wrap;
		k.size = GXTooltipCard::sizeOf( cardSize() );
		if( k.size.fontPct != 100 && TheFontLibrary )
		{
			GameFont *smaller = TheFontLibrary->getFont( font->nameString, font->pointSize * k.size.fontPct / 100, font->bold );
			if( smaller )
				font = smaller;
		}
		k.font = font;
		const std::wstring lower = GXTooltipCard::lowerText( text );
		k.lower = UnicodeString( ( k.size.joined ? GXTooltipCard::joinedText( lower ) : lower ).c_str() );
		rebuild( k.lower, font, wrap );
		k.unit = cache().lineHeight > 0 ? cache().lineHeight : 12;

		enum { NO_WRAP = 8192 };
		GameFont *big = TheFontLibrary ? TheFontLibrary->getFont( font->nameString, font->pointSize * 4 / 3 + 1, TRUE ) : nullptr;
		GameFont *strong = TheFontLibrary ? TheFontLibrary->getFont( font->nameString, font->pointSize + 1, TRUE ) : nullptr;
		if( !big )
			big = font;
		if( !strong )
			strong = font;

		std::wstring title;
		for( Int i = 0; i < name.getLength(); ++i )
		{
			const wchar_t ch = name.getCharAt( i );
			if( ch != L'&' )
				title.push_back( (wchar_t)towupper( ch ) );
		}
		k.name = newString( big, NO_WRAP, title );
		if( cost > 0 )
			k.cost = newString( big, NO_WRAP, std::to_wstring( cost ) );
		if( buildTenths > 0 )
			k.time = newString( strong, NO_WRAP, GXTooltipCard::numberText( buildTenths / 10.0 ) + L"s" );
		static const wchar_t *const labels[GXTooltipCard::STAT_COUNT] = { L"ARMOUR", L"ATTACK", L"RANGE", L"SPEED" };
		Int bars = 0;
		for( Int i = 0; i < GXTooltipCard::STAT_COUNT; ++i )
		{
			if( !k.stats.has[i] )
				continue;
			++bars;
			k.label[i] = newString( font, NO_WRAP, labels[i] );
			k.number[i] = newString( strong, NO_WRAP, GXTooltipCard::numberText( k.stats.value[i] ) + ( i == GXTooltipCard::STAT_ATTACK ? L" /s" : L"" ) );
		}
		if( k.stats.labelled )
		{
			k.chip[0] = newString( strong, NO_WRAP, L"GND" );
			k.chip[1] = newString( strong, NO_WRAP, L"AIR" );
		}

		size_t used = cache().rows.size();
		while( used > 0 && cache().rows[used - 1].empty )
			--used;
		Int rows = 0;
		for( size_t i = 0; i < used; ++i )
			rows += cache().rows[i].height;
		const Int pad = padding( k );
		Int sayRows = 0;
#if RTS_ZEROHOUR
		if( girlSetting() )
		{
			const std::wstring line = GXTooltipSay::lineOf( (GXGirl::Girl)GXSpecHud::gxGirlForTooltip(), k.stats, k.best, kind == CARD_KIND_BUILDING );
			k.sayHead = k.unit * k.size.headRows;
			if( !line.empty() && wrap - k.sayHead - pad * 5 > k.unit * 8 )
			{
				k.say = newString( font, wrap - k.sayHead - pad * 5, line );
				sayRows = pad * 2 + sayHeight( k );
			}
		}
#endif
		const Int barRows = k.size.pairs ? ( bars + 1 ) / 2 : bars;
		k.height = 2 + headerHeight( k ) + pad + ( k.stats.labelled && !k.size.badgesInHeader ? chipHeight( k ) + pad : 0 ) + barRows * barRow( k )
				+ ( rows > 0 ? pad * 2 + rows : 0 ) + sayRows + pad + 2;
		k.on = TRUE;
		return k.height;
	}

	inline void drawPicture( const char *name, Int x, Int y, Int size, Color tint = 0xFFFFFFFF )
	{
		const Image *image = imageNamed( name );
		if( image )
			TheDisplay->drawImage( image, x, y, x + size, y + size, tint );
	}

	/// The width of one GND / AIR badge: its picture alone, as on the unit's button; its word where there is no picture.
	inline Int chipWidth( const Card &k, DisplayString *text, const char *picture )
	{
		const Int h = chipHeight( k );
		return imageNamed( picture ) ? h + h / 2 : 6 + textWidth( text ) + 6;
	}

	/// One GND / AIR badge, as on the unit's picture: filled in its colour = can hit, a dim outline = cannot.
	inline Int drawChip( const Card &k, Int x, Int y, DisplayString *text, const char *picture, Color colour, Bool can, const IRegion2D &clip )
	{
		const Int h = chipHeight( k );
		const Int icon = imageNamed( picture ) ? h - 2 : 0;
		const Int w = chipWidth( k, text, picture );
		const Color dark = GameMakeColor( 10, 10, 12, 255 );
		const Color dim = GameMakeColor( 96, 98, 106, 255 );
		if( can )
			TheDisplay->drawFillRect( x, y, w, h, colour );
		else
			TheDisplay->drawOpenRect( x, y, w, h, 1.0f, dim );
		if( icon )
			drawPicture( picture, x + ( w - icon ) / 2, y + 1, icon, can ? dark : dim );
		else
		{
			IRegion2D region = clip;
			text->setClipRegion( &region );
			text->draw( x + 6, y + ( h - textHeight( text ) ) / 2, can ? dark : dim, 0 );
		}
		if( !can )
			TheDisplay->drawLine( x + 3, y + h - 3, x + w - 3, y + 3, 1.0f, dim );
		return x + w + 6;
	}

	/// The draw of a card, over the whole tooltip box (the description's parent).
	inline void drawCard( GameWindow *window )
	{
		Card &k = card();
		GameWindow *parent = window->winGetParent();
		if( !parent || !k.name )
			return;
		Cache &c = cache();
		if( c.font != k.font || c.wrap != k.wrap || c.source.compare( k.lower ) != 0 )
			rebuild( k.lower, k.font, k.wrap );

		ICoord2D box, boxSize, mine;
		parent->winGetScreenPosition( &box.x, &box.y );
		parent->winGetSize( &boxSize.x, &boxSize.y );
		window->winGetScreenPosition( &mine.x, &mine.y );
		const TextData *data = (const TextData *)window->winGetUserData();
		Int margin = mine.x - box.x + ( data ? data->leftMargin : 0 );
		if( margin < 6 )
			margin = 6;
		const Int left = box.x + margin;
		const Int right = box.x + boxSize.x - margin;
		IRegion2D clip;
		clip.lo.x = box.x;
		clip.lo.y = box.y;
		clip.hi.x = box.x + boxSize.x;
		clip.hi.y = box.y + boxSize.y;
		const Color white = GameMakeColor( 244, 244, 244, 255 );
		const Color grey = GameMakeColor( 176, 182, 192, 255 );
		const Color gold = GameMakeColor( 255, 200, 70, 255 );
		const Color drop = GameMakeColor( 0, 0, 0, 255 );

		TheDisplay->drawFillRect( box.x, box.y, boxSize.x, boxSize.y, GameMakeColor( 12, 16, 24, 240 ) );
		TheDisplay->drawOpenRect( box.x, box.y, boxSize.x, boxSize.y, 2.0f, GameMakeColor( 70, 110, 160, 255 ) );

		// the header: kind, name; then, from the right, cost and build time
		const Int headerH = headerHeight( k );
		const Int pad = padding( k );
		Int y = box.y + 2;
		TheDisplay->drawFillRect( box.x + 2, y, boxSize.x - 4, headerH, k.strip );
		const Int icon = k.unit;
		Int x = right;
		if( k.cost )
		{
			x -= textWidth( k.cost );
			IRegion2D region = clip;
			k.cost->setClipRegion( &region );
			k.cost->draw( x, y + ( headerH - textHeight( k.cost ) ) / 2, gold, drop );
			if( imageNamed( "CCNEmoji_Cost" ) )
			{
				x -= icon + 3;
				drawPicture( "CCNEmoji_Cost", x, y + ( headerH - icon ) / 2, icon );
			}
			x -= pad * 2;
		}
		if( k.time )
		{
			x -= textWidth( k.time );
			IRegion2D region = clip;
			k.time->setClipRegion( &region );
			k.time->draw( x, y + ( headerH - textHeight( k.time ) ) / 2, white, drop );
			const char *watch = imageNamed( "CCNEmoji_Time" ) ? "CCNEmoji_Time" : "CCNEmoji_Build";
			if( imageNamed( watch ) )
			{
				x -= icon + 3;
				drawPicture( watch, x, y + ( headerH - icon ) / 2, icon );
			}
			x -= pad * 2;
		}
		const Color groundColour = GameMakeColor( 242, 169, 59, 255 );
		const Color airColour = GameMakeColor( 94, 200, 255, 255 );
		if( k.stats.labelled && k.size.badgesInHeader )
		{
			const Int chipY = y + ( headerH - chipHeight( k ) ) / 2;
			x -= chipWidth( k, k.chip[1], "CCNEmoji_KindAircraft" );
			drawChip( k, x, chipY, k.chip[1], "CCNEmoji_KindAircraft", airColour, k.stats.air, clip );
			x -= chipWidth( k, k.chip[0], "CCNEmoji_KindVehicle" ) + 4;
			drawChip( k, x, chipY, k.chip[0], "CCNEmoji_KindVehicle", groundColour, k.stats.ground, clip );
			x -= pad * 2;
		}
		static const char *const kinds[] = { nullptr, "CCNEmoji_KindVehicle", "CCNEmoji_KindAircraft", "CCNEmoji_KindInfantry", "CCNEmoji_KindBuilding" };
		Int nameLeft = left;
		if( k.kind > CARD_KIND_NONE && k.kind <= CARD_KIND_BUILDING && imageNamed( kinds[k.kind] ) )
		{
			drawPicture( kinds[k.kind], left, y + ( headerH - icon ) / 2, icon );
			nameLeft += icon + pad;
		}
		IRegion2D nameClip = clip;
		if( x > nameLeft )
			nameClip.hi.x = x;		// a long name stops before the time and the cost
		k.name->setClipRegion( &nameClip );
		k.name->draw( nameLeft, y + ( headerH - textHeight( k.name ) ) / 2, white, drop );
		y += headerH + pad;

		if( k.stats.labelled && !k.size.badgesInHeader )
		{
			Int cx = drawChip( k, left, y, k.chip[0], "CCNEmoji_KindVehicle", groundColour, k.stats.ground, clip );
			drawChip( k, cx, y, k.chip[1], "CCNEmoji_KindAircraft", airColour, k.stats.air, clip );
			y += chipHeight( k ) + pad;
		}

		// the bars: picture, word, bar, number, and a crown on the best of the open menu
		static const char *const pictures[GXTooltipCard::STAT_COUNT] = { "CCNEmoji_HP", "CCNEmoji_Dmg", "CCNEmoji_Range", "CCNEmoji_Speed" };
		const Color fills[GXTooltipCard::STAT_COUNT] = { GameMakeColor( 110, 220, 120, 255 ), GameMakeColor( 255, 120, 90, 255 ),
				GameMakeColor( 130, 195, 255, 255 ), GameMakeColor( 255, 200, 70, 255 ) };
		Int labelWidth = 0, numberWidth = 0;
		for( Int i = 0; i < GXTooltipCard::STAT_COUNT; ++i )
		{
			if( textWidth( k.label[i] ) > labelWidth )
				labelWidth = textWidth( k.label[i] );
			if( textWidth( k.number[i] ) > numberWidth )
				numberWidth = textWidth( k.number[i] );
		}
		const Bool crownPicture = imageNamed( "CCNEmoji_Crown" ) != nullptr;
		const Int rowH = barRow( k );
		const Int barThick = k.size.rowPct >= 150 ? k.unit / 2 : k.unit * 2 / 5;
		const Int barH = barThick > 4 ? barThick : 4;
		const Int middle = ( left + right ) / 2;
		Int shown = 0;		// the bars drawn so far: in pairs, every second one starts a row
		for( Int i = 0; i < GXTooltipCard::STAT_COUNT; ++i )
		{
			if( !k.stats.has[i] || !k.label[i] || !k.number[i] )
				continue;
			const Bool second = k.size.pairs && shown % 2 == 1;
			const Int cellLeft = second ? middle + pad : left;
			const Int cellRight = k.size.pairs && !second ? middle - pad : right;
			const Int barLeft = cellLeft + icon + pad + labelWidth + pad * 2;
			const Int numberLeft = cellRight - ( crownPicture ? icon + pad : 0 ) - numberWidth;
			const Int barRight = numberLeft - pad * 2;
			drawPicture( pictures[i], cellLeft, y + ( rowH - icon ) / 2, icon );
			IRegion2D region = clip;
			k.label[i]->setClipRegion( &region );
			k.label[i]->draw( cellLeft + icon + pad, y + ( rowH - textHeight( k.label[i] ) ) / 2, grey, drop );
			if( barRight - barLeft >= 16 )
			{
				const Int width = barRight - barLeft;
				Int filled = (Int)( width * k.best.share( k.stats, i ) + 0.5 );
				if( filled > width )
					filled = width;
				TheDisplay->drawFillRect( barLeft, y + ( rowH - barH ) / 2, width, barH, GameMakeColor( 34, 40, 52, 255 ) );
				if( filled > 0 )
					TheDisplay->drawFillRect( barLeft, y + ( rowH - barH ) / 2, filled, barH, fills[i] );
			}
			k.number[i]->setClipRegion( &region );
			k.number[i]->draw( numberLeft, y + ( rowH - textHeight( k.number[i] ) ) / 2, white, drop );
			if( crownPicture && k.best.crown( k.stats, i ) )
				drawPicture( "CCNEmoji_Crown", cellRight - icon, y + ( rowH - icon ) / 2, icon );
			++shown;
			if( !k.size.pairs || shown % 2 == 0 )
				y += rowH;
		}
		if( k.size.pairs && shown % 2 == 1 )
			y += rowH;

		// her strip keeps its place at the bottom; the text rows get what is left above it
		const Int sayH = k.say ? sayHeight( k ) : 0;
		const Int sayTop = clip.hi.y - 2 - pad - sayH;
		const Int bottom = k.say ? sayTop - pad : clip.hi.y - 2;
		size_t used = c.rows.size();
		while( used > 0 && c.rows[used - 1].empty )
			--used;
		if( used > 0 )
		{
			y += pad;
			TheDisplay->drawLine( left, y, right, y, 1.0f, GameMakeColor( 60, 72, 92, 255 ) );
			y += pad;
			Int total = 0;
			for( size_t i = 0; i < used; ++i )
				total += c.rows[i].height;
			const Int room = bottom - y;
			IRegion2D rowClip = clip;
			if( bottom > y )
				rowClip.hi.y = bottom;
			drawRows( used, left, y, k.wrap, rowClip, window->winGetEnabledTextColor(), window->winGetEnabledTextBorderColor(), total > room && room > 0 ? room : 0 );
		}
#if RTS_ZEROHOUR
		if( k.say && sayTop > box.y + headerH )
		{
			TheDisplay->drawLine( left, sayTop - pad, right, sayTop - pad, 1.0f, GameMakeColor( 60, 72, 92, 255 ) );
			GXSpecHud::gxGirlDrawForTooltip( left, sayTop + ( sayH - k.sayHead ) / 2, k.sayHead );
			const Int bubbleLeft = left + k.sayHead + pad;
			TheDisplay->drawFillRect( bubbleLeft, sayTop, right - bubbleLeft, sayH, GameMakeColor( 26, 34, 50, 255 ) );
			TheDisplay->drawOpenRect( bubbleLeft, sayTop, right - bubbleLeft, sayH, 1.0f, GameMakeColor( 70, 110, 160, 255 ) );
			IRegion2D region = clip;
			k.say->setClipRegion( &region );
			k.say->draw( bubbleLeft + pad * 2, sayTop + ( sayH - textHeight( k.say ) ) / 2, GameMakeColor( 232, 238, 246, 255 ), drop );
		}
#endif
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

		if( card().on )
		{
			drawCard( window );
			return;
		}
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
		drawRows( used, left, y, wrap, clip, stock, drop, total > size.y ? size.y : 0 );

		GameWindow *parent = window->winGetParent();
		if( parent && TheWindowManager && TheNameKeyGenerator )
		{
			static const NameKeyType costKey = TheNameKeyGenerator->nameToKey( "ControlBarPopupDescription.wnd:StaticTextCost" );
			drawCostPicture( TheWindowManager->winGetWindowFromId( parent, costKey ) );
		}
	}
}
