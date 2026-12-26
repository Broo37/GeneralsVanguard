// GeneralsX: orders into the fog (GXFogRule.h has the rule). A click on the picture that the fog keeps of a building
// (GhostObject) sends the ordinary attack, dock or capture order with two more arguments behind its own: the spot and the
// kind of building. Logic gives the order at the building if it is still there, and else sends the units to the spot.
// All of it is in ActionManager.cpp, except the click (CommandXlat.cpp).

#pragma once

#include "Lib/BaseType.h"
#include "Common/GameCommon.h"
#include "Common/GameType.h"
#include "GameLogic/GXFogRule.h"

class GameMessage;
class Object;
class Player;
class SpecialPowerTemplate;
class ThingTemplate;

/// What one player last saw of a building. Kept by its GhostObject from the moment the fog covers it.
struct GXFogSeen
{
	Int player = -1;								///< whose memory it is; -1 = none
	ObjectID id = INVALID_ID;
	const ThingTemplate *thing = nullptr;
	Coord3D at = { 0.0f, 0.0f, 0.0f };
	GXFogRule::Picture picture;
};

/// Reads the building only: never Object::getShroudedStatus, whose cache the simulation reads back.
extern void gxFogRemember( const Object *building, Int player, GXFogSeen *seen );

extern GXFogRule::Unit gxFogUnit( const Object *unit, const ThingTemplate *building );
extern Bool gxFogCapturePower( const SpecialPowerTemplate *power );

/// The spot behind an order's own arguments.
enum { GXFOG_ARGUMENTS = 2 };
extern void gxFogWriteSpot( GameMessage *msg, const GXFogSeen &seen );

/// Logic: TRUE when the order was one into the fog and the building is not there for it any more; its units are on
/// their way to the spot then. firstArgument is where the spot starts.
extern Bool gxFogSendToSpot( GXFogRule::Order order, const GameMessage *msg, Int firstArgument, const Object *target,
	const Player *player, std::vector<ObjectID> units );

/// Logic: TRUE when it was a capture into the fog, given here to every unit that can take it.
extern Bool gxFogCapture( const GameMessage *msg, Int firstArgument, Object *target, UnsignedInt powerID, UnsignedInt options,
	std::vector<ObjectID> units );

/// Logic: a building is gone. A human player's units on their way to it go on to its spot, unless that player saw it
/// go. Called at any point of the frame, so the units get their orders at its end.
extern void gxFogBuildingGone( const Object *building );
extern void gxFogEndOfFrame();

/// `FogOrders = 0` in GXHud.ini turns the clicks off (InGameUI.cpp).
extern Bool gxFogOrdersOn();
