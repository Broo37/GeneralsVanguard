// GeneralsX: the symbols on the build tabs in place of their words: a house, a soldier beside a tank, a jet. They come as runs of
// pixels with smoothed edges, so they lie on any ground. The soldier, the tank and the jet are the select buttons' own shapes
// (GXSelectKeys.h), the house is here. Pure, no engine types, tested stand-alone (ci/gxhudlist10_test.cpp). Drawn by
// GXBuildTabs.inl; GXHud.ini "BuildTabs = 1" brings the words back.

#pragma once

#include "GameClient/GXBuildTabs.h"
#include "GameClient/GXSelectKeys.h"

#include <vector>

namespace GXTabSymbols
{

struct Run { int x, y, w, alpha; };		///< alpha 1 to 255

inline const GXSelectKeys::Shape *house( int &count )
{
	static const GXSelectKeys::Shape s[] =
	{
		{ 0, 4, { 46, 9, 51, 9, 51, 20, 46, 17 } },
		{ 0, 3, { 13, 25, 36, 7, 59, 25 } },
		{ 0, 4, { 19, 26.5f, 53, 26.5f, 53, 43, 19, 43 } },
		{ 1, 4, { 31.5f, 31, 40.5f, 31, 40.5f, 43, 31.5f, 43 } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

/// Where the ink of each shape lies on its sheet, and how tall it stands beside the others (percent of the row's height).
struct Sheet { float x0, y0, x1, y1; int percent; };

enum Symbol { HOUSE, SOLDIER, TANK, JET };

inline Sheet sheet( Symbol s )
{
	static const Sheet all[] = { { 13, 7, 59, 43, 100 }, { 19.5f, 8, 52.5f, 42, 100 }, { 10, 13, 63.5f, 42, 82 }, { 15, 6, 57, 44, 100 } };
	return all[s];
}

inline bool ink( Symbol s, float x, float y )
{
	int n = 0;
	const GXSelectKeys::Shape *shapes = s == HOUSE ? house( n ) : s == SOLDIER ? GXSelectKeys::soldier( n ) : s == TANK ? GXSelectKeys::tank( n ) : GXSelectKeys::jet( n );
	return GXSelectKeys::drawn( shapes, n, x, y );
}

inline int tall( Symbol s, int h ) { const int t = h * sheet( s ).percent / 100; return t < 1 ? 1 : t; }
inline int wide( Symbol s, int h )
{
	const Sheet b = sheet( s );
	return (int)( ( b.x1 - b.x0 ) * tall( s, h ) / ( b.y1 - b.y0 ) + 0.999f );
}

/// One symbol `h` high at (x, y), added to `out`; a smaller one stands on the same foot.
inline void add( std::vector<Run> &out, Symbol s, int x, int y, int h )
{
	const Sheet b = sheet( s );
	const int high = tall( s, h ), w = wide( s, h );
	const float scale = ( b.y1 - b.y0 ) / high;
	for (int py = 0; py < high; ++py)
	{
		int from = 0, before = 0;
		for (int px = 0; px <= w; ++px)
		{
			int hit = 0;
			for (int k = 0; px < w && k < 16; ++k)
				hit += ink( s, b.x0 + ( px + ( k % 4 + 0.5f ) * 0.25f ) * scale, b.y0 + ( py + ( k / 4 + 0.5f ) * 0.25f ) * scale ) ? 1 : 0;
			if (hit == before)
				continue;
			if (before > 0)
			{
				const Run r = { x + from, y + h - high + py, px - from, before * 255 / 16 };
				out.push_back( r );
			}
			from = px;
			before = hit;
		}
		if (before > 0)
		{
			const Run r = { x + from, y + h - high + py, w - from, before * 255 / 16 };
			out.push_back( r );
		}
	}
}

struct Picture
{
	std::vector<Run> runs;
	int w;
};

/// What stands on a tab, `h` high.
inline Picture picture( int tab, int h )
{
	Picture p;
	p.w = 0;
	if (h < 4)
		return p;
	if (tab == GXBuildTabs::GROUND)
	{
		add( p.runs, SOLDIER, 0, 0, h );
		const int at = wide( SOLDIER, h ) + ( h / 6 > 1 ? h / 6 : 1 );
		add( p.runs, TANK, at, 0, h );
		p.w = at + wide( TANK, h );
		return p;
	}
	const Symbol s = tab == GXBuildTabs::BUILDINGS ? HOUSE : JET;
	add( p.runs, s, 0, 0, h );
	p.w = wide( s, h );
	return p;
}

}
