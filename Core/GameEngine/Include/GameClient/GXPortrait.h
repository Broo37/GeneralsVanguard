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

// The generals' portraits a launcher put in the user's Textures folder (GXHud.ini PlayerPortraitLook, not 0): which part of
// the square picture a window shows. The game's layouts are made for 4:3 and stretch with the screen, so on a wide screen
// the old portraits get wide faces. Ours keep their shape: a window wider than high shows the picture's full width and
// leaves out a strip at the bottom (the hat stays), a window higher than wide leaves out a strip at each side.
//
// No engine types here, so tests/gx/portrait_core_test.cpp runs it alone.

#pragma once

#include <cstddef>
#include <cstring>

#include "Common/GXPackLists.h"

namespace GXPortrait
{

/// The part of the picture, 0..1. left > right shows it turned around.
struct Part { float left, top, right, bottom; };

/// A window never leaves out more than this of the picture's height; a still wider one stretches the rest.
const float LEAST_HEIGHT = 0.65f;

/// Is this texture file one of the portraits from the user's folder?
inline bool isOurs( const char *file )
{
	static const char OURS[] = "gxportrait_";
	if( file == nullptr )
		return false;
	for( int i = 0; OURS[ i ] != 0; ++i )
	{
		const char c = file[ i ];
		if( ( c >= 'A' && c <= 'Z' ? (char)( c - 'A' + 'a' ) : c ) != OURS[ i ] )
			return false;
	}
	return true;
}

/// The file of a general's other pose: "GXPortrait_armor.tga" and "_lost" make "GXPortrait_armor_lost.tga". A mod's
/// general may name his front picture for a loss and a win too; ours may have a picture for each. False, and an empty
/// name, when the file is not ours, has a pose already or does not fit.
inline bool posed( const char *file, const char *pose, char *out, size_t size )
{
	if( out == nullptr || size == 0 )
		return false;
	out[ 0 ] = 0;
	if( !isOurs( file ) || pose == nullptr )
		return false;
	const size_t OURS = 11;		// "GXPortrait_"
	const char *dot = std::strrchr( file, '.' );
	if( dot == nullptr || std::strchr( file + OURS, '_' ) != nullptr )
		return false;
	const size_t stem = (size_t)( dot - file ), add = std::strlen( pose ), end = std::strlen( dot );
	if( stem + add + end + 1 > size )
		return false;
	std::memcpy( out, file, stem );
	std::memcpy( out + stem, pose, add );
	std::memcpy( out + stem + add, dot, end + 1 );
	return true;
}

/// What a window of this size shows of a square picture; turned = the general looks the other way.
inline Part partFor( int width, int height, bool turned )
{
	Part p = { 0.0f, 0.0f, 1.0f, 1.0f };
	if( width > 0 && height > 0 )
	{
		if( width >= height )
		{
			p.bottom = (float)height / (float)width;
			if( p.bottom < LEAST_HEIGHT )
				p.bottom = LEAST_HEIGHT;
		}
		else
		{
			const float out = ( 1.0f - (float)width / (float)height ) / 2.0f;
			p.left = out;
			p.right = 1.0f - out;
		}
	}
	if( turned )
	{
		const float left = p.left;
		p.left = p.right;
		p.right = left;
	}
	return p;
}

/// Two portraits beside each other on the Challenge win and loss screen (GXHud.ini PlayerBothGenerals).
struct Pair { int left, right, top, width, height; };

/// Both as large as the one portrait of the game's layout, around its middle. Smaller when the two would take more than nine
/// tenths of the screen's width, the part inside the screen's own frame.
inline Pair pairFor( int x, int y, int width, int height, int screenWidth )
{
	Pair p = { x, x, y, width, height };
	const int room = screenWidth * 9 / 10;
	int gap = width / 16;
	if( width > 0 && 2 * width + gap > room )
	{
		p.width = room * 16 / 33;		// two and a sixteenth between them
		p.height = (int)( (float)height * (float)p.width / (float)width );
		p.top = y + ( height - p.height ) / 2;
		gap = p.width / 16;
	}
	p.left = x + width / 2 - gap / 2 - p.width;
	p.right = p.left + p.width + gap;
	return p;
}

/// Which way the general looks or points in his picture for a loss or a win: -1 to the left, 1 to the right, 0 at the viewer.
/// By the name of the game's image (ChallengeMode.ini); our remakes keep the poses. A mod's own generals, and ones it has other
/// pictures of, are in its gxlists.txt ([PortraitFacing], Common/GXPackLists.h).
inline int facing( const char *image, bool lost )
{
	static const struct { const char *general; signed char lost, won; } GENERALS[] =
	{
		{ "PAAirGen_", 1, -1 }, { "PALaserGen_", 1, 0 }, { "PNTankGen_", -1, -1 }, { "PNInfantryGen_", 0, -1 }, { "PNNukeGen_", -1, 0 },
		{ "PNBossGen_", -1, 0 }, { "PUThraxGen_", -1, 0 }, { "PUDemolGen_", -1, -1 }, { "PUStealth_", -1, -1 },
	};
	if( const GXPackLists::Entry *line = GXPackLists::lists().find( GXPackLists::PORTRAIT_FACING, image ) )
	{
		const char *word = line->values[ lost || line->values.size() < 2 ? 0 : 1 ].c_str();
		if( GXPackLists::same( word, "Left" ) )
			return -1;
		if( GXPackLists::same( word, "Right" ) )
			return 1;
		if( GXPackLists::same( word, "Front" ) )
			return 0;
	}
	if( image != nullptr )
		for( size_t i = 0; i < sizeof( GENERALS ) / sizeof( GENERALS[ 0 ] ); ++i )
			if( std::strncmp( image, GENERALS[ i ].general, std::strlen( GENERALS[ i ].general ) ) == 0 )
				return lost ? GENERALS[ i ].lost : GENERALS[ i ].won;
	return 0;
}

/// Turn the picture around, so the general looks at the other one and not out of the screen?
inline bool turnedFor( int faces, bool standsLeft )
{
	return faces == ( standsLeft ? -1 : 1 );
}

} // namespace GXPortrait
