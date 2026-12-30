/*
**	GeneralsX: how fast a person earns general's points. One line in <user data>/GXHud.ini:
**
**	  PromotionSpeed = 100     percent, 50 to 500; 100, or no line, is the game as it was.
**
**	It counts for points that are earned: for a kill and for a special ability. Points a mission gives, points a match
**	starts with, computer players and network matches stay as they are. The rank a mission stops at stays too.
**
**	This header is pure (no engine types): tests/gx/promotion_speed_test.cpp compiles it alone. The engine side is
**	Player::gxAddEarnedSkillPoints in Player.cpp.
*/

#pragma once

namespace GXPromotionSpeed
{

enum { NORMAL = 100, SLOWEST = 50, FASTEST = 500 };

/// The percent the game uses for what the file says.
inline int percent( int asked )
{
	if (asked <= 0)
		return NORMAL;		// 0 is "off", as for the other switches of that file
	return asked < SLOWEST ? (int)SLOWEST : (asked > FASTEST ? (int)FASTEST : asked);
}

/// The points an award counts for. Rounded up, so that a small award never becomes nothing.
inline int scaled( int points, int speed )
{
	if (points <= 0 || speed == NORMAL)
		return points;
	return (int)(((long long)points * speed + 99) / 100);
}

/// Whose awards: a person's, outside network matches (the file is not part of what players compare).
inline bool counts( bool humanPlayer, bool networkMatch )
{
	return humanPlayer && !networkMatch;
}

}	// namespace GXPromotionSpeed
