// GXSendNearestKeys.h
// GeneralsX @feature The two keys of GXSendNearest.h (Ctrl+D and Ctrl+T, MetaEvent.cpp). Client side only: every order they
// send is a retail one (a selection, an enter, get healed, get repaired), so the simulation, saves and replays know nothing new.
//
// Included by MetaEvent.cpp alone, after GXLoadUpKey.h (gxLoadUpSelect).

#pragma once

#include <vector>

#include "Common/ActionManager.h"
#include "GameClient/GXSendNearest.h"
#include "GameClient/GXLoadUpKey.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/BodyModule.h"

extern Bool gxFillBuildingsOn();		///< InGameUI.cpp (GXHud.ini, FillBuildings)
extern Bool gxFixHurtUnitsOn();			///< InGameUI.cpp (GXHud.ini, FixHurtUnits)

/// The selected units of the player that can take an order and stand on the map.
static std::vector<Object *> gxSendUnits()
{
	std::vector<Object *> units;
	const DrawableList *selected = TheInGameUI != nullptr && TheInGameUI->areSelectedObjectsControllable() ? TheInGameUI->getAllSelectedDrawables() : nullptr;
	if (selected == nullptr || TheMessageStream == nullptr || TheGameLogic == nullptr || TheActionManager == nullptr
		|| ThePlayerList == nullptr || ThePlayerList->getLocalPlayer() == nullptr)
		return units;
	for (DrawableList::const_iterator it = selected->begin(); it != selected->end(); ++it)
	{
		Object *obj = (*it) != nullptr ? (*it)->getObject() : nullptr;
		if (obj != nullptr && obj->isLocallyControlled() && obj->isMobile() && !obj->isContained() && !obj->isEffectivelyDead()
			&& !obj->isKindOf( KINDOF_STRUCTURE ) && obj->getAIUpdateInterface() != nullptr)
			units.push_back( obj );
	}
	return units;
}

static std::vector<GXSendNearest::Unit> gxSendSpots( const std::vector<Object *> &units )
{
	std::vector<GXSendNearest::Unit> spots;
	for (const Object *o : units)
		spots.push_back( GXSendNearest::Unit{ o->getPosition()->x, o->getPosition()->y } );
	return spots;
}

/// The place this unit is walking into or being fixed at, or nullptr.
static const Object *gxSendGoal( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	if (ai == nullptr)
		return nullptr;
	const AIStateType state = ai->getAIStateType();
	return state == AI_ENTER || state == AI_DOCK ? ai->getGoalObject() : nullptr;
}

struct GXSendCount
{
	const std::vector<Object *> *places;
	const std::vector<Object *> *units;				///< these get a new order, so the old one does not count
	std::vector<GXSendNearest::Place> *into;
};

/// Who is on the way there already: two groups sent one after the other do not both count on the same room.
static void gxSendCountGoing( Object *obj, void *userData )
{
	const GXSendCount *c = static_cast<const GXSendCount *>( userData );
	const Object *goal = obj != nullptr && !obj->isContained() && !obj->isEffectivelyDead() ? gxSendGoal( obj ) : nullptr;
	if (goal == nullptr || std::find( c->units->begin(), c->units->end(), obj ) != c->units->end())
		return;
	for (size_t p = 0; p < c->places->size(); ++p)
		if ((*c->places)[p] == goal)
		{
			GXSendNearest::Place &place = (*c->into)[p];
			++place.waiting;
			if (place.room > 0)
				--place.room;
		}
}

/// One order per place. Returns how many places got one; `sent` counts the units.
static Int gxSendGroups( const std::vector<Object *> &units, const std::vector<Object *> &places, const std::vector<int> &goes, Bool fix, Int *sent )
{
	Int used = 0;
	DrawableList speaker;
	GameMessage::Type said = GameMessage::MSG_ENTER;
	*sent = 0;
	for (size_t p = 0; p < places.size(); ++p)
		for (Int soldiers = 0; soldiers < 2; ++soldiers)		// a place can heal soldiers and repair vehicles: two different orders
		{
			std::vector<Object *> mine;
			for (size_t u = 0; u < units.size(); ++u)
				if (goes[u] == (int)p && ( units[u]->isKindOf( KINDOF_INFANTRY ) ? 1 : 0 ) == soldiers)
					mine.push_back( units[u] );
			if (mine.empty())
				continue;
			GameMessage *group = gxLoadUpSelect();
			for (const Object *o : mine)
				group->appendObjectIDArgument( o->getID() );
			const GameMessage::Type order = !fix ? GameMessage::MSG_ENTER : soldiers != 0 ? GameMessage::MSG_GET_HEALED : GameMessage::MSG_GET_REPAIRED;
			GameMessage *go = TheMessageStream->appendMessage( order );
			if (!fix)
				go->appendObjectIDArgument( INVALID_ID );		// as CommandTranslator::createEnterMessage
			go->appendObjectIDArgument( places[p]->getID() );
			if (speaker.empty() && mine.front()->getDrawable() != nullptr)
			{
				speaker.push_back( mine.front()->getDrawable() );
				said = order;
			}
			*sent += (Int)mine.size();
			++used;
		}
	if (used == 0)
		return 0;

	// the orders above were given one group at a time; the player's own selection goes back in place
	GameMessage *back = gxLoadUpSelect();
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	for (DrawableList::const_iterator it = selected->begin(); it != selected->end(); ++it)
		if ((*it) != nullptr && (*it)->getObject() != nullptr)
			back->appendObjectIDArgument( (*it)->getObject()->getID() );
	if (!speaker.empty())
		pickAndPlayUnitVoiceResponse( &speaker, said );
	return used;
}

/// Ctrl+D. Returns what it did, for the key trace.
static const char *gxFillBuildings()
{
	std::vector<Object *> men;
	for (Object *o : gxSendUnits())
		if (o->isKindOf( KINDOF_INFANTRY ))
			men.push_back( o );
	if (men.empty())
		return "no soldier selected";

	const Player *local = ThePlayerList->getLocalPlayer();
	std::vector<Object *> houses;
	std::vector<GXSendNearest::Place> places;
	for (Object *o = TheGameLogic->getFirstObject(); o != nullptr; o = o->getNextObject())
	{
		if (!o->isKindOf( KINDOF_STRUCTURE ) || o->isEffectivelyDead() || o->getContain() == nullptr || !o->getContain()->isGarrisonable()
			|| !AIUpdateInterface::gxIsEnterQueueTarget( o ))
			continue;
		// somebody else's: empty as far as the player can see, or the rule below says no
		const Int inside = o->getControllingPlayer() == local ? (Int)o->getContain()->getContainCount() : 0;
		const Int room = o->getContain()->getContainMax() - inside;
		if (room <= 0)
			continue;
		houses.push_back( o );
		places.push_back( GXSendNearest::Place{ o->getPosition()->x, o->getPosition()->y, room, inside } );
	}
	GXSendCount going = { &houses, &men, &places };
	local->iterateObjects( gxSendCountGoing, &going );
	const std::vector<int> goes = GXSendNearest::assign( gxSendSpots( men ), places, GXSendNearest::HOUSE_REACH, GXSendNearest::HOUSE_CROWD,
		[&]( size_t m, size_t h ) { return AIUpdateInterface::gxCanQueueBoard( men[m], houses[h], CMD_FROM_PLAYER, TRUE ) != FALSE; } );
	Int sent = 0;
	const Int used = gxSendGroups( men, houses, goes, FALSE, &sent );
	const Int left = (Int)men.size() - sent;
	fprintf( stderr, "[GXSEND] fill: %d of %d soldiers into %d buildings\n", (int)sent, (int)men.size(), (int)used );
	UnicodeString text;
	if (sent == 0)
		text = L"No building with room nearby";
	else if (left > 0)
		text.format( L"Into buildings: %d. No room nearby for %d", sent, left );
	else
		text.format( used == 1 ? L"Into the nearest building: %d" : L"Into buildings nearby: %d", sent );
	TheInGameUI->messageNoFormat( text );
	return sent == 0 ? "no room" : "FILL_BUILDINGS";
}

/// Ctrl+T. Returns what it did, for the key trace.
static const char *gxFixHurtUnits()
{
	std::vector<Object *> all;
	std::vector<float> health;
	Int already = 0;
	for (Object *o : gxSendUnits())
	{
		const BodyModuleInterface *body = o->getBodyModule();
		if (body == nullptr || body->getMaxHealth() <= 0.0f || ( !o->isKindOf( KINDOF_INFANTRY ) && !o->isKindOf( KINDOF_VEHICLE ) )
			|| ( o->isKindOf( KINDOF_AIRCRAFT ) && !o->isAboveTerrain() ))		// parked: the airfield is at it
			continue;
		const Object *goal = gxSendGoal( o );
		if (goal != nullptr && ( goal->isKindOf( KINDOF_HEAL_PAD ) || goal->isKindOf( KINDOF_REPAIR_PAD ) ))
		{
			++already;		// pressed twice: nobody loses his place in the line
			continue;
		}
		all.push_back( o );
		health.push_back( body->getHealth() / body->getMaxHealth() );
	}
	const std::vector<bool> go = GXSendNearest::hurt( health );
	std::vector<Object *> units;
	for (size_t i = 0; i < all.size(); ++i)
		if (go[i])
			units.push_back( all[i] );
	if (units.empty())
	{
		if (already == 0 && !all.empty())
			TheInGameUI->messageNoFormat( UnicodeString( L"None of these units is hurt" ) );
		return already > 0 ? "all on their way already" : "nobody hurt";
	}

	std::vector<Object *> pads;
	std::vector<GXSendNearest::Place> places;
	for (Object *o = TheGameLogic->getFirstObject(); o != nullptr; o = o->getNextObject())
		if (( o->isKindOf( KINDOF_HEAL_PAD ) || o->isKindOf( KINDOF_REPAIR_PAD ) || o->isKindOf( KINDOF_FS_AIRFIELD ) ) && !o->isEffectivelyDead()
			&& ThePlayerList->getLocalPlayer()->getRelationship( o->getTeam() ) == ALLIES)
		{
			pads.push_back( o );
			places.push_back( GXSendNearest::Place{ o->getPosition()->x, o->getPosition()->y, -1, 0 } );
		}
	GXSendCount going = { &pads, &units, &places };
	ThePlayerList->getLocalPlayer()->iterateObjects( gxSendCountGoing, &going );
	const std::vector<int> goes = GXSendNearest::assign( gxSendSpots( units ), places, 0.0f, GXSendNearest::REPAIR_CROWD,
		[&]( size_t u, size_t p )
		{
			if (units[u]->isKindOf( KINDOF_INFANTRY ))
				return TheActionManager->canGetHealedAt( units[u], pads[p], CMD_FROM_PLAYER ) != FALSE;
			if (TheActionManager->canGetRepairedAt( units[u], pads[p], CMD_FROM_PLAYER ) == FALSE)
				return false;
			// a jet needs a free place to park; what hovers does not
			return !units[u]->isKindOf( KINDOF_AIRCRAFT ) || units[u]->isKindOf( KINDOF_PRODUCED_AT_HELIPAD )
				|| units[u]->getAIUpdateInterface()->getJetAIUpdate() == nullptr
				|| TheActionManager->canEnterObject( units[u], pads[p], CMD_FROM_PLAYER, DONT_CHECK_CAPACITY ) != FALSE;
		} );
	Int sent = 0;
	const Int used = gxSendGroups( units, pads, goes, TRUE, &sent );
	const Int left = (Int)units.size() - sent;
	fprintf( stderr, "[GXSEND] fix: %d of %d hurt units to %d places, %d selected\n", (int)sent, (int)units.size(), (int)used, (int)all.size() );
	UnicodeString text;
	if (sent == 0)
		text = L"You have no building that can fix these units";
	else if (left > 0)
		text.format( L"Off to be fixed: %d. Nowhere to fix %d", sent, left );
	else
		text.format( L"Off to be fixed: %d", sent );
	TheInGameUI->messageNoFormat( text );
	return sent == 0 ? "nowhere to go" : "FIX_HURT_UNITS";
}
