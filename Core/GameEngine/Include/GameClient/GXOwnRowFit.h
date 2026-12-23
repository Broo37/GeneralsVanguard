// GeneralsX: how the two cells on the left of the player HUD's economy row (INCOME, POWER USED) share their half.
// Pure arithmetic, no engine types, so it is tested stand-alone. Display only: nothing here touches the simulation.

#pragma once

namespace GXOwnRowFit
{

struct Split
{
	int first;			///< width of the first cell; the second takes the rest of the half
	bool shortHead;		///< the second cell must wear its short heading ("POWER" for "POWER USED")
};

/// The cells used to halve their room whatever they held, so a five-figure income beside "127 / 210" ran the power
/// figure under the money box. Now: while both fit their even share nothing moves. When one does not, it borrows from
/// the other and the spare room is shared. When the two together do not fit, the second cell takes its short heading.
/// When even that is too much, each gets its share by need, inside the half.
/// width: the half's width. needA: what the first cell's text takes. needB / needBShort: the second cell's, with its
/// long and its short heading.
inline Split split( int width, int needA, int needB, int needBShort )
{
	Split s = { 0, false };
	if (width <= 0)
		return s;
	s.first = width / 2;
	if (needA < 0) needA = 0;
	if (needB < 0) needB = 0;
	if (needBShort < 0) needBShort = 0;
	if (needA <= s.first && needB <= width - s.first)
		return s;
	int b = needB;
	if (needA + needB > width)
	{
		b = needBShort;
		s.shortHead = true;
	}
	const int spare = width - needA - b;
	if (spare >= 0)
		s.first = needA + spare / 2;
	else
		s.first = (int)( (long long)width * needA / (needA + b) );
	return s;
}

} // namespace GXOwnRowFit
