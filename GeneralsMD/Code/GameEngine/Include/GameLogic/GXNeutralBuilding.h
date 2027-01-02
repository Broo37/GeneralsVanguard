// GXNeutralBuilding.h
// GeneralsX: is this a neutral building (GameLogic/GXNeutralRule.h has the rule)? Everything that is about neutral buildings asks
// here. Include it after the engine's own headers of a .cpp; it reads only.

#pragma once

#include "Common/GameType.h"
#include "Common/KindOf.h"
#include "Common/PlayerTemplate.h"
#include "Common/Recorder.h"
#include "Common/ThingTemplate.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/GXNeutralRule.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Object.h"

/// Does a side that can be played build things of this name? A civilian or empty side does not.
inline Bool gxIsPlayableSide( const AsciiString &side )
{
	if( side.isEmpty() || ThePlayerTemplateStore == nullptr )
		return FALSE;
	for( Int i = 0; i < ThePlayerTemplateStore->getPlayerTemplateCount(); ++i )
	{
		const PlayerTemplate *t = ThePlayerTemplateStore->getNthPlayerTemplate( i );
		if( t != nullptr && t->isPlayableSide() && t->getSide().compareNoCase( side ) == 0 )
			return TRUE;
	}
	return FALSE;
}

inline GXNeutralRule::Facts gxNeutralFacts( const Object *obj )
{
	GXNeutralRule::Facts f;
	if( obj == nullptr || !obj->isKindOf( KINDOF_STRUCTURE ) )
		return f;
	f.structure = true;
	f.never = obj->isKindOf( KINDOF_SUPPLY_SOURCE ) || obj->isKindOf( KINDOF_BRIDGE ) || obj->isKindOf( KINDOF_BRIDGE_TOWER )
		|| obj->isKindOf( KINDOF_LANDMARK_BRIDGE ) || obj->isKindOf( KINDOF_WALK_ON_TOP_OF_WALL ) || obj->isKindOf( KINDOF_DEFENSIVE_WALL )
		|| obj->isKindOf( KINDOF_LINEBUILD ) || obj->isKindOf( KINDOF_SHRUBBERY ) || obj->isKindOf( KINDOF_PROP )
		|| obj->isKindOf( KINDOF_MINE ) || obj->isKindOf( KINDOF_DEMOTRAP ) || obj->isKindOf( KINDOF_REBUILD_HOLE )
		|| obj->isKindOf( KINDOF_PORTABLE_STRUCTURE );
	f.tech = obj->isKindOf( KINDOF_TECH_BUILDING );
	f.capturable = obj->isKindOf( KINDOF_CAPTURABLE );
	const ContainModuleInterface *contain = obj->getContain();
	f.garrison = contain != nullptr && contain->isGarrisonable();
	// asked last, and only when it matters: it walks the list of sides
	f.faction = obj->isFactionStructure() || ( f.garrison && gxIsPlayableSide( obj->getTemplate()->getDefaultOwningSide() ) );
	return f;
}

inline Bool gxIsNeutralBuilding( const Object *obj )
{
	return GXNeutralRule::counts( gxNeutralFacts( obj ) );
}

/// A mission, a challenge or a skirmish against the computer, or a replay of one: never a match with other people.
inline Bool gxNeutralMatch()
{
	const Int mode = TheGameLogic->isInReplayGame() && TheRecorder != nullptr ? TheRecorder->getGameMode() : (Int)TheGameLogic->getGameMode();
	return mode == GAME_SINGLE_PLAYER || mode == GAME_SKIRMISH;
}
