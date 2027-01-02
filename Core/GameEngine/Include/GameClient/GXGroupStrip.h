/*
**	GeneralsX: the control groups in a strip at the left edge, a row for each group that still has living units. These
**	are its rules: the rows' order, whose picture stands for a group, the health bar, when a group is in a fight, and how
**	large the rows are in the room there is. The drawing and the mouse are GXGroupStrip.inl (the player HUD).
**	The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0); the code is our own.
**
**	This header is pure (no engine types): tests/gx/group_strip_test.cpp compiles it alone.
*/

#pragma once

namespace GXGroupStrip
{

enum
{
	GROUPS = 10,						///< the game's hotkey squads, 0 to 9
	KINDS = 24,							///< kinds of units told apart in one group; what comes after these is counted, but gets no picture
	FIGHT_SECONDS = 3				///< so long a hit or a shot keeps the group in the fight
};

/// The group on the n-th place: as the keys lie on the keyboard, 1 to 9 and then 0.
inline int groupAt( int place ) { return (place + 1) % GROUPS; }

struct Kind
{
	int count;
	int cost;
};

/// Whose picture stands for the group: the kind there is most of, the dearer one of equals, else the first. -1 = none.
inline int bestKind( const Kind *kinds, int n )
{
	int best = -1;
	for (int i = 0; i < n; ++i)
		if (best < 0 || kinds[i].count > kinds[best].count
				|| (kinds[i].count == kinds[best].count && kinds[i].cost > kinds[best].cost))
			best = i;
	return best;
}

/// All health together of all full health together, in thousandths.
inline int share( float now, float full )
{
	if (full <= 0.0f || now >= full)
		return 1000;
	return now <= 0.0f ? 0 : (int)(now / full * 1000.0f + 0.5f);
}

enum Colour { GREEN, AMBER, RED };

inline Colour healthColour( int thousandths ) { return thousandths > 600 ? GREEN : thousandths > 300 ? AMBER : RED; }

/// The lit part of a bar `wide` pixels long; a living group never has an empty one.
inline int barPixels( int thousandths, int wide )
{
	const int lit = (int)((long long)wide * thousandths / 1000);
	return lit > 0 ? lit : 1;
}

/// Was `then` within the last `span` frames? 0 and 0xffffffff are the engine's "never"; a later frame is another match's.
inline bool recent( unsigned now, unsigned then, unsigned span )
{
	return then != 0 && then != 0xffffffffu && then <= now && now - then < span;
}

enum Fight { CALM, FIRING, HIT };

inline Fight fight( bool hit, bool fired ) { return hit ? HIT : fired ? FIRING : CALM; }

/// A calm blink, once a second, between two strengths.
inline int pulse( unsigned ms, int least, int most )
{
	const int t = (int)(ms % 1000u);
	return least + (most - least) * (t < 500 ? t : 1000 - t) / 500;
}

enum Mark
{
	PLAIN,
	AMONG,									///< all of it is selected, and others too
	SELECTED								///< it is what is selected
};

/// `can`: members that can be selected now, `are`: those that are, `all`: everything selected.
inline Mark mark( int can, int are, int all )
{
	return can <= 0 || are < can ? PLAIN : all > are ? AMONG : SELECTED;
}

enum Act { SELECT, SELECT_VIEW, ADD };

/// What a click does. Shift twice is the add key twice: the game itself moves the camera then.
inline Act act( bool twice, bool shift ) { return shift ? ADD : twice ? SELECT_VIEW : SELECT; }

/// The height the strip may use.
struct Span
{
	int top, bottom;
};

/// Something that hangs from the top: the strip starts under it.
inline Span under( Span s, int y1, int gap )
{
	if (y1 + gap > s.top)
		s.top = y1 + gap;
	return s;
}

/// Something anywhere: the strip takes the larger part that is left over or under it.
inline Span keepOff( Span s, int y0, int y1, int gap )
{
	if (y1 + gap <= s.top || y0 - gap >= s.bottom)
		return s;
	if ((y0 - gap) - s.top > s.bottom - (y1 + gap))
		s.bottom = y0 - gap;
	else
		s.top = y1 + gap;
	return s;
}

struct Layout
{
	int shown, more;				///< rows drawn, groups left out
	int rowH, gap, tagH;
	int font;								///< text height in the HUD's 1080p pixels
	int top;
	int rowY( int i ) const { return top + i * (rowH + gap); }
	int tagY() const { return rowY( shown ); }
};

/// `rows` rows standing on the span's foot: as large as all of them fit, and at the smallest size only as many as fit,
/// with a line for "+2". `scale`: pixels for one of the HUD's 1080p pixels. shown and more both 0: no room at all.
inline Layout layout( int rows, Span s, double scale )
{
	static const int heights[5] = { 44, 38, 32, 27, 22 };
	static const int fonts[5] = { 17, 16, 14, 12, 11 };
	Layout l;
	l.shown = l.more = 0;
	l.gap = (int)(3.0 * scale + 0.5);
	if (l.gap < 2)
		l.gap = 2;
	l.tagH = (int)(18.0 * scale + 0.5);
	l.rowH = 0;
	l.font = fonts[0];
	l.top = s.bottom;
	const int room = s.bottom - s.top;
	if (rows <= 0 || room <= 0)
		return l;
	for (int i = 0; i < 5; ++i)
	{
		l.rowH = (int)(heights[i] * scale + 0.5);
		l.font = fonts[i];
		const int need = rows * l.rowH + (rows - 1) * l.gap;
		if (need <= room)
		{
			l.shown = rows;
			l.top = s.bottom - need;
			return l;
		}
	}
	if (room < l.tagH)
		return l;
	l.shown = (room - l.tagH) / (l.rowH + l.gap);
	if (l.shown > rows - 1)
		l.shown = rows - 1;
	l.more = rows - l.shown;
	l.top = s.bottom - l.tagH - l.shown * (l.rowH + l.gap);
	return l;
}

}	// namespace GXGroupStrip
