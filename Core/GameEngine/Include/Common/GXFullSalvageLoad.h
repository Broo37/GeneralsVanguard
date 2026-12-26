/*
**	GeneralsX: reads the Full Salvage lines of Common/GXFullSalvage.h from <user data>/GXHud.ini, once a process (the
**	launcher writes that file before it starts the game).
*/

#pragma once

#include <cstdio>

#include "Common/GXFullSalvage.h"
#include "Common/GlobalData.h"

namespace GXFullSalvage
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
		fprintf( stderr, "[GXSALVAGE] button %d, cost %d, seconds %d\n", s_settings.on ? 1 : 0, s_settings.cost, s_settings.seconds );
	}
	return s_settings;
}

}	// namespace GXFullSalvage
