// GeneralsX: the picture over a building that is making or charging something: what it makes, a bar that fills, "x8" for a
// run of the same unit in the queue, the time left of a superweapon. Sizes, bar and text only: pure arithmetic, no engine
// types, so it is tested stand-alone. Drawn by Drawable.cpp. Display only: nothing here touches the simulation.
// The idea is Zero Hour Reforged's "Factory Badge" (olcayseygan, GPL-3.0); this frame is drawn with plain rectangles.

#pragma once

#include <cstddef>

namespace GXFactoryPicture
{

/// The most a run counts to: the text has room for two digits.
enum { MOST_IN_A_RUN = 99 };

/// Where one picture stands on the screen, in pixels. The frame holds the picture and, under it, the bar.
struct Layout
{
	int frameX, frameY, frameW, frameH;
	int pictureX, pictureY, pictureW, pictureH;
	int barX, barY, barW, barH;
};

/// The picture's height for a screen `screenHeight` tall, times the world labels' `scale` (GXWorldLabelScale.h); 40 at
/// 1080, never under 20.
inline int pictureHeight( int screenHeight, float scale )
{
	const float s = scale > 0.0f && scale < 1.0f ? scale : 1.0f;
	const int h = (int)( (float)screenHeight * 40.0f / 1080.0f * s + 0.5f );
	return h < 20 ? 20 : h;
}

/// The frame's width for a picture this tall: the game's button pictures are 5 wide to 4 tall.
inline int frameWidth( int pictureH )
{
	return pictureH * 5 / 4 + 4;
}

/// The frame centred on `centreX` with its foot at `footY`. `pictureH` comes from pictureHeight().
inline Layout layout( int centreX, int footY, int pictureH )
{
	const int edge = 2;
	Layout l;
	l.pictureH = pictureH;
	l.pictureW = pictureH * 5 / 4;
	l.barH = pictureH / 8 < 3 ? 3 : pictureH / 8;
	l.barW = l.pictureW;
	l.frameW = frameWidth( pictureH );
	l.frameH = l.pictureH + l.barH + 3 * edge;
	l.frameX = centreX - l.frameW / 2;
	l.frameY = footY - l.frameH;
	l.pictureX = l.frameX + edge;
	l.pictureY = l.frameY + edge;
	l.barX = l.pictureX;
	l.barY = l.pictureY + l.pictureH + edge;
	return l;
}

/// How far left (making) or right (charging) of the middle a frame stands when a building shows both, side by side.
inline int sideStep( bool both, int pictureH )
{
	return both ? frameWidth( pictureH ) / 2 + 1 : 0;
}

/// How many pixels of the bar are filled at `done` (0 to 1); a value outside, or NaN, is held to the ends. The engine keeps
/// counting past 1 while a finished unit waits for the door.
inline int filled( int barW, float done )
{
	if (!( done > 0.0f ))
		return 0;
	return done >= 1.0f ? barW : (int)( (float)barW * done );
}

/// "x8" for a run of 8, nothing for one alone. `out` holds at least 4 characters.
inline void runText( int run, char *out )
{
	out[0] = '\0';
	if (run < 2)
		return;
	if (run > MOST_IN_A_RUN)
		run = MOST_IN_A_RUN;
	size_t n = 0;
	out[n++] = 'x';
	if (run >= 10)
		out[n++] = (char)( '0' + run / 10 );
	out[n++] = (char)( '0' + run % 10 );
	out[n] = '\0';
}

/// Seconds left of `frames`, rounded up: it reads 1 until the last frame has gone.
inline int secondsLeft( unsigned int frames, unsigned int framesPerSecond )
{
	return framesPerSecond == 0 ? 0 : (int)( ( frames + framesPerSecond - 1 ) / framesPerSecond );
}

/// "4:05", or "99:59" for anything longer. `out` holds at least 6 characters.
inline void timeText( int seconds, char *out )
{
	if (seconds < 0)
		seconds = 0;
	if (seconds > 99 * 60 + 59)
		seconds = 99 * 60 + 59;
	const int m = seconds / 60, s = seconds % 60;
	size_t n = 0;
	if (m >= 10)
		out[n++] = (char)( '0' + m / 10 );
	out[n++] = (char)( '0' + m % 10 );
	out[n++] = ':';
	out[n++] = (char)( '0' + s / 10 );
	out[n++] = (char)( '0' + s % 10 );
	out[n] = '\0';
}

}
