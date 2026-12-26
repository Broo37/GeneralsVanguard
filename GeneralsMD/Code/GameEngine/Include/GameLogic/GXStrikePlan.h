// GXStrikePlan.h
// GeneralsX @feature Strike plan: one key sends the selected jets at a whole group of enemies. The game picks the targets,
// gives each the shots that destroy it and shares them over the jets (GXStrikePlanRule.h); every jet works through its own
// list and flies home. After PilotAssist by Shakbobi (github.com/Shakbobi/PilotAssist, GPL-3.0), where the player marks the
// targets. The list goes out as an order (MSG_GX_STRIKE_PLAN), so a replay flies it again. Only in a mission, a challenge
// or a skirmish. The key is GameClient/GXStrikeKey.h, the rest GXStrikePlan.inl (JetAIUpdate.cpp).

#pragma once

#include <vector>

#include "Common/GameType.h"
#include "GameLogic/GXStrikePlanRule.h"

class GameMessage;
class Object;
class Player;

/// The right kind of match?
extern Bool gxStrikeAllowed();

/// Shots this jet has for a plan, 0 = none, or no jet for it. Reads only: the key asks too.
extern Int gxStrikeAmmo( const Object *jet );

/// Shares the targets, the most wanted first. Reads only: the key asks too.
extern GXStrikePlanRule::Plan gxStrikeShare( const std::vector<Object *> &jets, const std::vector<Object *> &targets );

extern void gxStrikeOrder( const GameMessage *msg, const Player *sender, const std::vector<ObjectID> &selected );
