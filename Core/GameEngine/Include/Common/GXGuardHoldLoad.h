/*
**	GeneralsX: reads the guard switches of Common/GXGuardHold.h from <user data>/GXHud.ini, once a process (the
**	launcher writes that file before it starts the game).
*/

#pragma once

#include <cstdio>

#include "Common/GXGuardHold.h"
#include "Common/GlobalData.h"
#include "Common/Player.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/Weapon.h"

namespace GXGuardHold
{

inline const Settings &current( void )
{
	static Settings s_settings;
	static Bool s_read = FALSE;
	if (!s_read && TheGlobalData != nullptr)
	{
		s_read = TRUE;
		AsciiString path = TheGlobalData->getPath_UserData();
		path.concat( "GXHud.ini" );
		static char s_text[16384];
		s_text[0] = '\0';
		FILE *file = fopen( path.str(), "rb" );
		if (file != nullptr)
		{
			const size_t got = fread( s_text, 1, sizeof( s_text ) - 1, file );
			s_text[got] = '\0';
			fclose( file );
		}
		s_settings = parse( s_text );
		fprintf( stderr, "[GXGUARD] no chase %d, hold ground %d\n", s_settings.noChase ? 1 : 0, s_settings.holdGround ? 1 : 0 );
	}
	return s_settings;
}

/// Does this unit hold its ground right now (GXGuardHold::holds)? Asked by the guard scan and by the attack's approach.
inline Bool holdsNow( const Object *obj )
{
	if (obj == nullptr || !current().holdGround || TheGameLogic == nullptr)
		return FALSE;
	const AIUpdateInterface *ai = obj->getAI();
	const Player *player = obj->getControllingPlayer();
	if (ai == nullptr || player == nullptr)
		return FALSE;
	const Weapon *weapon = obj->getCurrentWeapon();
	return holds( current(), ai->getCurrentStateID() == AI_GUARD, ai->getGuardMode() == GUARDMODE_GUARD_WITHOUT_PURSUIT,
		player->getPlayerType() == PLAYER_HUMAN, TheGameLogic->isInMultiplayerGame(), weapon != nullptr && weapon->isContactWeapon() );
}

}	// namespace GXGuardHold
