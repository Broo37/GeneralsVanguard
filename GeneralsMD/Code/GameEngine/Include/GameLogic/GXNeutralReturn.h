// GXNeutralReturn.h
// GeneralsX @feature A destroyed neutral building (GameLogic/GXNeutralBuilding.h) can come back. GXHud.ini "NeutralReturn":
//   0  as before
//   1  a builder can put it up again: the order button on its spot (MSG_GX_NEUTRAL_REBUILD). A tech building is then the
//      player's, without the money for the first capture; a house stands empty for whoever goes in
//   2  (also without the line) and tech buildings come back by themselves, 5 minutes after they fell
//   3  and so does every neutral building
// Simulation: times in LOGICFRAMES_PER_SECOND, no client random, never in a match with other people. What fell is in the save's
// own last block (CHUNK_GXNeutralReturn), which a build without this skips. The rules are in GameLogic/GXNeutralReturnRule.h.

#pragma once

#include <vector>

#include "Common/GameType.h"
#include "Lib/BaseType.h"

class GameMessage;
class Object;
class Player;
class Snapshot;
class ThingTemplate;

/// A spot where the player can have a building put up again.
struct GXReturnOffer
{
	const ThingTemplate *thing = nullptr;
	Coord3D at;
	Real angle = 0.0f;
	Int price = 0;
};

extern void gxReturnDied( Object *obj );						///< Object::onDie, before the die modules: a building falls
extern void gxReturnUpdate();												///< GameLogic::update, once a frame
extern void gxReturnReset();

/// What a site costs and how long it takes; 0 = an ordinary site, the game's own numbers count.
extern Int gxReturnPrice( const Object *site );
extern Int gxReturnBuildFrames( const Object *site );
extern void gxReturnProgress( Object *site );				///< a piece of it was built: it looks a bit more solid
extern void gxReturnFinished( Object *site );				///< the builder is done; nothing for an ordinary site

/// MSG_GX_NEUTRAL_REBUILD (Coord3D spot): the nearest of `selected` that can build goes there. Money and place are looked at here.
extern void gxReturnOrder( const GameMessage *msg, Player *sender, const std::vector<ObjectID> &selected );

/// For the interface, read only. Only spots this player has seen since the building fell.
extern void gxReturnOffers( const Player *player, std::vector<GXReturnOffer> *offers );
/// The spot under a point of the ground; `obj` = what the mouse is on there, or null.
extern Bool gxReturnOfferAt( const Player *player, const Coord3D *ground, const Object *obj, GXReturnOffer *offer );

extern Snapshot *TheGXNeutralReturnState;
