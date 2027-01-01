// GXQuickSave.inl
// GeneralsX @feature Quick save and quick load, see GXQuickSave.h. Included by InGameUI.cpp after GXAutoSave.inl, whose helpers
// it shares (a new .cpp would have to be listed in GameEngine/CMakeLists.txt, which is inside the SimID digest).

#include "Common/GameEngine.h"
#include "GameClient/GXQuickSave.h"
#include "GameClient/Shell.h"

namespace GXQuickSave
{

static const char *const FILE_NAME = "QuickSave.sav";

static Int s_on = -1;									///< GXHud.ini QuickSave, -1 = not read yet for this match
static Bool s_saveAsked = FALSE;			///< the key was pressed: save between the next two frames
static Bool s_loadAsked = FALSE;			///< the key was pressed twice: load at the engine's next update
static Bool s_confirm = FALSE;				///< "press again" is up
static UnsignedInt s_confirmMs = 0;		///< since when
static AvailableGameInfo s_load;			///< the save a load was asked for

static void say( const UnicodeString &words )
{
	if (TheInGameUI != nullptr)
		TheInGameUI->messageNoFormat( words );
}

static Bool canLoad()
{
	if (TheGameLogic == nullptr || TheInGameUI == nullptr || TheDisplay == nullptr || TheGameState == nullptr)
		return FALSE;
	GXQuickSaveRule::LoadNow now;
	now.inMatch = TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() && !TheGameLogic->isLoadingMap();
	now.alone = TheNetwork == nullptr && !TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isInReplayGame();
	now.menu = TheInGameUI->isQuitMenuVisible();
	now.movie = TheDisplay->isMoviePlaying();
	return GXQuickSaveRule::canLoad( now );
}

/// What the quick save file says about itself. FALSE: there is none, or it cannot be read.
static Bool readInfo( SaveGameInfo *info )
{
	if (GXAutoSave::timeOf( TheGameState->getFilePathInSaveDirectory( AsciiString( FILE_NAME ) ) ) == 0)
		return FALSE;
	try
	{
		TheGameState->getSaveGameInfoFromFile( AsciiString( FILE_NAME ), info );
	}
	catch (...)
	{
		return FALSE;
	}
	return info->date.year != 0;		// a zero year: the file was read but holds no game (GameEngine.cpp, autoLoadLatestSaveOnce)
}

static void save()
{
	const AsciiString file( FILE_NAME );
	const UnsignedInt frame = TheGameLogic->getFrame();
	const UnsignedInt seconds = frame / LOGICFRAMES_PER_SECOND;
	UnicodeString clock, words, key;
	clock.format( L"%u:%02u", seconds / 60, seconds % 60 );
	words.format( L"Quick save %ls, %ls", clock.str(), GXAutoSave::matchName().str() );

	const UnsignedInt from = timeGetTime();
	const SaveResult result = TheGameState->saveGame( file, words, SAVE_FILE_TYPE_NORMAL );
	const Bool ok = result.saveCode == SC_OK && appendBuildTrailer( file );		// without it the save is refused on load
	fprintf( stderr, "[GXQUICKSAVE] %s f=%u code=%d in %u ms\n", file.str(), frame, (Int)result.saveCode, (UnsignedInt)timeGetTime() - from );

	key.translate( AsciiString( gxQuickLoadKeyText() ) );
	if (!ok)
		words = L"The quick save failed. Is the disk full?";
	else if (key.isEmpty())
		words.format( L"Quick save %ls", clock.str() );
	else
		words.format( L"Quick save %ls  (%ls goes back to it)", clock.str(), key.str() );
	say( words );
}

/// The gate's Yes comes back here (a message box callback takes no arguments, hence the static s_load).
static void loadThroughGate()
{
	if (gateSaveLoad( s_load.filename, loadThroughGate ))
		return;
	const AvailableGameInfo info = s_load;		// a copy: the load resets the engine, and with it this match's state
	const SaveCode result = TheGameState->loadGame( info );
	fprintf( stderr, "[GXQUICKSAVE] load %s code=%d\n", info.filename.str(), (Int)result );
	presentLoadResult( result, info.filename );
	if (result != SC_OK)		// as the Load menu does (PopupSaveLoad.cpp, doLoadGame): nothing is left to go back to
	{
		if (TheGameLogic->isInGame())
			TheGameLogic->clearGameData( FALSE );
		TheGameEngine->reset();
		TheShell->showShell( TRUE );
	}
}

}  // namespace GXQuickSave

bool gxQuickSaveOn()
{
	using namespace GXQuickSave;
	if (s_on < 0)
		s_on = gxHudSetting( "QuickSave", 1 ) != 0 ? 1 : 0;
	return s_on > 0;
}

const char *gxQuickSaveKey()
{
	using namespace GXQuickSave;
	if (!GXAutoSave::canSave())
	{
		say( L"No quick save right now." );
		return "quick save: not now";
	}
	s_saveAsked = TRUE;
	return "quick save asked";
}

const char *gxQuickLoadKey()
{
	using namespace GXQuickSave;
	if (!canLoad())
		return "quick load: not now";
	SaveGameInfo info;
	if (!readInfo( &info ))
	{
		UnicodeString words, key;
		key.translate( AsciiString( gxQuickSaveKeyText() ) );
		if (key.isEmpty())
			words = L"There is no quick save yet.";
		else
			words.format( L"There is no quick save yet. %ls makes one.", key.str() );
		say( words );
		s_confirm = FALSE;
		return "quick load: no save";
	}
	const UnsignedInt now = timeGetTime();
	if (!GXQuickSaveRule::confirmed( s_confirm, now, s_confirmMs ))
	{
		s_confirm = TRUE;
		s_confirmMs = now;
		UnicodeString words, key;
		key.translate( AsciiString( gxQuickLoadKeyText() ) );
		words.format( L"Go back to \"%ls\"? Press %ls again.", info.description.str(), key.str() );
		say( words );
		return "quick load asks";
	}
	s_confirm = FALSE;
	s_load.filename = FILE_NAME;
	s_load.saveGameInfo = info;
	s_load.next = nullptr;
	s_load.prev = nullptr;
	s_loadAsked = TRUE;
	return "quick load asked";
}

void gxQuickSaveUpdate()
{
	using namespace GXQuickSave;
	if (!s_saveAsked)
		return;
	s_saveAsked = FALSE;
	if (GXAutoSave::canSave())
		save();
}

void gxQuickLoadUpdate()
{
	using namespace GXQuickSave;
	if (!s_loadAsked)
		return;
	s_loadAsked = FALSE;
	if (canLoad())
		loadThroughGate();
}

void gxQuickSaveReset()
{
	using namespace GXQuickSave;
	s_on = -1;
	s_saveAsked = FALSE;
	s_loadAsked = FALSE;
	s_confirm = FALSE;
}
