/*
**	GeneralsX: a box for what the game says in words. Two kinds of lines were bare text on the battlefield: the typed
**	mission caption (InGameUI::militarySubtitle) and the spoken line at the bottom (Common/GXSubtitle.h, which had a
**	plain dark strip). Both get the same plate: a dark body with a thin frame, a coloured bar at the left, a small tag on
**	top that says who speaks, and a corner mark. Screen only. GXHud.ini "SubtitleBox = 0": as before.
**
**	This header is pure (no engine types): tests/gx/subtitle_box_test.cpp compiles it alone.
*/

#pragma once

namespace GXSubtitleBoxRule
{

enum Who
{
	RADIO,			///< a spoken mission line
	EVA,				///< the base computer
	CAPTION,		///< the typed mission caption
	WHOS
};

struct Box
{
	int x, y, w, h;
};

struct Plate
{
	Box body;			///< the dark plate
	Box bar;			///< the coloured bar inside its left edge
	Box tag;			///< the small name plate standing on the body's top left
	Box cornerH;	///< the corner mark at the bottom right, its lying half
	Box cornerV;	///< and its standing half
};

struct Rgb
{
	int r, g, b;
};

inline const wchar_t *tagWords( Who who )
{
	return who == EVA ? L"EVA" : who == CAPTION ? L"TRANSMISSION" : L"RADIO";
}

/// The bar and tag colour of a speaker. The typed caption brings its own (the mod's caption colour).
inline Rgb accent( Who who )
{
	const Rgb eva = { 104, 178, 248 };
	const Rgb radio = { 244, 184, 64 };
	return who == EVA ? eva : radio;
}

/// A colour part under the line's own fade: alpha 0..255, share 0..255.
inline int faded( int alpha, int share )
{
	if (alpha < 0)
		alpha = 0;
	if (alpha > 255)
		alpha = 255;
	return alpha * share / 255;
}

/// The size of the tag's letters for a line whose letters are `unit` high.
inline int tagPx( int unit )
{
	const int px = unit * 2 / 3;
	return px < 9 ? 9 : px;
}

/// How much room the tag takes above a body.
inline int tagHeight( int unit )
{
	return tagPx( unit ) + tagPx( unit ) / 2 + 2;
}

/// The body round a text: `unit` at each side, half of it above and below.
inline Box around( int textX, int textY, int textW, int textH, int unit )
{
	const Box b = { textX - unit, textY - unit / 2, textW + unit * 2, textH + (unit / 2) * 2 };
	return b;
}

/// Every part of the plate for a body. tagTextW: how wide the tag's word is drawn.
inline Plate plate( const Box &body, int unit, int tagTextW )
{
	Plate p;
	p.body = body;
	int barW = unit / 5;
	if (barW < 2)
		barW = 2;
	p.bar.x = body.x;
	p.bar.y = body.y;
	p.bar.w = barW;
	p.bar.h = body.h;
	p.tag.h = tagHeight( unit );
	p.tag.w = tagTextW + tagPx( unit );
	p.tag.x = body.x;
	p.tag.y = body.y - p.tag.h;
	int arm = unit / 2;
	if (arm < 4)
		arm = 4;
	if (arm > body.h)
		arm = body.h;
	if (arm > body.w)
		arm = body.w;
	const int thick = 2;
	p.cornerH.x = body.x + body.w - arm;
	p.cornerH.y = body.y + body.h - thick;
	p.cornerH.w = arm;
	p.cornerH.h = thick;
	p.cornerV.x = body.x + body.w - thick;
	p.cornerV.y = body.y + body.h - arm;
	p.cornerV.w = thick;
	p.cornerV.h = arm;
	return p;
}

}	// namespace GXSubtitleBoxRule
