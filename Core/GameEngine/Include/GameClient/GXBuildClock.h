// GeneralsX: the clock on a building that is being put up: a bar that fills, with the time left in it, where the game wrote
// "Building: 43%". Sizes, colours and time only: pure arithmetic, no engine types, so it is tested stand-alone
// (ci/gxhudlist4_test.cpp). Drawn by Drawable.cpp. Display only: nothing here touches the simulation.

#pragma once

namespace GXBuildClock
{

/// The share that is done, 0 to 1, of the game's percent (a sold or odd value is held to the ends; NaN is 0).
inline float done( float percent )
{
	if (!( percent > 0.0f ))
		return 0.0f;
	return percent >= 100.0f ? 1.0f : percent / 100.0f;
}

/// Frames still to go of `total` at `percent`, rounded up: it reads 1 until the last one has gone.
inline int framesLeft( float percent, int total )
{
	if (total <= 0)
		return 0;
	const double left = (double)total * ( 1.0 - (double)done( percent ) );
	const int whole = (int)left;
	return (double)whole < left ? whole + 1 : whole;
}

struct Bar
{
	int x, y, w, h;							///< the frame
	int fillX, fillY, fillW, fillH;		///< the whole trough inside it
};

/// The bar's height for a screen `screenHeight` tall, times the world labels' `scale`; 20 at 1080, never under 12.
inline int barHeight( int screenHeight, float scale )
{
	const float s = scale > 0.0f && scale < 1.0f ? scale : 1.0f;
	const int h = (int)( (float)screenHeight * 20.0f / 1080.0f * s + 0.5f );
	return h < 12 ? 12 : h;
}

/// The bar centred on a spot. It is five and a half times as wide as it is tall.
inline Bar bar( int centreX, int centreY, int h )
{
	Bar b;
	b.h = h;
	b.w = h * 11 / 2;
	b.x = centreX - b.w / 2;
	b.y = centreY - b.h / 2;
	b.fillX = b.x + 2;
	b.fillY = b.y + 2;
	b.fillW = b.w - 4;
	b.fillH = b.h - 4;
	return b;
}

struct Tint { int r, g, b; };

/// Amber when the first stone is laid, green when it is ready; grey while nobody builds.
inline Tint tint( float share, bool still )
{
	if (still)
	{
		const Tint grey = { 120, 126, 136 };
		return grey;
	}
	const float s = !( share > 0.0f ) ? 0.0f : share > 1.0f ? 1.0f : share;
	const Tint t = { (int)( 226.0f + ( 62.0f - 226.0f ) * s ), (int)( 148.0f + ( 186.0f - 148.0f ) * s ), (int)( 40.0f + ( 84.0f - 40.0f ) * s ) };
	return t;
}

/// What a text of it depends on: redrawn when the second shown or "nobody builds" changes.
inline int key( int seconds, bool still )
{
	return seconds * 2 + ( still ? 1 : 0 );
}

}
