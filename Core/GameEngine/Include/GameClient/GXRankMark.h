// GeneralsX: which insignia the HUD draws for a general's rank level. One gold star per level made a long row on a
// data set with many levels (ten in Shockwave Chaos); a short ladder of marks reads at a glance and keeps its width.
// Pure arithmetic, no engine types, so it is tested stand-alone. Display only: nothing here touches the simulation.

#pragma once

namespace GXRankMark
{

enum Kind { STRIPES, BARS, STARS, TOP };		///< low to high; TOP is three stars in a frame

struct Mark
{
	Kind kind;
	int count;		///< 1..3 marks of that kind; 0: no rank, nothing is drawn
};

/// The mark for `level` (1 = the first rank) on a ladder of `levels` ranks. The ladder has nine steps - one to three
/// stripes, bars, stars - and a tenth, the top mark, for a data set with ten levels or more. Fewer levels are spread
/// evenly over it and end on three stars; more than ten share steps (the level number beside the mark tells them apart).
inline Mark mark( int level, int levels )
{
	Mark m = { STRIPES, 0 };
	if (level <= 0)
		return m;
	if (levels < level)
		levels = level;
	const int top = levels >= 10 ? 9 : 8;
	const int step = levels <= 1 ? top : ((level - 1) * top * 2 + (levels - 1)) / (2 * (levels - 1));
	if (step >= 9)
	{
		m.kind = TOP;
		m.count = 3;
		return m;
	}
	m.kind = (Kind)(step / 3);
	m.count = step % 3 + 1;
	return m;
}

/// The mark's width in glyph slots: stripes stack and bars stand inside one slot, stars sit side by side.
inline int slots( Mark m )
{
	if (m.count <= 0)
		return 0;
	return (m.kind == STRIPES || m.kind == BARS) ? 1 : m.count;
}

}
