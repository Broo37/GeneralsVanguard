// GXNeutralReturnUI.h
// GeneralsX: destroyed neutral buildings that a builder can put up again (GameLogic/GXNeutralReturn.h), the player's half: the
// click (CommandXlat.cpp) and the marks on the ground (GXNeutralReturnHud.inl) ask the same questions. Include it after the
// engine's own headers of a .cpp.

#pragma once

#include "Common/KindOf.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/Drawable.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/GXNeutralReturn.h"
#include "GameLogic/Object.h"

/// Builders are selected and nothing else: with an army in the selection the order button stays a move order.
inline Bool gxReturnBuilderSelected()
{
	const DrawableList *all = TheInGameUI->getAllSelectedDrawables();
	if( all == nullptr || all->empty() )
		return FALSE;
	for( DrawableListCIt it = all->begin(); it != all->end(); ++it )
	{
		const Object *obj = *it != nullptr ? (*it)->getObject() : nullptr;
		if( obj == nullptr || !obj->isKindOf( KINDOF_DOZER ) || !obj->isLocallyControlled() || obj->isEffectivelyDead() )
			return FALSE;
	}
	return TRUE;
}

/// Would the order button put a building up here?
inline Bool gxReturnPointed( const Object *obj, const Coord3D *ground, GXReturnOffer *offer )
{
	return ground != nullptr && TheInGameUI->getGUICommand() == nullptr && TheInGameUI->getPendingPlaceType() == nullptr
		&& !TheInGameUI->isInForceAttackMode() && !TheInGameUI->isInForceMoveToMode() && !TheInGameUI->isInAttackMoveToMode()
		&& gxReturnBuilderSelected() && gxReturnOfferAt( ThePlayerList->getLocalPlayer(), ground, obj, offer );
}
