/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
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

// Which of the game's images show a picture from the user's Textures folder, where a launcher puts them (GXHud.ini PlayerLogoLook,
// PlayerGeneralLook, PlayerMedalLook, PlayerPortraitLook): the plain game's images by name, and a mod's own from its gxlists.txt
// (Common/GXPackLists.h). ImageCollection::gxLogoLook points the images at the files.
//
// No engine types here, so tests/gx/user_pictures_test.cpp runs it alone.

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "Common/GXPackLists.h"

namespace GXUserPictures
{

enum Group { LOGOS, GENERALS, MEDALS, PORTRAITS };

const float MAX_SIDE = 8192.0f;

/// An image, the user's file for it, that square file's side and the empty edge around the picture in it
struct Picture { std::string image, file; int side, edge; };

/// A file's name alone, not a path
inline bool isFileName( const std::string &file )
{
	return !file.empty() && file.find_first_of( "/\\:" ) == std::string::npos;
}

/// "file side edge" of a pack's line (no edge: 0). False = not understood
inline bool pictureOf( const GXPackLists::Entry &line, Picture &out )
{
	float number[ 2 ] = { 0.0f, 0.0f };
	if( line.values.empty() || !isFileName( line.values[ 0 ] ) || line.numbers( number, 2 ) < 1 || number[ 0 ] > MAX_SIDE || number[ 1 ] > MAX_SIDE )
		return false;
	out.image = line.name;
	out.file = line.values[ 0 ];
	out.side = static_cast<int>( number[ 0 ] );
	out.edge = static_cast<int>( number[ 1 ] );
	return out.side > 2 * out.edge;
}

/// The engine's own pictures a pack's list says nothing about, then the list's
inline std::vector<Picture> withList( const std::vector<Picture> &own, GXPackLists::Section section )
{
	const GXPackLists::Lists &lists = GXPackLists::lists();
	std::vector<Picture> out;
	Picture p;
	for( const Picture &mine : own )
	{
		const GXPackLists::Entry *line = lists.exact( section, mine.image.c_str() );
		if( line == nullptr || ( !line->has( "None" ) && !pictureOf( *line, p ) ) )
			out.push_back( mine );
	}
	for( const GXPackLists::Entry &line : lists.of[ section ] )
		if( !line.has( "None" ) && pictureOf( line, p ) )
			out.push_back( p );
	return out;
}

/// Three images of a medal: plain, under the mouse, picked
inline void addMedal( std::vector<Picture> &out, const std::string &image, const std::string &general )
{
	static const struct { const char *image, *file; } STATES[] = { { "_slvr", "" }, { "_blue", "_over" }, { "_orng", "_picked" } };
	for( const auto &state : STATES )
		out.push_back( { image + state.image, "GXMedal_" + general + state.file + ".tga", 128, 16 } );
}

inline std::vector<Picture> medals()
{
	// Not here: USAGeneral, ChinaGeneral and GLAGeneral. They are the medals of the plain sides, and there are pictures of generals
	// only. A mod that gives them to a general says so in its list.
	static const struct { const char *image, *general; } OWN[] =
	{
		{ "AirGeneral", "airforce" }, { "LaserGeneral", "laser" }, { "SuperWGeneral", "superweapon" }, { "TankGeneral", "tank" },
		{ "InfantryGeneral", "infantry" }, { "NukeGeneral", "nuke" }, { "ToxinGeneral", "toxin" }, { "DemoGeneral", "demolition" },
		{ "StealthGeneral", "stealth" },
	};
	const GXPackLists::Lists &lists = GXPackLists::lists();
	std::vector<Picture> out;
	for( const auto &medal : OWN )
	{
		const GXPackLists::Entry *line = lists.exact( GXPackLists::MEDAL_PICTURES, medal.image );
		if( line == nullptr || !isFileName( line->values[ 0 ] ) )
			addMedal( out, medal.image, medal.general );
	}
	for( const GXPackLists::Entry &line : lists.of[ GXPackLists::MEDAL_PICTURES ] )
		if( !line.has( "None" ) && isFileName( line.values[ 0 ] ) )
			addMedal( out, line.name, line.values[ 0 ] );
	return out;
}

inline std::vector<Picture> portraits()
{
	static const struct { const char *image, *general; } OWN[] =
	{
		{ "PAAirGen", "airforce" }, { "PALaserGen", "laser" }, { "PASuperwpnGen", "superweapon" }, { "PNTankGen", "tank" },
		{ "PNInfantryGen", "infantry" }, { "PNNukeGen", "nuke" }, { "PNBossGen", "special" }, { "PUThraxGen", "toxin" },
		{ "PUDemolGen", "demolition" }, { "PUStealth", "stealth" },
	};
	static const struct { const char *image, *file; int side; } POSES[] =
		{ { "", "", 1024 }, { "_S", "_small", 512 }, { "_L", "_lost", 1024 }, { "_W", "_won", 1024 } };
	std::vector<Picture> own;
	for( const auto &portrait : OWN )
		for( const auto &pose : POSES )
			own.push_back( { std::string( portrait.image ) + pose.image, std::string( "GXPortrait_" ) + portrait.general + pose.file + ".tga", pose.side, 0 } );
	return withList( own, GXPackLists::PORTRAIT_PICTURES );
}

/// The images of a group and their files. An image the game does not have, or a file the user does not have, is for the caller to skip.
inline std::vector<Picture> picturesOf( Group group )
{
	switch( group )
	{
		case LOGOS:
			return withList( { { "SAFactionLogoLg_US", "GXLogoSmall_usa.tga", 128, 16 }, { "SNFactionLogoLg_China", "GXLogoSmall_china.tga", 128, 16 },
				{ "SUFactionLogoLg_GLA", "GXLogoSmall_gla.tga", 128, 16 } }, GXPackLists::LOGO_PICTURES );
		case GENERALS:
			return withList( { { "GameinfoAMRCA", "GXGeneral_usa.tga", 128, 16 }, { "GameinfoCHINA", "GXGeneral_china.tga", 128, 16 },
				{ "GameinfoGLA", "GXGeneral_gla.tga", 128, 16 } }, GXPackLists::GENERAL_PICTURES );
		case MEDALS:
			return medals();
		case PORTRAITS:
			return portraits();
	}
	return std::vector<Picture>();
}

} // namespace GXUserPictures
