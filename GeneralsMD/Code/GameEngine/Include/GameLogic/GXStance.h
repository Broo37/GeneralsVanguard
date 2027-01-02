// GXStance.h
// GeneralsX @feature Unit stances (GameLogic/GXStanceRule.h): free fire, stand ground, hold fire for the player's own
// units. The click goes out as an order (MSG_GX_STANCE), so a replay plays it again. Only in a mission, a challenge or a
// skirmish, never in a match with other people. Not saved: a loaded game starts with every unit on free fire.
// The simulation's half is GXStance.inl (GameLogic.cpp); the chip is GXStanceChip.inl (the player HUD).

#pragma once

#include "Common/GameType.h"
#include "GameLogic/GXStanceRule.h"

#include <vector>

class GameMessage;
class Object;
class Player;

/// May this unit of that player take a stance? It is his, alive, thinks for itself and has a weapon. Reads only.
extern Bool gxStanceCan( const Object *unit, const Player *owner );

/// The unit's stance: GXStanceRule::FREE unless an order set another.
extern Int gxStanceOf( ObjectID unit );

/// (Int stance) for the sender's selected units.
extern void gxStanceOrder( const GameMessage *msg, const Player *sender, const std::vector<ObjectID> &selected );

extern void gxStanceReset();
