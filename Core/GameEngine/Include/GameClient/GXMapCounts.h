/*
**	GeneralsX: what is on a map. One line in <user data>/GXHud.ini:
**
**	  MapCounts = 1     a map's picture in the menus says how many supply places and tech buildings the map has
**	                    (also without the line); 0 is the game as it was.
**
**	The game already marks each of them on the picture. The strip at the picture's bottom adds the two numbers, so a map
**	can be judged without counting small marks. The numbers are the ones the game keeps for the marks (MapCache.ini), so
**	a mod's own buildings count as soon as the game marks them.
**
**	This header is pure (no engine types): tests/gx/map_counts_test.cpp compiles it alone. The engine side is
**	gxDrawMapCounts in W3DControlBar.cpp (W3DDrawMapPreview).
*/

#pragma once

#include <cstdio>

namespace GXMapCounts
{

const int CHARS = 8;		// room for a number's text
const int MOST = 99;		// a larger number is written as "99+"
const int PAD = 4;			// pixels round the strip's content
const int GAP = 3;			// pixels between a mark and its number
const int APART = 12;		// pixels between the two pairs

/// A number as the strip writes it.
inline void text( int count, char out[ CHARS ] )
{
	if (count < 0)
		count = 0;
	if (count > MOST)
		snprintf( out, CHARS, "%d+", MOST );
	else
		snprintf( out, CHARS, "%d", count );
}

/// Is there anything to say? A map with neither (most mission maps before they were cached) gets no strip.
inline bool shown( bool on, int supply, int tech )
{
	return on && (supply > 0 || tech > 0);
}

struct Strip
{
	int top, height;						// the dark strip, over the picture's whole width
	int markSize;								// both marks are squares of this size
	int supplyMarkX, supplyTextX;	// from the picture's left edge
	int techMarkX, techTextX;
	int markY, textY;						// from the picture's top edge
	bool fits;									// false: the picture is too small, draw nothing
};

/// Where everything goes in a picture of width x height, with a font of textHeight and the two numbers' widths.
inline Strip layout( int width, int height, int textHeight, int supplyTextWidth, int techTextWidth )
{
	Strip s;
	s.markSize = textHeight;
	s.height = textHeight + 2 * PAD;
	s.top = height - s.height;
	s.markY = s.top + PAD;
	s.textY = s.top + PAD;
	s.supplyMarkX = PAD;
	s.supplyTextX = s.supplyMarkX + s.markSize + GAP;
	s.techMarkX = s.supplyTextX + supplyTextWidth + APART;
	s.techTextX = s.techMarkX + s.markSize + GAP;
	s.fits = textHeight > 0 && s.top >= 0 && s.techTextX + techTextWidth + PAD <= width && s.height * 3 <= height;
	return s;
}

}	// namespace GXMapCounts
