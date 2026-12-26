// GXIdleJets.h
// GeneralsX: the ready-aircraft key (Ctrl+J, MetaEvent.cpp): selects the player's next aircraft that waits for an order and
// can fight, and looks at it. A jet counts while it stands on the ground loaded, anything that hovers (a helicopter, an
// airship, Chaos's flying tanks) whenever it has no order. Client side only: the selection goes out as a click's does. The idea is l3aback's (GeneralsGameCode fork, GPL-3.0).
//
// Included by MetaEvent.cpp alone.

#pragma once

#include <algorithm>
#include <vector>

#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/Drawable.h"
#include "GameClient/InGameUI.h"
#include "GameClient/View.h"
#include "GameLogic/Module/JetAIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/Weapon.h"

static void gxFindIdleJet( Object *obj, void *userData )
{
	if (obj == nullptr || obj->isEffectivelyDead() || obj->isDisabled() || obj->isContained() || !obj->isLocallyControlled()
		|| obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->getDrawable() == nullptr || !obj->getDrawable()->isSelectable())
		return;
	if (!obj->isKindOf( KINDOF_AIRCRAFT ) || !obj->isKindOf( KINDOF_CAN_ATTACK ) || obj->isKindOf( KINDOF_DRONE ))
		return;
	const AIUpdateInterface *ai = obj->getAIUpdateInterface();
	if (ai == nullptr || !ai->isIdle())
		return;
	const Bool hovers = obj->isKindOf( KINDOF_PRODUCED_AT_HELIPAD );	// not all of these have a jet's AI: a Comanche in Chaos has a Chinook's
	const JetAIUpdate *jet = ai->getJetAIUpdate();
	if (jet == nullptr ? !hovers : ( jet->isReloading() || jet->isOutOfSpecialReloadAmmo() ))
		return;
	if (!hovers && obj->isSignificantlyAboveTerrain())
		return;	// a jet in the air without an order is on its way home
	static_cast<std::vector<Object *> *>( userData )->push_back( obj );
}

/// Returns what it did, for the key trace.
static const char *gxNextIdleJet()
{
	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	if (TheInGameUI == nullptr || TheMessageStream == nullptr || TheTacticalView == nullptr || local == nullptr || !local->isPlayerActive())
		return "no player";
	std::vector<Object *> ready;
	local->iterateObjects( gxFindIdleJet, &ready );
	if (ready.empty())
	{
		TheInGameUI->message( UnicodeString( L"No aircraft ready" ) );
		return "no aircraft ready";
	}
	// parked jets first: a late base can have fifty helicopters hovering about
	std::sort( ready.begin(), ready.end(), []( const Object *a, const Object *b )
	{
		const Bool ah = a->isKindOf( KINDOF_PRODUCED_AT_HELIPAD ), bh = b->isKindOf( KINDOF_PRODUCED_AT_HELIPAD );
		return ah != bh ? !ah : a->getID() < b->getID();
	} );

	// after the one selected now, so the key walks through all of them
	size_t next = 0;
	const Drawable *now = TheInGameUI->getSelectCount() == 1 ? TheInGameUI->getFirstSelectedDrawable() : nullptr;
	for (size_t i = 0; now != nullptr && i < ready.size(); ++i)
		if (ready[i] == now->getObject())
			next = ( i + 1 ) % ready.size();

	Object *pick = ready[next];
	TheInGameUI->deselectAllDrawables();
	GameMessage *group = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP );
	group->appendBooleanArgument( TRUE );
	group->appendObjectIDArgument( pick->getID() );
	TheInGameUI->selectDrawable( pick->getDrawable() );
	TheTacticalView->userLookAt( pick->getPosition() );
	fprintf( stderr, "[GXIDLEJET] %s, %d of %d ready\n", pick->getTemplate()->getName().str(), (int)next + 1, (int)ready.size() );
	return "IDLE_JET";
}
