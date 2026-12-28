// GXBuildPages.h
// GeneralsX: the pages of buttons an object can show. A mod gives its dozer two or three command sets (structures, defenses) and a
// button that costs nothing and takes no time to go from one to the other: an object upgrade that sets off a CommandSetUpgrade.
// gxForBuildPages walks the page shown now and every page such free buttons lead to. An upgrade that costs money or takes time is
// not a page: what it unlocks stays locked.
//
// Read by the simulation (BuildAssistant::isPossibleToMakeUnit): only simulation state and the mod's data go in.

#pragma once

#include "Common/Player.h"
#include "Common/ThingTemplate.h"
#include "Common/Upgrade.h"
#include "GameClient/ControlBar.h"
#include "GameLogic/Module/CommandSetUpgrade.h"
#include "GameLogic/Object.h"

inline Bool gxIsBuildButton( const CommandButton *button )
{
	return button != nullptr && button->getThingTemplate() != nullptr
		&& ( button->getCommandType() == GUI_COMMAND_UNIT_BUILD || button->getCommandType() == GUI_COMMAND_DOZER_CONSTRUCT );
}

/// The command set `upgrade` would put on the object (CommandSetUpgrade::upgradeImplementation's own choice), or null.
inline const CommandSet *gxPageOfUpgrade( const Object *obj, const UpgradeTemplate *upgrade )
{
	static const NameKeyType key_CommandSetUpgrade = NAMEKEY( "CommandSetUpgrade" );
	const Player *player = obj->getControllingPlayer();
	for (BehaviorModule **m = obj->getBehaviorModules(); *m != nullptr; ++m)
	{
		if ((*m)->getModuleNameKey() != key_CommandSetUpgrade)
			continue;
		const CommandSetUpgradeModuleData *data = static_cast<const CommandSetUpgrade *>( *m )->gxData();
		UpgradeMaskType activation, conflicting;
		data->m_upgradeMuxData.getUpgradeActivationMasks( activation, conflicting );
		if (!activation.testForAny( upgrade->getUpgradeMask() ))
			continue;
		const UpgradeTemplate *alt = TheUpgradeCenter->findUpgrade( data->m_triggerAlt );
		const Bool other = alt != nullptr && ( obj->getObjectCompletedUpgradeMask().testForAny( alt->getUpgradeMask() )
			|| ( player != nullptr && player->getCompletedUpgradeMask().testForAny( alt->getUpgradeMask() ) ) );
		return TheControlBar->findCommandSet( other ? data->m_newCommandSetAlt : data->m_newCommandSet );
	}
	return nullptr;
}

/// Calls visit( const CommandSet * ) for each page, the one shown now first, until it returns true.
template <typename F>
inline void gxForBuildPages( const Object *obj, F visit )
{
	enum { MOST = 8 };
	const CommandSet *pages[MOST];
	Int count = 0;
	pages[0] = TheControlBar->findCommandSet( obj->getCommandSetString() );
	if (pages[0] != nullptr)
		count = 1;
	Player *player = obj->getControllingPlayer();
	for (Int p = 0; p < count; ++p)
	{
		if (visit( pages[p] ))
			return;
		for (Int i = 0; i < MAX_COMMANDS_PER_SET && count < MOST && player != nullptr; ++i)
		{
			const CommandButton *button = pages[p]->getCommandButton( i );
			const UpgradeTemplate *upgrade = button != nullptr && button->getCommandType() == GUI_COMMAND_OBJECT_UPGRADE
				? button->getUpgradeTemplate() : nullptr;
			if (upgrade == nullptr || upgrade->getUpgradeType() != UPGRADE_TYPE_OBJECT || upgrade->calcCostToBuild( player ) > 0
				|| upgrade->calcTimeToBuild( player ) > 0)
				continue;
			const CommandSet *next = gxPageOfUpgrade( obj, upgrade );
			Bool known = next == nullptr;
			for (Int k = 0; k < count && !known; ++k)
				known = pages[k] == next;
			if (!known)
				pages[count++] = next;
		}
	}
}
