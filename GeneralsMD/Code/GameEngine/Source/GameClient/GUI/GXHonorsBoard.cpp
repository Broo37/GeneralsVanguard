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

// GeneralsX: the skirmish medals. See GameClient/GXHonorsBoard.h.

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/GXHonorsBoard.h"
#include "GameClient/GXHonors.h"

#include "Common/FileSystem.h"
#include "Common/GlobalData.h"
#include "Common/KindOf.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ScoreKeeper.h"
#include "Common/SkirmishBattleHonors.h"
#include "Common/UserPreferences.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GXRecorder.h"
#include "GameClient/GXSpectatorHud.h"
#include "GameClient/Image.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Mouse.h"
#include "GameLogic/GameLogic.h"

#include <string>

extern std::string gxHudIniText();		// Image.cpp: the text of GXHud.ini in the user's folder

// Inside GXHonors, so its short names (NONE, UNITS ...) win over any the engine has.
namespace GXHonors
{
namespace
{
	enum { WRITE_EVERY_MS = 20000 };		///< at most this often while a match only adds small things
	enum { PICTURE_SIDE = 256, PICTURE_EDGE = 16 };

	UserPreferences *s_file = nullptr;		///< GXHonors.ini
	Int s_count[ COUNT ];
	GXHonorsBoard::Record s_record;
	Bool s_dirty = FALSE;
	UnsignedInt s_written = 0;
	Watch s_watch;
	UnsignedInt s_lastFrame = 0;
	Bool s_ended = FALSE;									///< this match's result is counted

	Image *s_picture[ COUNT ][ TIERS ];
	Bool s_pictureLooked[ COUNT ][ TIERS ];
	DisplayString *s_line[ COUNT ];
	GameWinDrawFunc s_boxDraw = nullptr;	///< the box's own drawing: its frame

	AsciiString wonWithKey( const AsciiString &side )
	{
		AsciiString key;
		key.format( "WonWith_%s", side.str() );
		return key;
	}

	/// The counts, read once a run. A first start takes over the wins and losses the game itself has counted.
	void load( void )
	{
		if( s_file != nullptr )
			return;
		s_file = NEW UserPreferences;
		s_file->load( "GXHonors.ini" );
		for( Int i = 0; i < COUNT; ++i )
			s_count[ i ] = plus( s_file->getInt( rowOf( (Medal)i ).key, 0 ), 0 );
		SkirmishBattleHonors old;
		s_record.wins = plus( s_file->getInt( "Wins", old.getWins() ), 0 );
		s_record.losses = plus( s_file->getInt( "Losses", old.getLosses() ), 0 );
		s_record.streak = plus( s_file->getInt( "WinStreak", old.getWinStreak() ), 0 );
		s_record.bestStreak = plus( s_file->getInt( "BestWinStreak", old.getBestWinStreak() ), 0 );
	}

	void save( void )
	{
		if( s_file == nullptr || !s_dirty )
			return;
		for( Int i = 0; i < COUNT; ++i )
			s_file->setInt( rowOf( (Medal)i ).key, s_count[ i ] );
		s_file->setInt( "Wins", s_record.wins );
		s_file->setInt( "Losses", s_record.losses );
		s_file->setInt( "WinStreak", s_record.streak );
		s_file->setInt( "BestWinStreak", s_record.bestStreak );
		s_file->write();
		s_dirty = FALSE;
		s_written = timeGetTime();
	}

	/// The player whose deeds count now: the one at this computer, in command of a USA, China or GLA side, in a match or a
	/// mission that is no replay and not the menu's background. Null otherwise.
	Player *commander( void )
	{
		if( !GXHonorsBoard::on() || TheGameLogic == nullptr || ThePlayerList == nullptr )
			return nullptr;
		if( !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isInReplayGame() )
			return nullptr;
		Player *local = ThePlayerList->getLocalPlayer();
		if( local == nullptr || local->isPlayerObserver() || familyOf( local->getBaseSide().str() ) == F_NONE )
			return nullptr;
		return local;
	}

	void add( Medal m, Int n )
	{
		if( m < 0 || m >= COUNT || n <= 0 )
			return;
		const Tier before = tierOf( m, s_count[ m ] );
		s_count[ m ] = plus( s_count[ m ], n );
		const Tier now = tierOf( m, s_count[ m ] );
		s_dirty = TRUE;
		if( now == before )
			return;
		GXRecorder::note( "honors.medal", "medal=%s step=%s count=%d", rowOf( m ).key, tierName( now ), s_count[ m ] );
		if( TheInGameUI != nullptr )
		{
			UnicodeString told;
			told.format( L"Medal earned: %hs, %hs", rowOf( m ).name, tierName( now ) );
			TheInGameUI->message( told );
		}
	}

	void countSheet( Player *player )
	{
		ScoreKeeper *sheet = player->getScoreKeeper();
		if( sheet == nullptr )
			return;
		KindOfMaskType defense, vehicle, aircraft;
		defense.set( KINDOF_FS_BASE_DEFENSE );
		vehicle.set( KINDOF_VEHICLE );
		aircraft.set( KINDOF_AIRCRAFT );
		int now[ SAMPLES ], gained[ SAMPLES ];
		now[ DEFENSES - FIRST_SAMPLE ] = sheet->getTotalUnitsBuilt( defense, KINDOFMASK_NONE );
		now[ VEHICLES - FIRST_SAMPLE ] = sheet->getTotalUnitsBuilt( vehicle, aircraft );
		now[ AIRCRAFT - FIRST_SAMPLE ] = sheet->getTotalUnitsBuilt( aircraft, KINDOFMASK_NONE );
		now[ UNITS - FIRST_SAMPLE ] = sheet->getTotalUnitsDestroyed();
		now[ BUILDINGS - FIRST_SAMPLE ] = sheet->getTotalBuildingsDestroyed();
		if( step( s_watch, TheGameLogic->getFrame(), LOGICFRAMES_PER_SECOND, now, gained ) )
			for( Int i = 0; i < SAMPLES; ++i )
				add( (Medal)( FIRST_SAMPLE + i ), gained[ i ] );
	}

	/// The medal's picture from the user's Textures folder; without one, a badge of the game itself that comes close.
	const Image *pictureOf( Medal m, Tier t )
	{
		if( !s_pictureLooked[ m ][ t ] )
		{
			s_pictureLooked[ m ][ t ] = TRUE;
			char name[ FILE_CHARS ];
			fileName( m, t, name );
			AsciiString path;
			path.format( USER_TGA_DIR_PATH, TheGlobalData != nullptr ? TheGlobalData->getPath_UserData().str() : "" );
			path.concat( name );
			if( TheFileSystem != nullptr && TheFileSystem->doesFileExist( path.str() ) )
			{
				Image *pic = newInstance( Image );
				ICoord2D size = { PICTURE_SIDE - 2 * PICTURE_EDGE, PICTURE_SIDE - 2 * PICTURE_EDGE };
				Region2D uv;
				uv.lo.x = uv.lo.y = (Real)PICTURE_EDGE / (Real)PICTURE_SIDE;
				uv.hi.x = uv.hi.y = 1.0f - uv.lo.x;
				pic->setName( AsciiString( name ) );
				pic->setFilename( AsciiString( name ) );
				pic->setTextureWidth( PICTURE_SIDE );
				pic->setTextureHeight( PICTURE_SIDE );
				pic->setUV( &uv );
				pic->setImageSize( &size );
				s_picture[ m ][ t ] = pic;
			}
		}
		if( s_picture[ m ][ t ] != nullptr )
			return s_picture[ m ][ t ];
		static const char *const OWN[ COUNT ] = { "Apocalypse", "Apocalypse", "Apocalypse", "USACampaign_G", "ChinaCampaign_G",
			"GLACampaign_G", "Challenge_Gold", "Endurance_G", "HonorBattleTank", "HonorAirWing", "HonorStreak_G", "Domination_100" };
		return TheMappedImageCollection != nullptr ? TheMappedImageCollection->findImageByName( OWN[ m ] ) : nullptr;
	}

	Color lineColor( Tier t )
	{
		return t == GOLD ? GameMakeColor( 242, 194, 48, 255 ) : t == SILVER ? GameMakeColor( 214, 219, 230, 255 )
			: t == BRONZE ? GameMakeColor( 222, 150, 92, 255 ) : GameMakeColor( 150, 150, 150, 255 );
	}

	/// The box in the Skirmish menu: its own frame, then the twelve medals, each with its count under it.
	void drawBox( GameWindow *window, WinInstanceData *instData )
	{
		if( s_boxDraw != nullptr )
			s_boxDraw( window, instData );
		if( TheDisplay == nullptr || TheDisplayStringManager == nullptr || TheWindowManager == nullptr )
			return;
		Int x, y, w, h;
		window->winGetScreenPosition( &x, &y );
		window->winGetSize( &w, &h );
		GameFont *font = window->winGetFont();
		const Int textH = font != nullptr ? TheWindowManager->winFontHeight( font ) : 0;
		for( Int i = 0; i < COUNT; ++i )
		{
			const Medal m = (Medal)i;
			const Tier t = tierOf( m, s_count[ i ] );
			const Cell c = cellOf( w, h, textH, i );
			if( const Image *pic = pictureOf( m, t ) )
				TheDisplay->drawImage( pic, x + c.x, y + c.y, x + c.x + c.size, y + c.y + c.size,
					t == NONE ? GameMakeColor( 80, 80, 80, 255 ) : 0xFFFFFFFF );
			if( font == nullptr )
				continue;
			if( s_line[ i ] == nullptr )
				s_line[ i ] = TheDisplayStringManager->newDisplayString();
			if( s_line[ i ] == nullptr )
				continue;
			char text[ COUNT_CHARS ];
			countText( m, s_count[ i ], text );
			UnicodeString line;
			line.translate( AsciiString( text ) );
			if( s_line[ i ]->getFont() != font )
				s_line[ i ]->setFont( font );
			if( s_line[ i ]->getText().compare( line ) != 0 )
				s_line[ i ]->setText( line );
			s_line[ i ]->draw( x + c.textX - s_line[ i ]->getWidth() / 2, y + c.textY, lineColor( t ), GameMakeColor( 0, 0, 0, 255 ) );
		}
	}

	void tipOfBox( GameWindow *window, WinInstanceData *, UnsignedInt mouse )
	{
		if( TheMouse == nullptr )
			return;
		Int x, y, w, h;
		window->winGetScreenPosition( &x, &y );
		window->winGetSize( &w, &h );
		const Int m = medalAt( w, h, LOLONGTOSHORT( mouse ) - x, HILONGTOSHORT( mouse ) - y );
		if( m < 0 )
			return;
		char text[ TIP_CHARS ];
		tipText( (Medal)m, s_count[ m ], text );
		UnicodeString tip;
		tip.translate( AsciiString( text ) );
		TheMouse->setCursorTooltip( tip, -1, nullptr, 1.5f );
	}
}
}

Bool GXHonorsBoard::on( void )
{
	static Bool read = FALSE, isOn = FALSE;
	if( !read && TheGlobalData != nullptr )
	{
		read = TRUE;
		isOn = GXSpectatorHud::parseSettings( gxHudIniText() ).playerHonorLook != 0;
	}
	return isOn;
}

void GXHonorsBoard::update( void )
{
	Player *player = GXHonors::commander();
	if( player == nullptr )
		return;
	const UnsignedInt frame = TheGameLogic->getFrame();
	if( frame + 5 * LOGICFRAMES_PER_SECOND < GXHonors::s_lastFrame )
		matchChanged();		// the clock went back: another match
	if( frame >= GXHonors::s_lastFrame && frame - GXHonors::s_lastFrame < LOGICFRAMES_PER_SECOND && GXHonors::s_watch.has )
		return;						// once a second
	GXHonors::s_lastFrame = frame;
	GXHonors::load();
	GXHonors::countSheet( player );
	if( GXHonors::s_dirty && timeGetTime() - GXHonors::s_written >= GXHonors::WRITE_EVERY_MS )
		GXHonors::save();
}

void GXHonorsBoard::superweaponFired( Int family )
{
	if( GXHonors::commander() == nullptr || family < GXHonors::F_USA || family > GXHonors::F_GLA )
		return;
	GXHonors::load();
	GXHonors::add( GXHonors::superOf( (GXHonors::Family)family ), 1 );
	GXHonors::save();
}

void GXHonorsBoard::matchEnded( Bool won )
{
	Player *player = GXHonors::commander();
	if( player == nullptr || GXHonors::s_ended )
		return;
	GXHonors::s_ended = TRUE;
	GXHonors::load();
	GXHonors::countSheet( player );
	if( won )
	{
		GXHonors::add( GXHonors::winOf( GXHonors::familyOf( player->getBaseSide().str() ) ), 1 );
		const AsciiString key = GXHonors::wonWithKey( player->getSide() );
		if( GXHonors::s_file->getInt( key, 0 ) == 0 )
		{
			GXHonors::s_file->setInt( key, 1 );
			GXHonors::add( GXHonors::GENERALS, 1 );
		}
		GXHonors::s_record.wins = GXHonors::plus( GXHonors::s_record.wins, 1 );
		GXHonors::s_record.streak = GXHonors::plus( GXHonors::s_record.streak, 1 );
		GXHonors::s_record.bestStreak = max( GXHonors::s_record.bestStreak, GXHonors::s_record.streak );
	}
	else
	{
		GXHonors::s_record.losses = GXHonors::plus( GXHonors::s_record.losses, 1 );
		GXHonors::s_record.streak = 0;
	}
	GXHonors::s_dirty = TRUE;
	GXRecorder::note( "honors.end", "won=%d side=%s wins=%d losses=%d", won ? 1 : 0, player->getSide().str(), GXHonors::s_record.wins, GXHonors::s_record.losses );
	GXHonors::save();
}

void GXHonorsBoard::matchChanged( void )
{
	GXHonors::save();
	GXHonors::forget( GXHonors::s_watch );
	GXHonors::s_lastFrame = 0;
	GXHonors::s_ended = FALSE;
}

void GXHonorsBoard::showIn( GameWindow *list )
{
	if( list == nullptr )
		return;
	GXHonors::load();
	if( list->winGetDrawFunc() != GXHonors::drawBox )
	{
		GXHonors::s_boxDraw = list->winGetDrawFunc();
		list->winSetDrawFunc( GXHonors::drawBox );
	}
	list->winSetTooltipFunc( GXHonors::tipOfBox );
}

GXHonorsBoard::Record GXHonorsBoard::record( void )
{
	GXHonors::load();
	return GXHonors::s_record;
}
