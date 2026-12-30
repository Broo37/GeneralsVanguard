// GXSceneSkip.inl
// GeneralsX @feature Space skips a mission's scene, see GXSceneSkip.h. Included by InGameUI.cpp (a new .cpp would have to be
// listed in GameEngine/CMakeLists.txt, which is inside the SimID digest).

namespace GXSceneSkip
{

static Bool s_on = FALSE;
static Int s_wanted = -1;							///< GXHud.ini SceneSkip, -1 = not read yet for this match
static Bool s_spaceOurs = FALSE;			///< Space went down here: its repeats and its up are ours too
static Int s_muted = 0;								///< the kinds of sound the skip turned off
static UnsignedInt s_fromFrame = 0, s_fromMs = 0;
static DisplayString *s_words = nullptr;

static Bool canSkip()
{
	if (TheGameLogic == nullptr || TheInGameUI == nullptr || TheDisplay == nullptr || TheFramePacer == nullptr)
		return FALSE;
	GXSceneSkipRule::Now now;
	now.inMatch = TheGameLogic->isInGame() && !TheGameLogic->isInShellGame() && !TheGameLogic->isLoadingMap();
	now.alone = TheNetwork == nullptr && !TheGameLogic->isInMultiplayerGame() && !TheGameLogic->isInReplayGame();
	now.paused = TheGameLogic->isGamePaused() || TheInGameUI->isQuitMenuVisible();
	now.inputOff = !TheInGameUI->getInputEnabled();
	now.letterbox = TheDisplay->isLetterBoxed();
	now.movie = TheDisplay->isMoviePlaying();
	if (!GXSceneSkipRule::canSkip( now ))
		return FALSE;
	if (s_wanted < 0)
		s_wanted = gxHudSetting( "SceneSkip", 1 ) != 0 ? 1 : 0;
	return s_wanted == 1;
}

static void start()
{
	s_on = TRUE;
	s_fromFrame = TheGameLogic->getFrame();
	s_fromMs = timeGetTime();
	TheFramePacer->setSceneSkip( TRUE );
	s_muted = 0;
	if (TheAudio != nullptr)
	{
		// a voice line said twenty times too fast is noise; the music plays on
		static const Int KINDS[] = { AudioAffect_Sound, AudioAffect_Sound3D, AudioAffect_Speech };
		for (size_t i = 0; i < ARRAY_SIZE( KINDS ); ++i)
			if (TheAudio->isOn( (AudioAffect)KINDS[i] ))
				s_muted |= KINDS[i];
		if (s_muted != 0)
			TheAudio->setOn( FALSE, (AudioAffect)s_muted );
		TheAudio->stopAudio( AudioAffect_Speech );
	}
	fprintf( stderr, "[GXSKIP] scene skipped from f=%u\n", s_fromFrame );
}

static void stop( const char *why )
{
	if (!s_on)
		return;
	s_on = FALSE;
	if (TheFramePacer != nullptr)
		TheFramePacer->setSceneSkip( FALSE );
	if (TheAudio != nullptr && s_muted != 0)
		TheAudio->setOn( TRUE, (AudioAffect)s_muted );
	s_muted = 0;
	const UnsignedInt frame = TheGameLogic != nullptr ? TheGameLogic->getFrame() : 0;
	fprintf( stderr, "[GXSKIP] over (%s) f=%u, %u ticks in %u ms\n", why, frame, frame - s_fromFrame, (UnsignedInt)timeGetTime() - s_fromMs );
}

/// Before the windows (GameClient.cpp): they drop every key but Esc while a map has the controls.
class Translator : public GameMessageTranslator
{
public:
	virtual GameMessageDisposition translateGameMessage( const GameMessage *msg ) override;
	virtual ~Translator() override {}
};

GameMessageDisposition Translator::translateGameMessage( const GameMessage *msg )
{
	const GameMessage::Type t = msg->getType();
	if ((t != GameMessage::MSG_RAW_KEY_DOWN && t != GameMessage::MSG_RAW_KEY_UP) || (msg->getArgument( 0 )->integer & 0xff) != KEY_SPACE)
		return KEEP_MESSAGE;
	if (t == GameMessage::MSG_RAW_KEY_UP)
	{
		const Bool ours = s_spaceOurs;
		s_spaceOurs = FALSE;
		return ours ? DESTROY_MESSAGE : KEEP_MESSAGE;
	}
	if ((msg->getArgument( 1 )->integer & KEY_STATE_AUTOREPEAT) != 0)
		return s_spaceOurs ? DESTROY_MESSAGE : KEEP_MESSAGE;		// held past the scene's end it must not jump to the last alarm
	s_spaceOurs = canSkip();
	if (s_spaceOurs && !s_on)
		start();
	return s_spaceOurs ? DESTROY_MESSAGE : KEEP_MESSAGE;
}

}  // namespace GXSceneSkip

Bool gxSceneSkipOn() { return GXSceneSkip::s_on; }

void gxSceneSkipUpdate()
{
	if (GXSceneSkip::s_on && !GXSceneSkip::canSkip())
		GXSceneSkip::stop( "the scene ended" );
}

void gxSceneSkipFree()
{
	if (GXSceneSkip::s_words != nullptr && TheDisplayStringManager != nullptr)
		TheDisplayStringManager->freeDisplayString( GXSceneSkip::s_words );
	GXSceneSkip::s_words = nullptr;
}

void gxSceneSkipReset()
{
	GXSceneSkip::stop( "the match ended" );
	GXSceneSkip::s_wanted = -1;
	gxSceneSkipFree();
}

void gxSceneSkipDraw( const AsciiString &fontName )
{
	if (!GXSceneSkip::canSkip() || TheFontLibrary == nullptr || TheDisplayStringManager == nullptr)
		return;
	const Int screenW = TheDisplay->getWidth(), screenH = TheDisplay->getHeight();
	const Int points = screenH / 90 < 10 ? 10 : screenH / 90;
	GameFont *font = TheFontLibrary->getFont( fontName, points, TRUE );
	if (font == nullptr)
		return;
	if (GXSceneSkip::s_words == nullptr)
		GXSceneSkip::s_words = TheDisplayStringManager->newDisplayString();
	if (GXSceneSkip::s_words == nullptr)
		return;
	GXSceneSkip::s_words->setFont( font );
	GXSceneSkip::s_words->setText( UnicodeString( GXSceneSkip::s_on ? L"Skipping..." : L"Space: skip" ) );
	Int w = 0, h = 0;
	GXSceneSkip::s_words->getSize( &w, &h );
	GXSceneSkip::s_words->draw( screenW - w - points * 2, screenH - h - points * 2, GameMakeColor( 200, 200, 200, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
}

GameMessageTranslator *gxNewSceneSkipTranslator()
{
	return MSGNEW( "GameClientSubsystem" ) GXSceneSkip::Translator;
}
