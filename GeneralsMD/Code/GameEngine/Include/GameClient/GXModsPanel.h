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

// GeneralsX: MODS on the main menu: a small button that opens a list of what this start loaded - the mod picked with -mod
// and its archives (named by the mod folder's optional gxmodlist.txt, which may also say what each one changes), Generals
// Vanguard's own patch archives, and a count
// of the game's. Read only: nothing is switched here. The rows are GameClient/GXModList.h's; this file is the window.
// The button is a child of the main menu and goes with it; the open panel is a modal root window, as the game's own popups
// are, so nothing behind it takes a click or a key while it is open (Esc or its X close it). destroy() closes it.
//
// The whole of it is in this header, which MainMenu.cpp alone includes: a new .cpp would be a line in
// GeneralsMD/Code/GameEngine/CMakeLists.txt, a file the simulation's source id is computed from, and a menu button is no
// reason to move that id.

#pragma once

#include <cstdlib>
#include <string>
#include <vector>

#include "Common/ArchiveFileSystem.h"
#include "Common/file.h"
#include "Common/GlobalData.h"
#include "Common/GXPackCard.h"
#include "Common/LocalFileSystem.h"
#include "GameClient/CodeGui.h"
#include "GameClient/Color.h"
#include "GameClient/GadgetListBox.h"
#include "GameClient/GameFont.h"
#include "GameClient/GameText.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GXModList.h"
#include "GameClient/KeyDefs.h"

namespace GXModsPanel
{
namespace		// this file's own; inside GXModsPanel so no name meets one of MainMenu.cpp's
{
	GameWindow *s_button = nullptr;		///< MODS, on the main menu
	GameWindow *s_panel = nullptr;		///< the open panel, or nullptr
	GameWindow *s_close = nullptr;

	void collectArchive( const char *name, void *ctx )
	{
		GXModList::Mounted m;
		m.path = name != nullptr ? name : "";
		m.overlay = TheArchiveFileSystem->isOverlayArchive( m.path.c_str() );
		static_cast<std::vector<GXModList::Mounted> *>( ctx )->push_back( m );
	}

	/// The mod's name as the join refusal names it (LANAPICallbacks.cpp gxModName): the launcher's, else the folder or archive.
	std::string modName( const std::string &modDir, const std::string &modBig )
	{
		const char *launcherName = getenv( "GENERALSX_MOD_NAME" );
		if( launcherName != nullptr && launcherName[0] != '\0' )
			return launcherName;
		std::string path = !modDir.empty() ? modDir : modBig;
		while( !path.empty() && ( path.back() == '\\' || path.back() == '/' ) )
			path.pop_back();
		return GXModList::leaf( path );
	}

	/// gxmodlist.txt of the mod folder, if it has one. One byte more than the cap is read, so the parser sees a longer file as cut.
	std::vector<GXModList::NameLine> readNames( const std::string &modDir )
	{
		std::vector<GXModList::NameLine> names;
		if( modDir.empty() || TheLocalFileSystem == nullptr )
			return names;
		std::string path = modDir;
		if( path.back() != '\\' && path.back() != '/' )
			path.push_back( '\\' );
		path += "gxmodlist.txt";
		if( !TheLocalFileSystem->doesFileExist( path.c_str() ) )
			return names;
		File *file = TheLocalFileSystem->openFile( path.c_str(), File::READ | File::BINARY );
		if( file == nullptr )
			return names;
		std::vector<char> text( (size_t)GXModList::MAX_FILE_BYTES + 1 );
		const Int got = file->read( text.data(), (Int)text.size() );
		file->close();
		if( got > 0 )
			names = GXModList::parseNames( text.data(), (size_t)got );
		return names;
	}

	std::vector<GXModList::Row> currentRows( void )
	{
		std::vector<GXModList::Mounted> mounted;
		if( TheArchiveFileSystem != nullptr )
			TheArchiveFileSystem->forEachMountedArchive( collectArchive, &mounted );
		const std::string modDir = TheGlobalData != nullptr ? TheGlobalData->m_modDir.str() : "";
		const std::string modBig = TheGlobalData != nullptr ? TheGlobalData->m_modBIG.str() : "";
		return GXModList::build( mounted, modDir, modBig, modName( modDir, modBig ), readNames( modDir ) );
	}

	UnicodeString wide( const std::string &text )
	{
		UnicodeString out;
		out.format( L"%hs", text.c_str() );		// GXModList hands out printable ASCII only
		return out;
	}

	/// Esc closes the panel, on the key's UP: the edge the main menu's own Esc acts on, so that one never arrives.
	WindowMsgHandledType panelInput( GameWindow *window, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2 );

	void closePanel( void )
	{
		if( s_panel == nullptr )
			return;
		TheWindowManager->winDestroy( s_panel );	// deferred: safe from inside the panel's own click; off the modal stack now
		s_panel = s_close = nullptr;
	}

	WindowMsgHandledType panelInput( GameWindow *, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2 )
	{
		if( msg != GWM_CHAR || mData1 != KEY_ESC )
			return MSG_IGNORED;
		if( BitIsSet( mData2, KEY_STATE_UP ) )
			closePanel();
		return MSG_HANDLED;
	}

	WindowMsgHandledType panelSystem( GameWindow *window, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2 )
	{
		if( msg == GWM_INPUT_FOCUS )
		{
			*(Bool *)mData2 = mData1 != 0;	// it holds the keyboard while open
			return MSG_HANDLED;
		}
		if( msg == GWM_DESTROY )
		{
			// A match transition takes every window at once (GameWindowManager::reset -> winDestroyAll) without closePanel().
			// The identity test: closePanel() already forgot the panel it destroyed, and by now another may be open.
			if( window == s_panel )
				s_panel = s_close = nullptr;
			return MSG_HANDLED;
		}
		if( msg == GBM_SELECTED && (GameWindow *)mData1 == s_close && s_close != nullptr )
		{
			closePanel();
			return MSG_HANDLED;
		}
		return MSG_IGNORED;
	}

	void openPanel( void )
	{
		if( s_panel != nullptr || TheWindowManager == nullptr )
			return;

		// 440x380 of the 800x600 canvas, centred, mapped as a top-level .wnd control's rect is.
		Int x = 0, y = 0, w = 0, h = 0;
		CodeGuiMapAuthoredRect( 180, 110, 620, 490, &x, &y, &w, &h );
		const Int pad = CodeGuiAtLeast( CodeGuiScaleX( 10 ), 6 );
		const Int titleH = CodeGuiAtLeast( CodeGuiScaleY( 28 ), 20 );
		const Int gap = CodeGuiAtLeast( CodeGuiScaleY( 4 ), 2 );
		if( w < pad * 4 + titleH || h < pad * 2 + titleH * 3 )
			return;

		// A modal ROOT window, as the game's own popups are (PopupJoinGame, gogoMessageBox, the Pro Rules panel): while one is
		// modal the window manager hands it every mouse event, so the menu behind it is not live.
		s_panel = CodeGuiPanel( nullptr, x, y, w, h, nullptr, "GXModsPanel:Panel" );
		if( s_panel == nullptr )
			return;
		s_panel->winSetSystemFunc( panelSystem );
		s_panel->winSetInputFunc( panelInput );
		TheWindowManager->winSetFocus( s_panel );
		TheWindowManager->winSetModal( s_panel );
		const Color fill = GameMakeColor( 2, 2, 2, 255 ), edge = GameMakeColor( 49, 55, 168, 255 );
		s_panel->winSetEnabledColor( 0, fill );
		s_panel->winSetEnabledBorderColor( 0, edge );
		s_panel->winSetHiliteColor( 0, fill );
		s_panel->winSetHiliteBorderColor( 0, edge );
		s_panel->winSetDisabledColor( 0, fill );
		s_panel->winSetDisabledBorderColor( 0, edge );

		const Int innerW = w - pad * 2;
		// A pack started with -pack is named in the title, as its card (GXPack.ini) writes it.
		UnicodeString title = wide( GXModList::cleanField( GXPackCard::title( GXPackCard::started().card ) ) );
		if( title.isEmpty() )
			title = TheGameText->FETCH_OR_SUBSTITUTE( "GUI:GXModsTitle", L"LOADED MODS" );
		CodeGuiRetailLabel( s_panel, pad, pad, innerW - titleH, titleH, "GXModsPanel:Title", title.str() );
		s_close = CodeGuiRetailCloseButton( s_panel, w - pad - titleH, pad, titleH, titleH, "GXModsPanel:Close",
			TheGameText->FETCH_OR_SUBSTITUTE( "TOOLTIP:GXModsClose", L"Close" ).str() );

		const std::vector<GXModList::Row> rows = currentRows();
		const Int listY = pad + titleH + gap;
		// One line per row, one for its note and one per group heading: never more lines than rows * 3.
		GameWindow *list = CodeGuiListbox( s_panel, pad, listY, innerW, h - listY - pad, "GXModsPanel:List",
			(Int)rows.size() * 3 + 1 );
		if( list == nullptr )
			return;
		GameFont *font = CodeGuiTemplateFont( "LabelRegular" );
		if( font != nullptr )
			GadgetListBoxSetFont( list, font );

		const Color heading = GameMakeColor( 255, 216, 0, 255 ), plain = GameMakeColor( 255, 255, 255, 255 );
		const Color dim = GameMakeColor( 160, 168, 184, 255 );		// the note under a row: what it changes
		std::string group;
		for( size_t i = 0; i < rows.size(); ++i )
		{
			if( rows[i].group != group )
			{
				group = rows[i].group;
				GadgetListBoxAddEntryText( list, wide( group ), heading, -1, 0 );
			}
			UnicodeString line;
			if( rows[i].archives > 1 )
				line.format( TheGameText->FETCH_OR_SUBSTITUTE( "GUI:GXModsRowCount", L"    %hs  (%d archives)" ).str(), rows[i].name.c_str(), rows[i].archives );
			else
				line.format( L"    %hs", rows[i].name.c_str() );
			GadgetListBoxAddEntryText( list, line, plain, -1, 0 );
			if( !rows[i].note.empty() )
			{
				line.format( L"        %hs", rows[i].note.c_str() );
				GadgetListBoxAddEntryText( list, line, dim, -1, 0 );
			}
		}
	}
}

	/// Build the MODS button in the main menu's parent window. Safe to call again: the old pointers are dropped first.
	inline void createButton( GameWindow *parent )
	{
		s_button = nullptr;
		if( parent == nullptr || TheWindowManager == nullptr )
			return;
		// EA's small main-menu button, 70x24 in the bottom-left corner of the 800x600 canvas (the update button owns the
		// bottom-right one and the version line the bottom centre).
		Int x = 0, y = 0, w = 0, h = 0;
		CodeGuiMapAuthoredRect( 8, 600 - 8 - 24, 8 + 70, 600 - 8, &x, &y, &w, &h );
		s_button = CodeGuiRetailButton( parent, x, y, w, h, "GXModsPanel:Button",
			TheGameText->FETCH_OR_SUBSTITUTE( "GUI:GXMods", L"MODS" ).str(),
			TheGameText->FETCH_OR_SUBSTITUTE( "TOOLTIP:GXMods", L"What this game loaded: the mod, its add-ons and the patches" ).str() );
	}

	/// Main menu shutdown: close the panel (a root window, it does not go with the menu) and destroy the button.
	inline void destroy( void )
	{
		closePanel();
		if( s_button != nullptr )
		{
			TheWindowManager->winDestroy( s_button );
			s_button = nullptr;
		}
	}

	/// A GBM_SELECTED on the main menu: TRUE when it was the MODS button (the panel opens).
	inline Bool handleSelected( GameWindow *control )
	{
		if( control == nullptr || control != s_button )
			return FALSE;
		openPanel();
		return TRUE;
	}

	inline Bool isOpen( void )
	{
		return s_panel != nullptr;
	}
}
