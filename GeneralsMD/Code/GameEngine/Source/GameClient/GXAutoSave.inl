// GXAutoSave.inl
// GeneralsX @feature The game saves itself, see GXAutoSave.h. Included by InGameUI.cpp (a new .cpp would have to be listed in
// GameEngine/CMakeLists.txt, which is inside the SimID digest).

#include "Common/GameState.h"
#include "GameClient/CampaignManager.h"
#include "GameClient/SaveLoadFeedback.h"

#include <sys/types.h>
#include <sys/stat.h>

namespace GXAutoSave
{

static Int s_minutes = -1;						///< GXHud.ini AutoSaveMinutes, -1 = not read yet for this match
static Bool s_counting = FALSE;				///< s_last holds
static UnsignedInt s_last = 0;				///< the frame the count began at: the match's first one seen, or the last save

static Bool canSave()
{
	if (TheGameLogic == nullptr || TheInGameUI == nullptr || TheDisplay == nullptr || TheGameState == nullptr || TheScriptEngine == nullptr)
		return FALSE;
	GXAutoSaveRule::Now now;
	now.inMatch = TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() && !TheGameLogic->isLoadingMap();
	now.alone = TheNetwork == nullptr && !TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isInReplayGame();
	now.paused = TheGameLogic->isGamePaused() || TheInGameUI->isQuitMenuVisible();
	now.inputOff = !TheInGameUI->getInputEnabled();
	now.letterbox = TheDisplay->isLetterBoxed();
	now.movie = TheDisplay->isMoviePlaying();
	now.ending = TheScriptEngine->isGameEnding();
	return GXAutoSaveRule::canSave( now );
}

static AsciiString slotName( Int slot )
{
	AsciiString name;
	name.format( "AutoSave%d.sav", slot + 1 );
	return name;
}

static long long timeOf( const AsciiString &path )
{
#ifdef _WIN32
	struct _stat64 st;
	return _stat64( path.str(), &st ) == 0 ? (long long)st.st_mtime : 0;
#else
	struct stat st;
	return stat( path.str(), &st ) == 0 ? (long long)st.st_mtime : 0;
#endif
}

/// The mission as the save menu names it (PopupSaveLoad.cpp, setEditDescription): the campaign's, else the map's file name.
static UnicodeString matchName()
{
	UnicodeString name;
	Campaign *campaign = TheCampaignManager != nullptr ? TheCampaignManager->getCurrentCampaign() : nullptr;
	if (campaign != nullptr)
	{
		name.format( L"%ls %d", TheGameText->fetch( campaign->m_campaignNameLabel ).str(), TheCampaignManager->getCurrentMissionNumber() + 1 );
		return name;
	}
	const char *leaf = TheGlobalData->m_mapName.reverseFind( '\\' );
	name.translate( AsciiString( leaf != nullptr ? leaf + 1 : TheGlobalData->m_mapName.str() ) );
	if (name.getLength() >= 4 && name.getCharAt( name.getLength() - 4 ) == L'.')
		name.truncateBy( 4 );
	return name;
}

static void save()
{
	long long times[GXAutoSaveRule::SLOTS];
	for (Int i = 0; i < GXAutoSaveRule::SLOTS; ++i)
		times[i] = timeOf( TheGameState->getFilePathInSaveDirectory( slotName( i ) ) );
	const AsciiString file = slotName( GXAutoSaveRule::pickSlot( times ) );

	const UnsignedInt frame = TheGameLogic->getFrame();
	const UnsignedInt seconds = frame / LOGICFRAMES_PER_SECOND;
	UnicodeString clock, words;
	clock.format( L"%u:%02u", seconds / 60, seconds % 60 );
	words.format( L"Auto-save %ls, %ls", clock.str(), matchName().str() );

	const UnsignedInt from = timeGetTime();
	const SaveResult result = TheGameState->saveGame( file, words, SAVE_FILE_TYPE_NORMAL );
	const Bool ok = result.saveCode == SC_OK && appendBuildTrailer( file );		// without it the save is refused on load
	fprintf( stderr, "[GXAUTOSAVE] %s f=%u code=%d in %u ms\n", file.str(), frame, (Int)result.saveCode, (UnsignedInt)timeGetTime() - from );

	if (ok)
		words.format( L"Auto-save %ls", clock.str() );
	else
		words = L"The auto-save failed. Is the disk full?";
	TheInGameUI->messageNoFormat( words );
}

}  // namespace GXAutoSave

void gxAutoSaveReset()
{
	GXAutoSave::s_minutes = -1;
	GXAutoSave::s_counting = FALSE;
}

void gxAutoSaveUpdate()
{
	using namespace GXAutoSave;
	if (!canSave())
		return;
	if (s_minutes < 0)
	{
		static const Bool s_bench = getenv( "GX_BENCH_OUT" ) != nullptr;		// the launcher's benchmark measures the game, not a save
		s_minutes = TheGlobalData->m_headless || s_bench ? 0
			: GXAutoSaveRule::minutes( gxHudSetting( "AutoSaveMinutes", GXAutoSaveRule::DEFAULT_MINUTES ) );
	}
	const UnsignedInt frame = TheGameLogic->getFrame();
	if (!s_counting || frame < s_last)
	{
		s_counting = TRUE;
		s_last = frame;
		return;
	}
	if (!GXAutoSaveRule::due( frame, s_last, s_minutes, LOGICFRAMES_PER_SECOND ))
		return;
	s_last = frame;		// a save that fails is tried again after the same time, not on every frame
	save();
}
