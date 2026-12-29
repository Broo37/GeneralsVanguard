// GeneralsX: the unit box while units of several kinds are selected: one picture a kind, with its count. How many rows and
// columns, and where each one stands: pure, no engine types, tested stand-alone (ci/gxhudlist4_test.cpp). Drawn by
// GXHudPicks.inl. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0).
// Below that the other look of the box: a small picture a unit, in pages, as StarCraft has it (ci/gxhudlist9_test.cpp).

#pragma once

namespace GXPickTypes
{

enum { MOST = 9 };			///< pictures in the box; with more kinds the last place tells how many are left

struct Grid { int cols, rows; };

/// Two by two, or three by three: as many rows as columns keeps the pictures in the box's own shape, so none is squashed,
/// and they stay where they are when a kind leaves.
inline Grid grid( int kinds )
{
	const int side = kinds > 4 ? 3 : 2;
	const Grid g = { side, side };
	return g;
}

struct Place { int x, y, w, h; };

/// The place of picture `i`. The box is filled to its last pixel, with `gap` between two.
inline Place place( const Grid &g, int i, int x, int y, int w, int h, int gap )
{
	const int col = i % g.cols, row = i / g.cols;
	const int x0 = x + ( w + gap ) * col / g.cols, x1 = x + ( w + gap ) * ( col + 1 ) / g.cols - gap;
	const int y0 = y + ( h + gap ) * row / g.rows, y1 = y + ( h + gap ) * ( row + 1 ) / g.rows - gap;
	const Place p = { x0, y0, x1 - x0, y1 - y0 };
	return p;
}

/// Pictures drawn for `kinds`: all of them, or MOST - 1 and a "+N".
inline int shown( int kinds ) { return kinds <= MOST ? kinds : MOST - 1; }

/// Does this unit leave the selection? A plain click keeps only the clicked kind, with Shift that kind goes.
inline bool leaves( bool sameKind, bool shift ) { return sameKind == shift; }

// ---- pages -------------------------------------------------------------------------------------------------------------

/// Kinds on one page: all of them, or MOST - 1 beside the picture that turns the page.
inline int kindsPerPage( int kinds ) { return shown( kinds ); }

inline int pages( int things, int perPage ) { return perPage < 1 || things <= perPage ? 1 : ( things + perPage - 1 ) / perPage; }

/// A page that is there, whatever was asked: units die while a late page is open.
inline int pageOf( int page, int all ) { return page < 0 ? 0 : page >= all ? ( all > 0 ? all - 1 : 0 ) : page; }

/// One further, and round to the first one again.
inline int nextPage( int page, int all ) { return all < 2 ? 0 : ( page + 1 ) % all; }

// ---- a picture a unit --------------------------------------------------------------------------------------------------

enum { MIN_COLS = 4, MAX_COLS = 6, NARROWEST = 30 };		///< a picture is never narrower than NARROWEST pixels, if three columns fit

struct Units
{
	int cols, rows, pages;
	int x, y, cellW, cellH, gap;		///< x: where the pictures start, right of the page numbers
	int tabX, tabW, tabH;						///< tabW 0 = one page, no numbers

	int perPage() const { return cols * rows; }
	Place cell( int i ) const { const Place p = { x + ( i % cols ) * ( cellW + gap ), y + ( i / cols ) * ( cellH + gap ), cellW, cellH }; return p; }
	Place tab( int i ) const { const Place p = { tabX, y + i * ( tabH + gap ), tabW, tabH }; return p; }
};

/// The pictures of `count` units in a box: as big as they can be with every unit on one page (5 to 4, as the buttons are),
/// and at the smallest size with pages, whose numbers stand in a column of `tabW` at the left.
inline Units units( int count, int x, int y, int w, int h, int gap, int tabW, int tabH )
{
	Units u = { 1, 1, 1, x, y, 1, 1, gap, x, 0, 0 };
	int most = MAX_COLS;
	while (most > 3 && ( w - tabW - gap * most ) / most < NARROWEST)
		--most;
	const int least = most < MIN_COLS ? most : (int)MIN_COLS;
	for (int cols = least; ; ++cols)
	{
		const bool paged = cols > most;
		const int across = paged ? most : cols, left = paged ? tabW + gap : 0;
		u.cols = across;
		u.x = x + left;
		u.cellW = ( w - left - gap * ( across - 1 ) ) / across;
		if (u.cellW < 1)
			u.cellW = 1;
		u.cellH = u.cellW * 4 / 5;
		if (u.cellH < 1)
			u.cellH = 1;
		u.rows = ( h + gap ) / ( u.cellH + gap );
		if (u.rows < 1)
			u.rows = 1;
		u.pages = GXPickTypes::pages( count, u.perPage() );
		if (paged)
		{
			u.tabW = tabW;
			u.tabH = ( h + gap ) / u.pages - gap;
			if (u.tabH > tabH)
				u.tabH = tabH;
			if (u.tabH < 1)
				u.tabH = 1;
			return u;
		}
		if (u.pages == 1)
			return u;
	}
}

enum Click { ONLY_THIS, ONLY_KIND, DROP_THIS, DROP_KIND };

/// StarCraft's own: a click keeps one unit, Ctrl means its whole kind, Shift takes out instead of keeping.
inline Click click( bool ctrl, bool shift ) { return shift ? ( ctrl ? DROP_KIND : DROP_THIS ) : ( ctrl ? ONLY_KIND : ONLY_THIS ); }

/// Does a selected unit leave on this click?
inline bool goes( Click c, bool sameUnit, bool sameKind )
{
	switch (c)
	{
		case ONLY_THIS: return !sameUnit;
		case ONLY_KIND: return !sameKind;
		case DROP_THIS: return sameUnit;
		default: return sameKind;
	}
}

}
