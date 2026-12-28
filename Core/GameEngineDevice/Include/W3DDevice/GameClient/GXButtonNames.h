// GeneralsX @feature Button names drawn by the game.
//
// A unit, building, upgrade or power button gets its short name on a dark strip along the bottom of its picture, and
// small badge pictures in the top corners, drawn here at screen size instead of painted into thousands of pictures.
//
//   * WHAT a button shows is its name source (GadgetButtonSetNameSource): a command button, a thing or an upgrade.
//   * The NAME comes from the mod's Data\GXButtonNames.txt (GameClient/GXButtonNamesCore.h has the format). A row
//     with an empty name means "no name". With no row at all the game's own text is used, so a mod without a list
//     still gets names.
//   * BADGES are mapped images the mod ships: GXBadge_kind_<kind> (and ..._power, shown while the local player is
//     short of power) top right, GXBadge_hit_<air>_<ground>_<detect>_<hide> top left ('x' for an empty field).
//     A picture that does not exist is simply not drawn.
//   * The player's <user data>\GXNames.ini switches names and badges off, scales the name and picks its face.
//
// Client only: nothing here is read by the simulation. Included by W3DPushButton.cpp alone.

#pragma once

#include "Common/FileSystem.h"
#include "Common/file.h"
#include "Common/GlobalData.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ThingTemplate.h"
#include "Common/Upgrade.h"
#include "GameClient/Color.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GameFont.h"
#include "GameClient/GameText.h"
#include "GameClient/GXButtonNamesCore.h"
#include "GameClient/HotKey.h"
#include "GameClient/Image.h"

#include <map>
#include <stdio.h>
#include <wchar.h>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace gxnames
{

static const Real NAME_POINTS_PER_PIXEL = 0.117f;	///< of the button's height: a 15 px face on a 96 px picture
static const Int NAME_MIN_POINTS = 6;
static const Real NAME_ONE_LINE = 0.85f;	///< a name shrinks to this share of its full size before it wraps
static const Real KIND_BADGE_SHARE = 0.1875f;	///< the kind badge's side, of the button's height (18 of 96)
static const Int POWER_NUMBER_MIN_SIDE = 12;	///< a kind badge smaller than this keeps its icon, a number would not fit
static const Real HIT_BADGE_SHARE = 0.375f;	///< the can-hit block's height, of the button's height (36 of 96)

struct State
{
	Bool listRead = FALSE;
	Bool settingsRead = FALSE;
	Bool faceAdded = FALSE;
	unsigned seen = 0;	///< the generation() these were read in
	List list;
	Settings settings;
	std::map<std::string, const Image *> images;	///< badge pictures by name; null = looked for and not there
};

inline State &state()
{
	static State s;
	return s;
}

/// Forget the list, the settings and the badge pictures (see generation()). The text and font caches stay: fonts
/// live until exit, and a DisplayString is only its text in a font.
inline void reload()
{
	State &s = state();
	s.listRead = FALSE;
	s.settingsRead = FALSE;
	s.list = List();
	s.settings = Settings();
	s.images.clear();
}

inline UnicodeString fromUtf8( const std::string &text )
{
	UnicodeString out;
	size_t i = 0;
	while( i < text.size() )
	{
		const unsigned char c = (unsigned char)text[i];
		unsigned long code = c;
		size_t more = 0;
		if( c >= 0xF0 ) { code = c & 0x07; more = 3; }
		else if( c >= 0xE0 ) { code = c & 0x0F; more = 2; }
		else if( c >= 0xC0 ) { code = c & 0x1F; more = 1; }
		++i;
		for( ; more > 0 && i < text.size(); --more, ++i )
			code = ( code << 6 ) | ( (unsigned char)text[i] & 0x3F );
		if( code == 0 || code > 0xFFFF )
			code = '?';
		out.concat( (WideChar)code );
	}
	return out;
}

inline std::string toUtf8( const UnicodeString &text )
{
	std::string out;
	for( Int i = 0; i < text.getLength(); ++i )
	{
		const unsigned long code = (unsigned long)(unsigned short)text.getCharAt( i );
		if( code < 0x80 )
			out += (char)code;
		else if( code < 0x800 )
		{
			out += (char)( 0xC0 | ( code >> 6 ) );
			out += (char)( 0x80 | ( code & 0x3F ) );
		}
		else
		{
			out += (char)( 0xE0 | ( code >> 12 ) );
			out += (char)( 0x80 | ( ( code >> 6 ) & 0x3F ) );
			out += (char)( 0x80 | ( code & 0x3F ) );
		}
	}
	return out;
}

inline void readList( State &s )
{
	s.listRead = TRUE;
	s.list = List();
	if( TheFileSystem == nullptr )
		return;
	// Opened, not probed first: doesFileExist has answered TRUE for a file that is not there (SaveLoadFeedback.cpp).
	File *file = TheFileSystem->openFile( "Data\\GXButtonNames.txt", File::READ | File::BINARY );
	if( file == nullptr )
		return;
	const Int size = file->size();
	std::vector<char> text( size > 0 ? (size_t)size : 0 );
	const Int got = size > 0 ? file->read( &text[0], size ) : 0;
	file->close();
	s.list = parseList( got > 0 ? &text[0] : "", got > 0 ? (size_t)got : 0 );
	fprintf( stderr, "[GXNAMES] list: %d buttons, %d things, %d upgrades\n",
		(int)s.list.buttons.size(), (int)s.list.things.size(), (int)s.list.upgrades.size() );
}

inline void readSettings( State &s )
{
	s.settingsRead = TRUE;
	s.settings = Settings();
	if( TheGlobalData == nullptr )
		return;
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXNames.ini" );
	FILE *fp = fopen( path.str(), "rb" );
	if( fp == nullptr )
		return;
	char text[4096];
	const size_t got = fread( text, 1, sizeof( text ), fp );
	fclose( fp );
	s.settings = parseSettings( text, got );
	fprintf( stderr, "[GXNAMES] settings: names=%d badges=%d size=%d font=%s\n",
		(int)s.settings.names, (int)s.settings.badges, s.settings.nameSize, s.settings.nameFont.c_str() );
}

/// The face the game bundles for names (fonts\Rajdhani-Bold.ttf beside the exe), made known to GDI once, privately.
inline void addBundledFace( State &s )
{
	if( s.faceAdded )
		return;
	s.faceAdded = TRUE;
#if defined(_WIN32)
	wchar_t path[MAX_PATH] = {};
	const DWORD n = GetModuleFileNameW( nullptr, path, MAX_PATH );
	wchar_t *slash = wcsrchr( path, L'\\' );
	if( n > 0 && n < MAX_PATH && slash != nullptr )
	{
		const size_t room = (size_t)( path + MAX_PATH - ( slash + 1 ) );
		const int w = _snwprintf( slash + 1, room, L"fonts\\Rajdhani-Bold.ttf" );
		path[MAX_PATH - 1] = L'\0';
		const int added = ( w > 0 && (size_t)w < room ) ? AddFontResourceExW( path, FR_PRIVATE, nullptr ) : 0;
		fprintf( stderr, "[GXNAMES] bundled face Rajdhani %s\n", added > 0 ? "OK" : "MISSING" );
	}
#endif
}

inline GameFont *fontOf( State &s, Int points )
{
	typedef std::map<std::pair<std::string, Int>, GameFont *> FontCache;	// fonts live until exit
	static FontCache s_fonts;
	if( TheFontLibrary == nullptr || points < 1 )
		return nullptr;
	const std::string face = s.settings.nameFont.empty() ? std::string( "Rajdhani" ) : s.settings.nameFont;
	const std::pair<std::string, Int> key( face, points );
	const FontCache::iterator it = s_fonts.find( key );
	if( it != s_fonts.end() )
		return it->second;
	addBundledFace( s );
	GameFont *font = TheFontLibrary->getFont( AsciiString( face.c_str() ), points, TRUE );
	if( font == nullptr )
		font = TheFontLibrary->getFont( AsciiString( "Arial" ), points, TRUE );
	s_fonts[ key ] = font;
	return font;
}

inline DisplayString *textOf( const std::string &line, GameFont *font )
{
	typedef std::map<std::pair<std::string, GameFont *>, DisplayString *> TextCache;
	static TextCache s_texts;
	if( font == nullptr || line.empty() || TheDisplayStringManager == nullptr )
		return nullptr;
	const std::pair<std::string, GameFont *> key( line, font );
	const TextCache::iterator it = s_texts.find( key );
	if( it != s_texts.end() )
		return it->second;
	DisplayString *ds = TheDisplayStringManager->newDisplayString();
	if( ds != nullptr )
	{
		ds->setFont( font );
		ds->setText( fromUtf8( line ) );
	}
	s_texts[ key ] = ds;
	return ds;
}

/// A line's width in a size. One scratch string does all the measuring: a fit tries several sizes, and only the
/// lines it settles on are worth keeping (textOf).
struct Measure
{
	State *s;
	int operator()( const std::string &line, int points ) const
	{
		static DisplayString *s_scratch = nullptr;
		GameFont *font = fontOf( *s, points );
		if( font == nullptr || TheDisplayStringManager == nullptr )
			return 0;
		if( s_scratch == nullptr )
			s_scratch = TheDisplayStringManager->newDisplayString();
		if( s_scratch == nullptr )
			return 0;
		s_scratch->setFont( font );
		s_scratch->setText( fromUtf8( line ) );
		return s_scratch->getWidth();
	}
};

/// A name fitted to one button width at one full size; measured once, then kept.
inline const Fit &fitOf( State &s, const std::string &name, Int width, Int fullPoints )
{
	typedef std::map<std::pair<std::string, std::pair<Int, Int> >, Fit> FitCache;
	static FitCache s_fits;
	const std::pair<std::string, std::pair<Int, Int> > key( s.settings.nameFont + "|" + name, std::make_pair( width, fullPoints ) );
	const FitCache::iterator it = s_fits.find( key );
	if( it != s_fits.end() )
		return it->second;
	Measure measure;
	measure.s = &s;
	return s_fits[ key ] = fit( name, width, fullPoints, REAL_TO_INT_FLOOR( (Real)fullPoints * NAME_ONE_LINE + 0.5f ), NAME_MIN_POINTS, measure );
}

inline const Image *imageOf( State &s, const std::string &name )
{
	const std::map<std::string, const Image *>::const_iterator it = s.images.find( name );
	if( it != s.images.end() )
		return it->second;
	const Image *image = TheMappedImageCollection != nullptr ? TheMappedImageCollection->findImageByNameNoMint( name.c_str() ) : nullptr;
	s.images[ name ] = image;
	return image;
}

inline Bool isMissingText( const UnicodeString &text )
{
	if( text.isEmpty() )
		return TRUE;
	static const WideChar missing[] = L"MISSING:";
	for( Int i = 0; missing[i] != 0; ++i )
		if( i >= text.getLength() || text.getCharAt( i ) != missing[i] )
			return FALSE;
	return TRUE;
}

/// The row for what the button shows (null: none), and the game's own text for it when there is no row.
inline const Row *rowOf( State &s, GXNameKind kind, const void *ref, std::string &fallback )
{
	fallback.clear();
	const Row *row = nullptr;
	UnicodeString own;
	if( kind == GX_NAME_BUTTON )
	{
		const CommandButton *button = (const CommandButton *)ref;
		const CommandButton *level = (const CommandButton *)levelButtonOf( button );
		if( level != nullptr )
			row = find( s.list.buttons, level->getName().str() );
		if( row == nullptr )
			row = find( s.list.buttons, button->getName().str() );
		if( row == nullptr && TheGameText != nullptr && button->getTextLabel().isNotEmpty() )
			own = HotKeyManager::labelWithHotKey( TheGameText->fetch( button->getTextLabel() ), AsciiString::TheEmptyString );
	}
	else if( kind == GX_NAME_THING )
	{
		const ThingTemplate *thing = (const ThingTemplate *)ref;
		row = find( s.list.things, thing->getName().str() );
		if( row == nullptr )
			own = thing->getDisplayName();
	}
	else if( kind == GX_NAME_UPGRADE )
	{
		const UpgradeTemplate *upgrade = (const UpgradeTemplate *)ref;
		row = find( s.list.upgrades, upgrade->getUpgradeName().str() );
		if( row == nullptr && TheGameText != nullptr && upgrade->getDisplayNameLabel().isNotEmpty() )
			own = TheGameText->fetch( upgrade->getDisplayNameLabel() );
	}
	if( row == nullptr && !isMissingText( own ) )
	{
		fallback = toUtf8( own );
		const size_t cut = fallback.find_first_of( "\r\n" );	// a label's first line only
		if( cut != std::string::npos )
			fallback.erase( cut );
		fallback = trimmed( fallback );
	}
	return row;
}

inline void drawHitBlock( State &s, const Row &row, const ICoord2D &start, const ICoord2D &size, Bool hitBlock );

/// A building's power number in place of its kind icon: yellow for what it uses, green for what it gives, on the
/// badge's dark box; a red box when building it now would leave its player short of power (`toBuild`: the row is a
/// build button's); the yellow box of the low-power badge while its player is short already. FALSE: nothing drawn.
inline Bool drawPowerNumber( State &s, const Row &row, const ICoord2D &start, const ICoord2D &size, Bool toBuild, Bool low )
{
	const Int side = REAL_TO_INT_FLOOR( (Real)size.y * KIND_BADGE_SHARE + 0.5f );
	if( side < POWER_NUMBER_MIN_SIDE )
		return FALSE;	// a queue or passenger slot: digits would be taller than the box; the icon stays
	char number[16];
	snprintf( number, sizeof( number ), "%+d", row.energy );
	// a face about four fifths of the box high (a point is about 1.33 px, see NAME_POINTS_PER_PIXEL)
	Int points = REAL_TO_INT_FLOOR( (Real)side * 0.62f + 0.5f );
	if( points < NAME_MIN_POINTS )
		points = NAME_MIN_POINTS;
	DisplayString *text = textOf( number, fontOf( s, points ) );
	if( text == nullptr )
		return FALSE;
	Int w = 0, h = 0;
	text->getSize( &w, &h );
	Bool wouldRunShort = FALSE;
	if( toBuild && row.energy < 0 && ThePlayerList != nullptr && ThePlayerList->getLocalPlayer() != nullptr )
	{
		const Energy *energy = ThePlayerList->getLocalPlayer()->getEnergy();
		wouldRunShort = energy->getProduction() - energy->getConsumption() + row.energy < 0;
	}
	const Int wide = w + 4 > side ? w + 4 : side;
	if( wide > size.x / 2 )
		return FALSE;	// would reach the can-hit block: the icon stays
	const Int x1 = start.x + size.x - 1, y0 = start.y + 1;
	Color box = GameMakeColor( 0, 0, 0, 150 );
	Color ink = row.energy > 0 ? GameMakeColor( 120, 220, 120, 255 ) : GameMakeColor( 255, 214, 64, 255 );
	if( low )	// short already: the low-power badge's look, also on a build button
	{
		box = GameMakeColor( 255, 214, 64, 255 );
		ink = GameMakeColor( 34, 40, 49, 255 );
	}
	else if( wouldRunShort )
	{
		box = GameMakeColor( 200, 50, 45, 255 );
		ink = GameMakeColor( 255, 255, 255, 255 );
	}
	TheDisplay->drawFillRect( x1 - wide, y0, wide, side, box );
	text->draw( x1 - wide + ( wide - w ) / 2, y0 + ( side - h ) / 2, ink, GameMakeColor( 0, 0, 0, 255 ) );
	return TRUE;
}

inline void drawBadges( State &s, const Row &row, const ICoord2D &start, const ICoord2D &size, Bool hitBlock, Bool toBuild )
{
	if( TheDisplay == nullptr )
		return;
	if( !row.kind.empty() )
	{
		Bool low = FALSE;
		if( row.power && ThePlayerList != nullptr && ThePlayerList->getLocalPlayer() != nullptr )
			low = !ThePlayerList->getLocalPlayer()->getEnergy()->hasSufficientPower();
		if( row.energy != 0 && drawPowerNumber( s, row, start, size, toBuild, low ) )
			return drawHitBlock( s, row, start, size, hitBlock );
		const Image *image = low ? imageOf( s, "GXBadge_kind_" + row.kind + "_power" ) : nullptr;
		if( image == nullptr )
			image = imageOf( s, "GXBadge_kind_" + row.kind );
		if( image != nullptr )
		{
			const Int side = REAL_TO_INT_FLOOR( (Real)size.y * KIND_BADGE_SHARE + 0.5f );
			const Int x1 = start.x + size.x - 1, y0 = start.y + 1;
			TheDisplay->drawImage( image, x1 - side, y0, x1, y0 + side );
		}
	}
	drawHitBlock( s, row, start, size, hitBlock );
}

inline void drawHitBlock( State &s, const Row &row, const ICoord2D &start, const ICoord2D &size, Bool hitBlock )
{
	if( hitBlock && ( !row.air.empty() || !row.ground.empty() || !row.detect.empty() || !row.hide.empty() ) )
	{
		const std::string name = "GXBadge_hit_" + ( row.air.empty() ? std::string( "x" ) : row.air ) + "_"
			+ ( row.ground.empty() ? std::string( "x" ) : row.ground ) + "_"
			+ ( row.detect.empty() ? std::string( "x" ) : row.detect ) + "_"
			+ ( row.hide.empty() ? std::string( "x" ) : row.hide );
		const Image *image = imageOf( s, name );
		if( image != nullptr && image->getImageHeight() > 0 )
		{
			const Int high = REAL_TO_INT_FLOOR( (Real)size.y * HIT_BADGE_SHARE + 0.5f );
			const Int wide = high * image->getImageWidth() / image->getImageHeight();
			TheDisplay->drawImage( image, start.x + 1, start.y + 1, start.x + 1 + wide, start.y + 1 + high );
		}
	}
}

/// Draw the name strip and the badges of what `kind` and `ref` name over a picture at start/size (`shortcut`: a side-bar button).
/// keepLeft / keepRight: pixels of the bottom line the hotkey plate takes; the name's last line stays clear of them.
inline void drawOnPicture( GXNameKind kind, const void *ref, Bool enabled, Bool shortcut, const ICoord2D &start, const ICoord2D &size,
	Int keepLeft, Int keepRight )
{
	if( TheDisplay == nullptr || size.x < 16 || size.y < 16 || kind == GX_NAME_NONE || ref == nullptr )
		return;

	State &s = state();
	if( s.seen != generation() )
	{
		reload();
		s.seen = generation();
	}
	if( !s.settingsRead )
		readSettings( s );
	if( !s.settings.names && !s.settings.badges )
		return;
	if( !s.listRead )
		readList( s );
	// No list file = a look whose names are painted into its pictures (or no names look at all): draw nothing,
	// or every name would show twice.
	if( !s.list.loaded )
		return;

	std::string fallback;
	const Row *row = rowOf( s, kind, ref, fallback );

	if( s.settings.names )
	{
		const std::string &name = row != nullptr ? row->name : fallback;
		if( !name.empty() )
		{
			Int full = REAL_TO_INT_FLOOR( (Real)size.y * NAME_POINTS_PER_PIXEL * (Real)s.settings.nameSize / 100.0f + 0.5f );
			if( full < NAME_MIN_POINTS )
				full = NAME_MIN_POINTS;
			if( keepLeft < 0 || keepRight < 0 || keepLeft + keepRight > size.x / 2 )
				keepLeft = keepRight = 0;
			const Fit &f = fitOf( s, name, size.x - 4 - keepLeft - keepRight, full );
			GameFont *font = fontOf( s, f.points );
			DisplayString *lines[2] = { nullptr, nullptr };
			Int wide[2] = { 0, 0 }, high = 0;
			Int count = 0;
			for( size_t i = 0; i < f.lines.size() && count < 2; ++i )
			{
				DisplayString *ds = textOf( f.lines[i], font );
				if( ds == nullptr )
					continue;
				Int w = 0, h = 0;
				ds->getSize( &w, &h );
				lines[count] = ds;
				wide[count] = w;
				if( h > high )
					high = h;
				++count;
			}
			if( count > 0 && high > 0 )
			{
				Int strip = high * count + 2;
				if( strip > size.y )
					strip = size.y;
				const Int top = start.y + size.y - strip;
				TheDisplay->drawFillRect( start.x, top, size.x, strip, GameMakeColor( 0, 0, 0, enabled ? 165 : 120 ) );
				const Color text = enabled ? GameMakeColor( 255, 255, 255, 255 ) : GameMakeColor( 165, 165, 165, 255 );
				const Color drop = GameMakeColor( 0, 0, 0, 255 );
				for( Int i = 0; i < count; ++i )
				{
					// only the bottom line shares its row with the plate
					const Int l = i == count - 1 ? keepLeft : 0;
					const Int r = i == count - 1 ? keepRight : 0;
					lines[i]->draw( start.x + l + ( size.x - l - r - wide[i] ) / 2, top + 1 + i * high, text, drop );
				}
			}
		}
	}

	// A side-bar power button writes its countdown in the top left corner: no can-hit block there.
	if( s.settings.badges && row != nullptr )
		drawBadges( s, *row, start, size, !shortcut, kind == GX_NAME_BUTTON );
}

/// The same for a button window and its name source.
inline void drawOnButton( GameWindow *window, const ICoord2D &start, const ICoord2D &size, Int keepLeft, Int keepRight )
{
	if( window == nullptr )
		return;
	const void *ref = nullptr;
	const GXNameKind kind = GadgetButtonGetNameSource( window, &ref );
	drawOnPicture( kind, ref, BitIsSet( window->winGetStatus(), WIN_STATUS_ENABLED ) != 0,
		BitIsSet( window->winGetStatus(), WIN_STATUS_SHORTCUT_BUTTON ) != 0, start, size, keepLeft, keepRight );
}

}	// namespace gxnames
