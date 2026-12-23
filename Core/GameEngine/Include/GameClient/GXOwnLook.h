// GeneralsX: the arithmetic of the player HUD's picture look - the power usage bar, a cell's centred content and the
// crop of the player's own picture. No engine types, so it is tested stand-alone. Display only: nothing here touches
// the simulation.

#pragma once

namespace GXOwnLook
{

enum PowerState { POWER_OK, POWER_NEAR, POWER_OVER };

/// Green with room to spare, yellow from nine tenths of the power made in use, red when more is used than made.
inline PowerState powerState( int used, int made )
{
	if (used > (made > 0 ? made : 0))
		return POWER_OVER;
	return (made > 0 && used * 10 >= made * 9) ? POWER_NEAR : POWER_OK;
}

/// How much of a bar `width` wide is filled: power used out of power made, never past the bar.
inline int powerFill( int width, int used, int made )
{
	if (width <= 0 || used <= 0)
		return 0;
	if (made <= 0 || used >= made)
		return width;
	return (int)((long long)width * used / made);
}

/// Where content `content` wide starts so it sits in the middle of a cell at x0; wider content starts at the edge.
inline int centreStart( int x0, int width, int content )
{
	return content >= width ? x0 : x0 + (width - content) / 2;
}

struct Crop { float u0, v0, u1, v1; };

/// The part of a picture (its width over its height, times 1000) that fills a box without squashing it: a picture
/// wider than the box loses its two sides evenly, a taller one keeps its top (where a face is) and loses its foot.
inline Crop coverCrop( int aspect1000, int boxW, int boxH )
{
	Crop c = { 0.0f, 0.0f, 1.0f, 1.0f };
	if (aspect1000 <= 0 || boxW <= 0 || boxH <= 0)
		return c;
	const float pic = (float)aspect1000 / 1000.0f, box = (float)boxW / (float)boxH;
	if (pic > box)
	{
		const float keep = box / pic;
		c.u0 = (1.0f - keep) / 2.0f;
		c.u1 = c.u0 + keep;
	}
	else
		c.v1 = pic / box;
	return c;
}

}
