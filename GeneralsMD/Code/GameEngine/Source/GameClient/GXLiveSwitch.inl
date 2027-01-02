// GXLiveSwitch.inl
// GeneralsX @feature The values behind Options > Battle looks, see GXLiveSwitch.h. Included by InGameUI.cpp (a new .cpp
// would have to be listed in GameEngine/CMakeLists.txt, which is inside the SimID digest).

#include "GameClient/GXLiveSwitch.h"
#include "GameClient/GXLiveSwitchShow.h"
#include "GameClient/GXSpectatorHud.h"		// reads and replaces GXHud.ini safely

/// Set up before any constructor runs, so a GXForgetSwitch of another file can sign up at any time.
static GXForgetSwitch *s_gxForget = nullptr;

GXForgetSwitch::GXForgetSwitch( Int *kept ) : value( kept ), next( s_gxForget )
{
	s_gxForget = this;
}

void GXForgetSwitch::all()
{
	for (GXForgetSwitch *f = s_gxForget; f != nullptr; f = f->next)
		*f->value = -1;
}

Bool gxLiveSwitchesOn()
{
	return gxHudSetting( "LiveSwitches", 1 ) != 0;
}

void gxLiveSwitchRead( Int *picked )
{
	for (Int s = 0; s < GXLiveSwitch::COUNT; ++s)
		picked[s] = GXLiveSwitch::pickOf( s, gxHudSetting( GXLiveSwitch::ROWS[s].key, GXLiveSwitch::ROWS[s].normal ) );
}

Bool gxHudReplaceLines( const std::vector< std::pair< std::string, Int > > &lines )
{
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXHud.ini" );
	std::string text;
	Int err = 0;
	if (GXSpectatorHud::readWholeFile( path.str(), text, &err ) == GXSpectatorHud::FILE_UNREADABLE)
		return FALSE;
	std::string out = text;
	for (const std::pair< std::string, Int > &line : lines)
		out = GXSpectatorHud::mergeSetting( out, line.first, std::to_string( line.second ) );
	if (out == text)
		return TRUE;
	std::string tmp;
	FILE *f = gxCreateTempFor( path.str(), tmp );
	if (f == nullptr)
		return FALSE;
	if (fwrite( out.data(), 1, out.size(), f ) != out.size())
	{
		fclose( f );
		remove( tmp.c_str() );
		return FALSE;
	}
	return gxCommitAndReplace( f, tmp.c_str(), path.str() );
}

void gxLiveSwitchSave( const Int *picked )
{
	Int before[GXLiveSwitch::COUNT];
	gxLiveSwitchRead( before );
	std::vector< std::pair< std::string, Int > > lines;
	for (Int s = 0; s < GXLiveSwitch::COUNT; ++s)
		if (picked[s] != before[s])		// a number the page has no word for stays, until the player picks another
		{
			lines.emplace_back( GXLiveSwitch::ROWS[s].key, GXLiveSwitch::valueOf( s, picked[s] ) );
			fprintf( stderr, "[GXLIVE] %s = %d\n", lines.back().first.c_str(), lines.back().second );
		}
	if (lines.empty())
		return;
	if (gxHudReplaceLines( lines ))
		GXForgetSwitch::all();
	else
		fprintf( stderr, "[GXLIVE] GXHud.ini cannot be written: nothing changed\n" );
}
