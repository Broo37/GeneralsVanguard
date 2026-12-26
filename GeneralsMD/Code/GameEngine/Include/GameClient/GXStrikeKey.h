// GXStrikeKey.h
// GeneralsX @feature Strike plan, the key (K, MetaEvent.cpp): the selected jets take every enemy in the circle around the
// mouse. GameLogic/GXStrikePlan.h has the rest. Client side only: it finds the targets and sends the order.
//
// Included by MetaEvent.cpp alone.

#pragma once

#include <algorithm>
#include <vector>

#include "Common/ActionManager.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/CommandXlat.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GXAimCircle.h"
#include "GameClient/GXPhotoMode.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Mouse.h"
#include "GameClient/View.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/GXStrikePlan.h"
#include "GameLogic/Module/BodyModule.h"
#include "GameLogic/Module/SpawnBehavior.h"
#include "GameLogic/Object.h"
#include "GameLogic/Weapon.h"

extern Int gxStrikeCircle();		///< InGameUI.cpp: the radius (GXHud.ini, StrikeCircle), 0 = off

static std::vector<Object *> gxStrikeJets()
{
	std::vector<Object *> jets;
	const DrawableList *selected = TheInGameUI != nullptr ? TheInGameUI->getAllSelectedDrawables() : nullptr;
	if (selected == nullptr || TheGameLogic == nullptr || !TheGameLogic->isInGame())
		return jets;
	for (DrawableList::const_iterator it = selected->begin(); it != selected->end(); ++it)
	{
		Object *obj = (*it) != nullptr ? (*it)->getObject() : nullptr;
		if (obj != nullptr && obj->isLocallyControlled() && gxStrikeAmmo( obj ) > 0)
			jets.push_back( obj );
	}
	return jets;
}

/// Without a jet that can do it the key stays what it is for others: a letter on a button.
static Bool gxStrikeKeyWorks()
{
	return gxStrikeCircle() > 0 && !gxPhotoOn() && gxStrikeAllowed() && !gxStrikeJets().empty();
}

static Bool gxStrikeHitsAircraft( const Object *obj )
{
	for (Int i = 0; obj != nullptr && i < WEAPONSLOT_COUNT; ++i)
	{
		const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)i );
		if (weapon != nullptr && (weapon->getAntiMask() & WEAPON_ANTI_AIRBORNE_VEHICLE) != 0)
			return TRUE;
	}
	return FALSE;
}

/// An enemy the player sees, as a whole: not the drone over a tank, not each soldier of a Stinger site.
static Bool gxStrikeWants( const Object *obj, const Player *local, Bool pointedAt )
{
	if (obj->isEffectivelyDead() || obj->isContained() || obj->getBodyModule() == nullptr || obj->getTeam() == nullptr
		|| local->getRelationship( obj->getTeam() ) != ENEMIES)
		return FALSE;
	if (obj->isKindOf( KINDOF_PROJECTILE ) || obj->isKindOf( KINDOF_UNATTACKABLE ) || obj->isKindOf( KINDOF_INERT ) || obj->isKindOf( KINDOF_MINE )
		|| obj->isKindOf( KINDOF_DEMOTRAP ) || obj->isKindOf( KINDOF_BOOBY_TRAP ) || obj->isKindOf( KINDOF_PARACHUTE ) || obj->isKindOf( KINDOF_SHRUBBERY ))
		return FALSE;
	const Drawable *draw = obj->getDrawable();
	if (draw == nullptr || draw->isDrawableEffectivelyHidden())
		return FALSE;
	const ObjectShroudStatus seen = obj->getShroudedStatus( local->getPlayerIndex() );
	if (seen == OBJECTSHROUD_SHROUDED || (seen == OBJECTSHROUD_FOGGED && !pointedAt))
		return FALSE;
	if (pointedAt)
		return TRUE;
	const Object *maker = obj->isKindOf( KINDOF_INFANTRY ) ? TheGameLogic->findObjectByID( obj->getProducerID() ) : nullptr;
	return !obj->isKindOf( KINDOF_DRONE ) && !(maker != nullptr && maker->isKindOf( KINDOF_SPAWNS_ARE_THE_WEAPONS ));
}

static Int gxStrikeRank( const Object *obj, Bool pointedAt )
{
	const Object *gun = obj;
	SpawnBehaviorInterface *spawn = obj->isKindOf( KINDOF_SPAWNS_ARE_THE_WEAPONS ) ? obj->getSpawnBehaviorInterface() : nullptr;
	if (spawn != nullptr && spawn->getSlaveCount() > 0)
		gun = spawn->getClosestSlave( obj->getPosition() );
	const Bool fights = obj->isKindOf( KINDOF_VEHICLE ) || obj->isKindOf( KINDOF_AIRCRAFT )
		|| (obj->isKindOf( KINDOF_STRUCTURE ) && (obj->isKindOf( KINDOF_FS_BASE_DEFENSE ) || obj->isAbleToAttack()));
	return GXStrikePlanRule::rank( pointedAt, gxStrikeHitsAircraft( gun ), fights, obj->isKindOf( KINDOF_INFANTRY ) );
}

/// Returns what it did, for the key trace.
static const char *gxStrikeGo()
{
	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (local == nullptr || !local->isPlayerActive() || TheMouse == nullptr || TheTacticalView == nullptr || TheMessageStream == nullptr)
		return "no player";
	const std::vector<Object *> jets = gxStrikeJets();
	const ICoord2D mouse = TheMouse->getMouseStatus()->pos;
	Coord3D spot;
	for (GameWindow *window = TheWindowManager != nullptr ? TheWindowManager->getWindowUnderCursor( mouse.x, mouse.y ) : nullptr;
		window != nullptr; window = window->winGetParent())
		if (!BitIsSet( window->winGetStatus(), WIN_STATUS_SEE_THRU ))
			return "the mouse is on the interface";
	if (!TheTacticalView->screenToTerrain( &mouse, &spot ))
		return "no ground under the mouse";
	const Drawable *over = TheTacticalView->pickDrawable( &mouse, FALSE, PICK_TYPE_SELECTABLE );
	const Object *pointed = over != nullptr ? over->getObject() : nullptr;
	if (pointed != nullptr && !gxStrikeWants( pointed, local, TRUE ))
		pointed = nullptr;

	const Real radius = (Real)gxStrikeCircle();
	std::vector<GXStrikePlanRule::Found> found;
	for (const Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject())
	{
		const Real dx = obj->getPosition()->x - spot.x, dy = obj->getPosition()->y - spot.y;
		const Real distSqr = dx * dx + dy * dy;
		if (obj != pointed && (distSqr > radius * radius || !gxStrikeWants( obj, local, FALSE )))
			continue;
		Bool can = FALSE;
		for (size_t j = 0; !can && j < jets.size(); ++j)
			can = TheActionManager->getCanAttackObject( jets[j], obj, CMD_FROM_PLAYER, ATTACK_NEW_TARGET ) != ATTACKRESULT_NOT_POSSIBLE;
		if (!can)
			continue;
		const GXStrikePlanRule::Found one = { gxStrikeRank( obj, obj == pointed ), distSqr, (unsigned)obj->getID() };
		found.push_back( one );
	}
	std::sort( found.begin(), found.end(), GXStrikePlanRule::before );
	if (found.size() > (size_t)GXStrikePlanRule::MOST_TARGETS)
		found.resize( (size_t)GXStrikePlanRule::MOST_TARGETS );

	std::vector<Object *> targets;
	for (const GXStrikePlanRule::Found &one : found)
		targets.push_back( TheGameLogic->findObjectByID( (ObjectID)one.id ) );
	const GXStrikePlanRule::Plan plan = gxStrikeShare( jets, targets );
	std::vector<Int> shots( targets.size(), 0 );
	Int all = 0, taken = 0;
	for (const std::vector<GXStrikePlanRule::Leg> &legs : plan)
		for (const GXStrikePlanRule::Leg &leg : legs)
		{
			taken += shots[(size_t)leg.target] == 0 ? 1 : 0;
			shots[(size_t)leg.target] += leg.shots;
			all += leg.shots;
		}

	const GXAimCircle::Circle circle = { -1, spot.x, spot.y, radius, taken > 0 ? 0xFFFF5A3Cu : 0xFF9A9A9Au, GXAimCircle::EMBLEM_CROSS };
	const unsigned int now = timeGetTime();
	GXAimCircle::addShot( GXAimCircle::state(), circle, now - 1000u, now );
	if (taken == 0)
	{
		TheInGameUI->message( UnicodeString( L"Strike: no enemy here that these jets can hit" ) );
		return "STRIKE: no target";
	}

	GameMessage *order = TheMessageStream->appendMessage( GameMessage::MSG_GX_STRIKE_PLAN );
	for (size_t t = 0; t < targets.size(); ++t)
	{
		order->appendObjectIDArgument( targets[t]->getID() );
		if (shots[t] > 0 && targets[t]->getDrawable() != nullptr)
		{
			const RGBColor red = { 1.0f, 0.25f, 0.15f };
			targets[t]->getDrawable()->flashAsSelected( &red );
		}
	}
	pickAndPlayUnitVoiceResponse( TheInGameUI->getAllSelectedDrawables(), GameMessage::MSG_DO_ATTACK_OBJECT );
	if (targets.size() == 1)
		TheInGameUI->message( UnicodeString( L"Strike: 1 target, %d shots" ), all );
	else if (taken == (Int)targets.size())
		TheInGameUI->message( UnicodeString( L"Strike: %d targets, %d shots" ), taken, all );
	else
		TheInGameUI->message( UnicodeString( L"Strike: %d of %d targets, %d shots" ), taken, (Int)targets.size(), all );
	fprintf( stderr, "[GXSTRIKE] key: %d jets, %d of %d targets, %d shots\n", (int)jets.size(), (int)taken, (int)targets.size(), (int)all );
	return "STRIKE";
}
