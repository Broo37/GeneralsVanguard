// GeneralsX: where the whole faction girl stands (GXGirl.h's BUDDY card: the girl above the command bar with her
// speech bubble). The spoken mission lines end on the same height she stands on, and a map may type its caption
// anywhere, so her group (girl, bubble, report card) steps up and stands above any words it would lie on.
// Nothing of the engine is included here: the rules are tested alone (tests/gx/girl_place_test.cpp).

#pragma once

namespace GXGirlPlace
{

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

/// How many pixels the group has to stand higher than its home so that it lies on none of the taken boxes, with
/// `gap` pixels of air under it. Never above `topLimit`: when there is no room she goes as high as she may.
inline int liftFor( const Box &home, const Box *taken, int count, int gap, int topLimit )
{
	Box at = home;
	// every pass moves her above one more box; a box she already stands above can not take her back down
	for (int pass = 0; pass <= count; ++pass)
	{
		bool moved = false;
		for (int i = 0; i < count; ++i)
			if (meets( at, taken[i] ))
			{
				at.y = taken[i].y - gap - at.h;
				moved = true;
			}
		if (!moved)
			break;
	}
	if (at.y < topLimit)
		at.y = topLimit;
	const int lift = home.y - at.y;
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

}	// namespace GXGirlPlace
