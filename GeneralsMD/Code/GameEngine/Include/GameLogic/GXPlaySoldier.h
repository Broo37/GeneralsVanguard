// GXPlaySoldier.h
// GeneralsX @feature Play a soldier: in a unit's eyes (GXPhotoMode.h) the player walks, jumps and shoots with one soldier.
// After woshibide's first-person build of GeneralsX (github.com/woshibide/generals, GPL-3.0), FirstPersonMovement.cpp.
// The keys go out as an order (MSG_GX_PLAY_SOLDIER), so a replay plays them again. Only in a mission, a challenge or a
// skirmish, never in a match with other people. The simulation's half is GXPlaySoldier.inl (GameLogic.cpp).
// A tank or a car is driven the same way, by the same order: GXDriveTank.inl.

#pragma once

#include "Common/GameType.h"

class GameMessage;
class Object;
class Player;

/// Has this soldier legs, this tank tracks or wheels a player can use now? Reads only: the picture asks too.
extern Bool gxFootCan( const Object *unit, const Player *owner );

extern Bool gxFootDrives( const Object *unit );	///< it is driven, not walked
extern void gxFootOrder( const GameMessage *msg, const Player *sender );
extern void gxFootUpdate();										///< once per tick, after the units and before the collisions
extern void gxFootReset();
extern Bool gxFootControls( ObjectID unit );	///< the player plays it: it takes no target and no step of its own
