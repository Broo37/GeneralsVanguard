// GXEvacuate.h
// GeneralsX: Evacuate for a mixed group. The order goes to the selected units that carry somebody and to nobody else: the
// retail message to a whole group also makes every flying helicopter in it stop and come down where it is
// (AIGroup::groupEvacuate). Only retail messages are sent (a selection, an evacuate), so saves and replays know nothing new.
//
// Included by ControlBarMultiSelect.cpp and ControlBarCommandProcessing.cpp.

#pragma once

#include "Common/MessageStream.h"
#include "GameClient/CommandXlat.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Drawable.h"
#include "GameClient/InGameUI.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Object.h"

/// The unit's own "everybody out" button (not the kind that asks for a spot first), and its slot.
inline const CommandButton *gxFindEvacuateButton( const Object *obj, Int *slot )
{
	const CommandSet *set = TheControlBar->findCommandSet( obj->getCommandSetString() );
	for( Int i = 0; set != nullptr && i < MAX_COMMANDS_PER_SET; ++i )
	{
		const CommandButton *button = set->getCommandButton( i );
		if( button != nullptr && button->getCommandType() == GUI_COMMAND_EVACUATE
				&& BitIsSet( button->getOptions(), OK_FOR_MULTI_SELECT ) && !BitIsSet( button->getOptions(), NEED_TARGET_POS ) )
		{
			*slot = i;
			return button;
		}
	}
	return nullptr;
}

inline void gxEvacuateSelected()
{
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	DrawableList carriers;
	for( DrawableListCIt it = selected->begin(); it != selected->end(); ++it )
	{
		const Object *obj = *it != nullptr ? (*it)->getObject() : nullptr;
		Int slot = -1;
		if( obj != nullptr && obj->isLocallyControlled() && obj->getContain() != nullptr && obj->getContain()->getContainCount() > 0
				&& gxFindEvacuateButton( obj, &slot ) != nullptr )
			carriers.push_back( *it );
	}
	if( carriers.empty() || carriers.size() == selected->size() )
	{
		// everybody, or a button this rule does not know: as retail
		pickAndPlayUnitVoiceResponse( selected, GameMessage::MSG_EVACUATE );
		TheMessageStream->appendMessage( GameMessage::MSG_EVACUATE );
		return;
	}

	pickAndPlayUnitVoiceResponse( &carriers, GameMessage::MSG_EVACUATE );
	GameMessage *group = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
	group->appendBooleanArgument( TRUE );
	for( DrawableListCIt it = carriers.begin(); it != carriers.end(); ++it )
		group->appendObjectIDArgument( (*it)->getObject()->getID() );
	TheMessageStream->appendMessage( GameMessage::MSG_EVACUATE );

	// the player's own selection goes back in place
	GameMessage *back = TheMessageStream->appendMessage( GameMessage::MSG_CREATE_SELECTED_GROUP_NO_SOUND );
	back->appendBooleanArgument( TRUE );
	for( DrawableListCIt it = selected->begin(); it != selected->end(); ++it )
		if( *it != nullptr && (*it)->getObject() != nullptr )
			back->appendObjectIDArgument( (*it)->getObject()->getID() );
	fprintf( stderr, "[GXEVACUATE] %d of %d selected units let their passengers out\n", (int)carriers.size(), (int)selected->size() );
}
