// GXOrderQueueList.h
// GeneralsX @feature Orders one after another (Common/GXOrderQueue.h has the rules): the simulation's list, and who asks for it.
#pragma once

#include <vector>

#include "Common/GXOrderQueue.h"
#include "Common/MessageStream.h"
#include "GameLogic/AI.h"

class AIGroup;
class Player;

struct GXOrderArgument
{
	GameMessageArgumentType data;
	GameMessageArgumentDataType type;
};

struct GXWaitingOrder
{
	UnsignedInt serial;
	GameMessage::Type type;
	GXOrderQueue::Kind kind;
	Int player;
	std::vector<ObjectID> units;
	std::vector<GXOrderArgument> args;		///< without the tag
	ObjectID target;								///< INVALID_ID = a spot
	Coord3D at;											///< the spot; for a target, where it was when the order was given
	UnsignedInt notBefore;					///< its units got another order just now
	UnsignedInt freeSince;					///< the frame all of them were free, 0 = not
	UnsignedInt halfSince;					///< the frame most of them were free and the rest came no nearer, 0 = not
	Real restMark;									///< where the rest was then (x + y, summed)
};

extern Bool gxOrderQueueOn();			///< InGameUI.cpp: the switch, in a game alone. The client's question, never the simulation's
extern const std::vector<GXWaitingOrder> &gxOrderQueueList();
extern Bool gxOrderQueueBusy( const Object *unit );		///< it still does what the player told it
extern void gxOrderQueueMark( GameMessage *first );		///< MessageStream.cpp: tags what was ordered with Shift held

/// GameLogicDispatch.cpp. TRUE = the order waits now, nobody gets it yet. Any other order forgets what its units had waiting.
extern Bool gxOrderQueueTakes( const GameMessage *msg, Int player, const std::vector<ObjectID> *units );
/// The units of the order that is being given out, or null: an order of the player's own, for what is selected.
extern const std::vector<ObjectID> *gxOrderQueueUnits();

extern void gxOrderQueueUpdate();	///< GameLogic::update, after this frame's orders
extern void gxOrderQueueReset();
