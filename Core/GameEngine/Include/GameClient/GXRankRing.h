// GeneralsX: the ring round the medal of the player HUD's economy row that fills up to the general's next rank, and the unit panel
// that moves into the corner where the old promotion gauge stood. Numbers and places only: pure, no engine types, tested
// stand-alone (ci/gxhudlist8_test.cpp). Used by GXSpectatorHud.inl.

#pragma once

#include <cmath>
#include <vector>

namespace GXRankRing
{

enum { FULL = 1000 };

/// How far from this rank's experience to the next one's, 0..FULL. No next rank (`next` <= 0): the ring is full.
inline int progress( int xp, int from, int next )
{
	if (next <= 0)
		return FULL;
	if (next <= from || xp <= from)
		return 0;
	if (xp >= next)
		return FULL;
	return (int)( (long long)( xp - from ) * FULL / ( next - from ) );
}

/// A stretch of one line of the ring with one strength (0..255); `done` = on the filled part.
struct Run { int x, y, w, alpha; bool done; };

/// The ring as wide as `size`, `thick` strong, filled clockwise from the top. Edges are smoothed; the whole ring is always there, the
/// part that is not filled as a track.
inline std::vector<Run> ring( int size, int thick, int part )
{
	std::vector<Run> runs;
	if (size < 4 || thick < 1)
		return runs;
	const float pi = 3.14159265f, c = (float)size * 0.5f, outer = c, inner = c - (float)thick;
	const float end = part >= FULL ? 10.0f : 2.0f * pi * (float)( part < 0 ? 0 : part ) / (float)FULL;
	enum { FINE = 4 };
	for (int y = 0; y < size; ++y)
		for (int x = 0; x < size; ++x)
		{
			int in = 0, filled = 0;
			for (int k = 0; k < FINE * FINE; ++k)
			{
				const float dx = (float)x + ( (float)( k % FINE ) + 0.5f ) / (float)FINE - c, dy = (float)y + ( (float)( k / FINE ) + 0.5f ) / (float)FINE - c;
				const float d = dx * dx + dy * dy;
				if (d > outer * outer || d < inner * inner)
					continue;
				++in;
				float a = std::atan2( dx, -dy );
				if (a < 0.0f)
					a += 2.0f * pi;
				if (a < end)
					++filled;
			}
			if (in == 0)
				continue;
			const Run r = { x, y, 1, 255 * in / ( FINE * FINE ), filled * 2 > in };
			if (!runs.empty() && runs.back().y == y && runs.back().x + runs.back().w == x && runs.back().alpha == r.alpha && runs.back().done == r.done)
				++runs.back().w;
			else
				runs.push_back( r );
		}
	return runs;
}

/// How far the unit box moves right to end where the gauge right of it ended; 0 when no gauge stands there.
inline int slide( int boxRight, int gaugeLeft, int gaugeRight )
{
	return gaugeLeft >= boxRight && gaugeRight > boxRight ? gaugeRight - boxRight : 0;
}

}
