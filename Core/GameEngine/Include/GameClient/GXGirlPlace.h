// GeneralsX: where the whole faction girl stands (GXGirl.h's BUDDY card: the girl above the command bar with her
// speech bubble). The spoken mission lines end on the same height she stands on, and a map may type its caption
// anywhere, so her group (girl, bubble, report card) steps up and stands above any words one of its parts would lie on.
// Nothing of the engine is included here: the rules are tested alone (tests/gx/girl_place_test.cpp).

#pragma once

#include "GameClient/GXStrikeWarn.h"		// valueOf and sameWord: GXGirl.ini is read the same way

namespace GXGirlPlace
{

/// Where she stands. GXGirl.ini "Place = Right" (the free corner between the command bar and the unit box), "Left"
/// (between the minimap and the command bar) or "Bar" (above the command bar, left of the side bar).
/// Without the line, or with a word that is none of the three: Right (the user's pick, 2027-01-02). A bar that
/// leaves no corner free puts her above the bar.
enum Place { P_BAR, P_RIGHT, P_LEFT };

inline Place placeIn( const char *text )
{
	for (const char *line = text; line != nullptr && *line != 0; )
	{
		if (const char *value = GXStrikeWarn::valueOf( line, "place" ))
		{
			if (GXStrikeWarn::sameWord( value, "bar" ) || *value == '0')
				return P_BAR;
			if (GXStrikeWarn::sameWord( value, "left" ) || *value == '2')
				return P_LEFT;
			return P_RIGHT;		// the first line of the key counts
		}
		while (*line != 0 && *line != '\n')
			++line;
		if (*line == '\n')
			++line;
	}
	return P_RIGHT;
}

struct Box
{
	int x, y, w, h;
};

/// How long words that are no longer drawn still count as there. Two spoken lines in a row leave a short hole
/// between them; she waits it out instead of stepping down and up again.
enum { HOLD_MS = 700 };

inline bool meets( const Box &a, const Box &b )
{
	if (a.w <= 0 || a.h <= 0 || b.w <= 0 || b.h <= 0)
		return false;
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

/// Her group is up to three boxes that move as one: the girl, her bubble, her report card.
enum { MAX_PARTS = 3 };

/// How many pixels the group has to stand higher than its home so that none of its parts lies on a taken box, with
/// `gap` pixels of air under the part that met it. Each part is asked alone: words that pass under the bubble and
/// end before the girl move nobody. Never above `topLimit`: when there is no room she goes as high as she may.
inline int liftFor( const Box *parts, int partCount, const Box *taken, int count, int gap, int topLimit )
{
	int lift = 0;
	// every pass lifts her clear of one more meeting; the lift only grows, so a box she left stays left
	for (int pass = 0; pass < partCount * count + 1; ++pass)
	{
		bool moved = false;
		for (int i = 0; i < count; ++i)
			for (int p = 0; p < partCount; ++p)
			{
				Box at = parts[p];
				at.y -= lift;
				if (meets( at, taken[i] ))
				{
					lift += at.y + at.h - (taken[i].y - gap);
					moved = true;
				}
			}
		if (!moved)
			break;
	}
	int top = 0;
	for (int p = 0; p < partCount; ++p)
		if (p == 0 || parts[p].y < top)
			top = parts[p].y;
	if (partCount > 0 && top - lift < topLimit)
		lift = top - topLimit;
	return lift > 0 ? lift : 0;
}

/// One step of her slide: from `now` towards `want`, at most `step` pixels.
inline int ease( int now, int want, int step )
{
	if (step < 1)
		step = 1;
	if (now < want)
		return want - now <= step ? want : now + step;
	if (now > want)
		return now - want <= step ? want : now - step;
	return now;
}

/// The pixels of one slide step after `elapsedMs`: the whole screen height in about 0.8 s.
inline int stepFor( unsigned elapsedMs, int screenH )
{
	if (elapsedMs > 100)
		elapsedMs = 100;		// a hitch is no jump
	const int step = (int)( (long long)elapsedMs * screenH / 800 );
	return step < 1 ? 1 : step;
}

/// Whether words last drawn at `drawnMs` still count at `nowMs` (wall clock, wraps like timeGetTime).
inline bool stillThere( unsigned nowMs, unsigned drawnMs )
{
	return nowMs - drawnMs < (unsigned)HOLD_MS;
}

/// Her spot in a free corner of the bar: the pixels from `gapLeft` to `gapRight` are free down to the screen's
/// lower edge. `size` is how large she is above the bar; here she may be a little smaller, never under two thirds.
/// She stands in the middle of the whole corner. `hang`: so many pixels at the corner's right end have something
/// hanging over them at the height of her words (the faction crest over the unit box): she stands under it, her
/// bubble and report end before it. `wordPad`: the air her words keep to the corner's ends; under 0 = `pad`.
struct Corner
{
	bool fits;
	Box girl;
	int left, right;		///< her bubble and report stay between these
};

inline Corner cornerFor( int gapLeft, int gapRight, int screenH, int size, int pad, int hang = 0, int wordPad = -1 )
{
	Corner c;
	c.fits = false;
	c.girl.x = c.girl.y = c.girl.w = c.girl.h = 0;
	if (wordPad < 0)
		wordPad = pad;
	if (hang < 0)
		hang = 0;
	c.left = gapLeft + wordPad;
	c.right = gapRight - hang - wordPad;
	const int room = gapRight - gapLeft - 2 * pad;
	if (size <= 0 || room * 3 < size * 2 || c.right <= c.left)
		return c;
	const int s = room < size ? room : size;
	c.fits = true;
	c.girl.w = c.girl.h = s;
	c.girl.x = gapLeft + pad + (room - s) / 2;
	c.girl.y = screenH - pad - s;
	return c;
}

/// Where a box `w` wide goes that is centred over her but stays inside the corner; wider than the corner, it keeps
/// the corner's outer edge (`outerRight`: the corner is the right one) and hangs over the map on the other side.
inline int overHer( const Corner &c, int w, bool outerRight )
{
	int x = c.girl.x + c.girl.w / 2 - w / 2;
	if (c.right - c.left < w)
		return outerRight ? c.right - w : c.left;
	if (x < c.left)
		x = c.left;
	if (x + w > c.right)
		x = c.right - w;
	return x;
}

}	// namespace GXGirlPlace
