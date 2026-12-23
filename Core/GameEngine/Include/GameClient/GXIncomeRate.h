// GeneralsX: the HUD's income figure, per second. The engine keeps one number per player, the money received in the last
// sixty seconds (Money::getCashPerMinute); the HUD shows that as a rate per second. Pure arithmetic, no engine types, so
// it is tested stand-alone. Display only: nothing here touches the simulation.

#pragma once

namespace GXIncomeRate
{

/// The last minute's income as tenths of a dollar per second, rounded to the nearest tenth; the sign is kept.
inline int tenthsPerSecond( int perMinute )
{
	const int a = perMinute < 0 ? -perMinute : perMinute;
	const int t = (a + 3) / 6;
	return perMinute < 0 ? -t : t;
}

/// Under $100 a second the figure carries its tenth ("+$2.5"): a lone hacker would read "+$0" without it.
inline bool showsTenth( int tenths )
{
	return (tenths < 0 ? -tenths : tenths) < 1000;
}

/// The dollars to print, unsigned: cut where the tenth is shown beside them, rounded where it is not.
inline int whole( int tenths )
{
	const int a = tenths < 0 ? -tenths : tenths;
	return showsTenth( tenths ) ? a / 10 : (a + 5) / 10;
}

/// The tenth to print after the point, 0..9.
inline int tenth( int tenths )
{
	return (tenths < 0 ? -tenths : tenths) % 10;
}

}
