// GXLoadUpKey.h
// GeneralsX: the load-up key (Ctrl+V, MetaEvent.cpp). The selected soldiers get into the nearest transports of the player
// that have a seat. With transports selected too, only those are used, any unit that fits rides, and they drive or fly to
// the middle of their riders, who walk to meet them. Client side only: every order it sends is a retail one (a selection,
// a move, an enter), so the simulation, saves and replays know nothing new. GXLoadUp.h has the seating rule.
//
// Included by MetaEvent.cpp alone.

#pragma once

#include <algorithm>
#include <vector>

#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/CommandXlat.h"
#include "GameClient/Drawable.h"
#include "GameClient/GXLoadUp.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/SupplyTruckAIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"

/// A vehicle or an aircraft of the local player that carries units and has a seat left.
static Bool gxLoadUpIsCar( const Object *obj )
{
	return obj != nullptr && obj->isLocallyControlled() && !obj->isContained() && !obj->isEffectivelyDead()
		&& !obj->isKindOf( KINDOF_STRUCTURE ) && ( obj->isKindOf( KINDOF_VEHICLE ) || obj->isKindOf( KINDOF_AIRCRAFT ) )
		&& AIUpdateInterface::gxIsEnterQueueTarget( obj ) && !obj->getContain()->isHealContain();
}

static Int gxLoadUpFreeSeats( const Object *car )
{
	ContainModuleInterface *contain = car->getContain();
	return contain->getContainMax() - (Int)contain->getContainCount() - contain->getExtraSlotsInUse();
}

/// A transport nobody selected: not one that is bringing in supplies.
static void gxLoadUpFindCar( Object *obj, void *userData )
{
	if (!gxLoadUpIsCar( obj ) || gxLoadUpFreeSeats( obj ) <= 0)
		return;
	const AIUpdateInterface *ai = obj->getAIUpdateInterface();
	const SupplyTruckAIInterface *supplies = ai != nullptr ? ai->getSupplyTruckAIInterface() : nullptr;
	if (supplies != nullptr && supplies->isCurrentlyFerryingSupplies())
		return;
	static_cast<std::vector<Object *> *>( userData )->push_back( obj );
}

static GameMessage *gxLoadUpSelect()
{
	GameMessage *group = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
	group->appendBooleanArgument( TRUE );
	return group;
}

/// Returns what it did, for the key trace.
static const char *gxLoadUp()
{
	if (TheInGameUI == nullptr || TheMessageStream == nullptr || ThePlayerList == nullptr || !TheInGameUI->areSelectedObjectsControllable())
		return "nothing of yours selected";
	const Player *local = ThePlayerList->getLocalPlayer();
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	if (local == nullptr || selected == nullptr || selected->empty())
		return "nothing selected";

	std::vector<Object *> riders, cars;
	for (DrawableList::const_iterator it = selected->begin(); it != selected->end(); ++it)
	{
		Object *obj = (*it) != nullptr ? (*it)->getObject() : nullptr;
		if (obj == nullptr || !obj->isLocallyControlled())
			continue;
		if (gxLoadUpIsCar( obj ))
			cars.push_back( obj );
		else if (obj->isMobile() && !obj->isContained() && !obj->isEffectivelyDead())
			riders.push_back( obj );
	}
	const Bool carsComeToo = !cars.empty();
	if (!carsComeToo)
	{
		// a tank does not wander off into a far Chinook because it was in the same box as the soldiers
		riders.erase( std::remove_if( riders.begin(), riders.end(),
			[]( const Object *o ) { return !o->isKindOf( KINDOF_INFANTRY ); } ), riders.end() );
		local->iterateObjects( gxLoadUpFindCar, &cars );
	}
	if (riders.empty())
		return "no unit to load";

	std::vector<GXLoadUp::Rider> men;
	for (const Object *o : riders)
		men.push_back( GXLoadUp::Rider{ o->getPosition()->x, o->getPosition()->y, o->getTransportSlotCount() } );
	std::vector<GXLoadUp::Car> seats;
	for (const Object *o : cars)
		seats.push_back( GXLoadUp::Car{ o->getPosition()->x, o->getPosition()->y, gxLoadUpFreeSeats( o ) } );
	const std::vector<int> seat = GXLoadUp::assign( men, seats, carsComeToo ? 0.0f : GXLoadUp::WALK_REACH,
		[&]( size_t r, size_t c ) { return AIUpdateInterface::gxCanQueueBoard( riders[r], cars[c], CMD_FROM_PLAYER, TRUE ) != FALSE; } );

	Int seated = 0, used = 0;
	DrawableList speaker;
	for (size_t c = 0; c < cars.size(); ++c)
	{
		std::vector<Object *> mine;
		for (size_t r = 0; r < riders.size(); ++r)
			if (seat[r] == (int)c)
				mine.push_back( riders[r] );
		if (mine.empty())
			continue;
		const GXLoadUp::Spot spot = GXLoadUp::meet( men, seat, (int)c, seats[c] );
		if (carsComeToo && spot.go && cars[c]->isMobile())
		{
			Coord3D pos;
			pos.x = spot.x;
			pos.y = spot.y;
			pos.z = TheTerrainLogic != nullptr ? TheTerrainLogic->getGroundHeight( spot.x, spot.y ) : 0.0f;
			gxLoadUpSelect()->appendObjectIDArgument( cars[c]->getID() );
			TheMessageStream->appendMessage( GameMessage::MSG_DO_MOVETO )->appendLocationArgument( pos );
		}
		GameMessage *group = gxLoadUpSelect();
		for (const Object *o : mine)
			group->appendObjectIDArgument( o->getID() );
		GameMessage *enter = TheMessageStream->appendMessage( GameMessage::MSG_ENTER );	// as CommandTranslator::createEnterMessage
		enter->appendObjectIDArgument( INVALID_ID );
		enter->appendObjectIDArgument( cars[c]->getID() );
		if (speaker.empty() && mine.front()->getDrawable() != nullptr)
			speaker.push_back( mine.front()->getDrawable() );
		seated += (Int)mine.size();
		++used;
	}
	fprintf( stderr, "[GXLOADUP] %d of %d units into %d transports%s\n", (int)seated, (int)riders.size(), (int)used,
		carsComeToo ? ", which come to them" : "" );
	if (seated == 0)
	{
		TheInGameUI->message( UnicodeString( carsComeToo ? L"No free seat in these transports" : L"No transport with a free seat nearby" ) );
		return "no free seat";
	}

	// the orders above were given one group at a time; the player's own selection goes back in place
	GameMessage *back = gxLoadUpSelect();
	for (DrawableList::const_iterator it = selected->begin(); it != selected->end(); ++it)
		if ((*it) != nullptr && (*it)->getObject() != nullptr)
			back->appendObjectIDArgument( (*it)->getObject()->getID() );
	if (!speaker.empty())
		pickAndPlayUnitVoiceResponse( &speaker, GameMessage::MSG_ENTER );
	return "LOAD_UP";
}
