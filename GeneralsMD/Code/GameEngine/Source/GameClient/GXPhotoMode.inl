// GXPhotoMode.inl
// GeneralsX @feature Photo mode, see GXPhotoMode.h. Included by InGameUI.cpp (a new .cpp would have to be listed in
// GameEngine/CMakeLists.txt, which is inside the SimID digest).
// `PhotoMode = 0` in GXHud.ini switches the key off, `UnitEyes = 0` the other one.

#include <vector>

#include "GameClient/GXEyesRule.h"

namespace GXPhoto
{

static Bool s_on = FALSE;
static Bool s_canFreeze = FALSE;		///< not with other people in the match
static Bool s_pausedBefore = FALSE;	///< the match was paused already when the mode began
static Real s_spin = 0.0f;
static UnsignedByte s_keys[256];		///< went down while the mode was on: its repeats and its up are the mode's too
static Bool s_buttons[3];						///< left, middle, right, the same
static Int s_shot = -1;							///< the picture asked for, a ScreenshotFormat
static Int s_cleanFrames = 0;				///< drawn without a word on them since then
static UnsignedInt s_wordsFrom = 0, s_wordsFor = 0;
static const WideChar *s_words = nullptr;		///< nullptr: the help
static DisplayString *s_lines[2] = { nullptr, nullptr };

static Bool s_eyes = FALSE;					///< the camera is on a unit
static std::vector<ObjectID> s_group;	///< the units that were selected
static size_t s_at = 0;
static ObjectID s_seen = INVALID_ID;	///< the one gxEyesSeat told of last
static Real s_back = 0.0f;
static UnsignedInt s_goneFrom = 0;		///< when the unit was lost, 0 = it lives
static UnsignedInt s_eyesFrom = 0, s_eyesDrawn = 0;

enum { GONE_MS = 2000 };
enum { HELP_MS = 9000, WORD_MS = 1500, CLEAN_FRAMES = 4 };		// 4: more than the pictures a swap chain keeps in turn

static void say( const WideChar *words, UnsignedInt ms )
{
	s_words = words;
	s_wordsFrom = timeGetTime();
	s_wordsFor = ms;
}

static void freeStrings()
{
	for (Int i = 0; i < 2; ++i)
	{
		if (s_lines[i] != nullptr && TheDisplayStringManager != nullptr)
			TheDisplayStringManager->freeDisplayString( s_lines[i] );
		s_lines[i] = nullptr;
	}
}

/// nullptr: photo mode may be on now.
static const char *whyNot()
{
	if (TheGameLogic == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() || TheGameLogic->isLoadingMap()
		|| TheInGameUI == nullptr || TheTacticalView == nullptr || TheDisplay == nullptr)
		return "no match";
	if (TheDisplay->isLetterBoxed() || !TheInGameUI->getInputEnabled())
		return "a scene is playing";
	if (TheInGameUI->isQuitMenuVisible() || (TheWindowManager != nullptr && TheWindowManager->winGetModal() != nullptr))
		return "a menu is open";
	if (TheScriptEngine != nullptr && TheScriptEngine->isGameEnding())
		return "the match is over";
	// the host's camera range binds players in a match with other people: no way round it
	if (TheGameLogic->isInMultiplayerGame() && !GXHostCamera::debugRangeAllowed())
		return "not while playing against people";
	return nullptr;
}

static void freeze( Bool still )
{
	if (s_canFreeze && TheGameLogic->isGamePaused() != still)
		TheGameLogic->setGamePaused( still, FALSE, FALSE );
}

/// The unit in turn, or what carries it. nullptr = lost.
static Object *eyesObject()
{
	Object *obj = s_at < s_group.size() ? TheGameLogic->findObjectByID( s_group[s_at] ) : nullptr;
	if (obj == nullptr || obj->isEffectivelyDead())
		return nullptr;
	while (obj->getContainedBy() != nullptr)
		obj = obj->getContainedBy();
	return obj->getDrawable() != nullptr ? obj : nullptr;
}

/// The next living one of the group, by -1 or 1. FALSE = there is no other.
static Bool eyesNext( Int by )
{
	const size_t n = s_group.size(), was = s_at;
	for (size_t i = 1; i < n; ++i)
	{
		s_at = (was + (by > 0 ? i : n - i)) % n;
		if (eyesObject() != nullptr)
		{
			s_goneFrom = 0;
			return TRUE;
		}
	}
	s_at = was;
	return FALSE;
}

static void leave( const char *why )
{
	if (!s_on)
		return;
	s_on = FALSE;
	s_shot = -1;
	s_wordsFor = 0;
	if (s_eyes)
	{
		s_eyes = FALSE;
		const UnsignedInt ms = timeGetTime() - s_eyesFrom;
		fprintf( stderr, "[GXEYES] off after %u ms, %u pictures drawn\n", ms, s_eyesDrawn );
		// the player comes back where the unit is, the battle went on
		if (const Object *obj = whyNot() == nullptr ? eyesObject() : nullptr)
			TheTacticalView->userLookAt( obj->getPosition() );
	}
	freeze( s_pausedBefore );
	if (TheMouse != nullptr)
		TheMouse->setVisibility( TRUE );
	fprintf( stderr, "[GXPHOTO] off: %s\n", why );
}

static const char *enter( Bool eyes )
{
	if (gxHudSetting( eyes ? "UnitEyes" : "PhotoMode", 1 ) == 0)
		return "off in GXHud.ini";
	if (const char *no = whyNot())
		return no;
	if (eyes)
	{
		s_group.clear();
		const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
		for (DrawableListCIt it = selected->begin(); it != selected->end(); ++it)
		{
			const Object *obj = *it != nullptr ? (*it)->getObject() : nullptr;
			if (obj != nullptr && !obj->isEffectivelyDead() && (obj->isLocallyControlled() || TheGameLogic->isInReplayGame()))
				s_group.push_back( obj->getID() );
		}
		s_at = 0;
		if (eyesObject() == nullptr && !eyesNext( 1 ))
		{
			TheInGameUI->message( UnicodeString( L"Select a unit first" ) );
			return "no unit selected";
		}
	}
	// what was being aimed or placed is let go, as Esc would; a scroll that was running stops
	TheInGameUI->setGUICommand( nullptr );
	TheInGameUI->placeBuildAvailable( nullptr, nullptr );
	TheInGameUI->setScrolling( FALSE );
	memset( s_keys, 0, sizeof( s_keys ) );
	memset( s_buttons, 0, sizeof( s_buttons ) );
	s_spin = 0.0f;
	s_shot = -1;
	s_canFreeze = !TheGameLogic->isInMultiplayerGame();
	s_pausedBefore = TheGameLogic->isGamePaused();
	s_on = TRUE;
	s_eyes = eyes;
	s_seen = INVALID_ID;
	s_back = 0.0f;
	s_goneFrom = 0;
	s_eyesFrom = timeGetTime();
	s_eyesDrawn = 0;
	if (!eyes)
		freeze( TRUE );
	say( nullptr, HELP_MS );
	if (eyes)
		fprintf( stderr, "[GXEYES] on, %d units\n", (int)s_group.size() );
	else
		fprintf( stderr, "[GXPHOTO] on\n" );
	return eyes ? "a unit's eyes" : "photo mode on";
}

static Bool held( Int a, Int b ) { return s_keys[a] != 0 || s_keys[b] != 0; }

/// Runs before every other translator (GameClient.cpp): while the mode is on no key and no click reaches the game, except
/// the screenshot keys and the release of what was pressed before.
class Translator : public GameMessageTranslator
{
public:
	virtual GameMessageDisposition translateGameMessage( const GameMessage *msg ) override;
	virtual ~Translator() override {}
};

GameMessageDisposition Translator::translateGameMessage( const GameMessage *msg )
{
	const GameMessage::Type t = msg->getType();
	if (t == GameMessage::MSG_RAW_KEY_DOWN || t == GameMessage::MSG_RAW_KEY_UP)
	{
		const Int key = msg->getArgument( 0 )->integer & 0xff;
		const Int state = msg->getArgument( 1 )->integer;
		if (t == GameMessage::MSG_RAW_KEY_UP)
		{
			const Bool ours = s_keys[key] != 0;
			s_keys[key] = 0;
			return ours ? DESTROY_MESSAGE : KEEP_MESSAGE;
		}
		const Bool repeat = (state & KEY_STATE_AUTOREPEAT) != 0;
		if (!s_on)
		{
			if (repeat && s_keys[key] != 0)
				return DESTROY_MESSAGE;		// Esc still down after it ended the mode must not open the menu
			s_keys[key] = 0;
			return KEEP_MESSAGE;
		}
		if (gxPhotoShotKeyIs( key, state ))
			return KEEP_MESSAGE;
		if (repeat && s_keys[key] == 0)
			return KEEP_MESSAGE;				// went down before the mode began
		s_keys[key] = 1;
		if (repeat)
			return DESTROY_MESSAGE;
		if (key == KEY_ESC || gxPhotoKeyIs( key, state ) || (s_eyes && gxEyesKeyIs( key, state )))
			leave( "the player" );
		else if (key == KEY_SPACE && s_canFreeze)
		{
			const Bool still = !TheGameLogic->isGamePaused();
			freeze( still );
			say( still ? L"The battle stands still" : L"The battle runs", WORD_MS );
		}
		else if (s_eyes && (key == KEY_RIGHT || key == KEY_D))
			eyesNext( 1 );
		else if (s_eyes && (key == KEY_LEFT || key == KEY_A))
			eyesNext( -1 );
		else if (key == KEY_H)
		{
			if (s_words == nullptr && timeGetTime() - s_wordsFrom < s_wordsFor)
				s_wordsFor = 0;
			else
				say( nullptr, HELP_MS );
		}
		return DESTROY_MESSAGE;
	}
	if (t <= GameMessage::MSG_RAW_MOUSE_BEGIN || t >= GameMessage::MSG_RAW_MOUSE_END)
		return KEEP_MESSAGE;

	Int button = -1;
	Bool down = FALSE, up = FALSE;
	switch (t)
	{
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_LEFT_DOUBLE_CLICK:		button = 0; down = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_DOUBLE_CLICK:	button = 1; down = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_DOWN:
		case GameMessage::MSG_RAW_MOUSE_RIGHT_DOUBLE_CLICK:		button = 2; down = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_LEFT_BUTTON_UP:				button = 0; up = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_BUTTON_UP:			button = 1; up = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_RIGHT_BUTTON_UP:			button = 2; up = TRUE; break;
		case GameMessage::MSG_RAW_MOUSE_LEFT_DRAG:						button = 0; break;
		case GameMessage::MSG_RAW_MOUSE_MIDDLE_DRAG:					button = 1; break;
		case GameMessage::MSG_RAW_MOUSE_RIGHT_DRAG:						button = 2; break;
		default: break;
	}
	if (up)
	{
		const Bool ours = s_buttons[button];
		s_buttons[button] = FALSE;
		return ours ? DESTROY_MESSAGE : KEEP_MESSAGE;
	}
	if (down)
	{
		s_buttons[button] = s_on;
		if (s_on && s_eyes && button == 0)
			eyesNext( 1 );
	}
	if (!s_on)
		return (button >= 0 && s_buttons[button]) ? DESTROY_MESSAGE : KEEP_MESSAGE;
	if (t == GameMessage::MSG_RAW_MOUSE_WHEEL)
		s_spin += msg->getArgument( 1 )->real;
	return DESTROY_MESSAGE;
}

}  // namespace GXPhoto

Bool gxPhotoOn() { return GXPhoto::s_on; }

const char *gxPhotoToggle()
{
	if (GXPhoto::s_on)
	{
		GXPhoto::leave( "the key" );
		return "photo mode off";
	}
	return GXPhoto::enter( FALSE );
}

Bool gxEyesOn() { return GXPhoto::s_on && GXPhoto::s_eyes; }

const char *gxEyesToggle()
{
	if (GXPhoto::s_on)
	{
		GXPhoto::leave( "the key" );
		return "a unit's eyes: off";
	}
	return GXPhoto::enter( TRUE );
}

/// A soldier's own head and a jet's own nose would fill the picture. A tank keeps its gun in it.
static Bool gxEyesOwnModelAway( const Object *obj )
{
	return obj->isKindOf( KINDOF_INFANTRY ) || obj->isKindOf( KINDOF_AIRCRAFT );
}

Bool gxEyesSeat( Coord3D *eye, Real *heading, Bool *other )
{
	using namespace GXPhoto;
	const Object *obj = eyesObject();
	if (obj == nullptr)
		return FALSE;
	Matrix3D drawn;
	obj->getDrawable()->getDrawnBase( drawn );		// between two steps of the match, as the unit itself is drawn
	const Vector3 feet = drawn.Get_Translation();
	eye->x = feet.X;
	eye->y = feet.Y;
	eye->z = feet.Z + GXEyesRule::eyeHeight( obj->getGeometryInfo().getMaxHeightAbovePosition(), obj->isKindOf( KINDOF_INFANTRY ),
		obj->isKindOf( KINDOF_AIRCRAFT ) );
	*heading = drawn.Get_Z_Rotation();
	*other = obj->getID() != s_seen;
	if (*other)
		fprintf( stderr, "[GXEYES] %s, %.0f over its feet\n", obj->getTemplate()->getName().str(), eye->z - feet.Z );
	s_seen = obj->getID();
	return TRUE;
}

Real gxEyesBack( Real spin )
{
	GXPhoto::s_back = GXEyesRule::stepBack( GXPhoto::s_back, spin );
	return GXPhoto::s_back;
}

Bool gxEyesCloser() { return GXPhoto::s_buttons[2]; }

const Drawable *gxEyesHidden()
{
	if (!gxEyesOn() || GXPhoto::s_back > 0.0f)
		return nullptr;
	const Object *obj = GXPhoto::eyesObject();
	return obj != nullptr && gxEyesOwnModelAway( obj ) ? obj->getDrawable() : nullptr;
}

void gxPhotoReset()
{
	GXPhoto::leave( "the match ended" );
	GXPhoto::freeStrings();
}

Bool gxPhotoStep()
{
	using namespace GXPhoto;
	if (!s_on)
		return FALSE;
	if (const char *no = whyNot())
	{
		leave( no );
		return FALSE;
	}
	if (TheGameEngine != nullptr && !TheGameEngine->isActive())
		memset( s_keys, 0, sizeof( s_keys ) );		// Alt+Tab: the release of a held key goes to the other window
	if (s_eyes)
	{
		++s_eyesDrawn;
		if (eyesObject() != nullptr)
			s_goneFrom = 0;
		else if (s_goneFrom == 0)
		{
			s_goneFrom = timeGetTime() | 1u;
			say( L"Unit lost", GONE_MS );
		}
		else if (timeGetTime() - s_goneFrom >= GONE_MS && !eyesNext( 1 ))
		{
			leave( "the unit is lost" );
			return FALSE;
		}
	}
	if (TheMouse != nullptr && TheMouse->getVisibility())
		TheMouse->setVisibility( FALSE );
	if (s_shot >= 0 && s_cleanFrames >= CLEAN_FRAMES)
	{
		const ScreenshotFormat format = (ScreenshotFormat)s_shot;
		s_shot = -1;
		TheDisplay->takeScreenShot( format, TheGlobalData->m_jpegQuality );
		say( L"Picture saved in the Screenshots folder", WORD_MS );
		fprintf( stderr, "[GXPHOTO] picture\n" );
	}
	return TRUE;
}

void gxPhotoMoves( Int *ahead, Int *right, Int *up, Bool *fast, Bool *slow )
{
	using namespace GXPhoto;
	*ahead = (held( KEY_W, KEY_UP ) ? 1 : 0) - (held( KEY_S, KEY_DOWN ) ? 1 : 0);
	*right = (held( KEY_D, KEY_RIGHT ) ? 1 : 0) - (held( KEY_A, KEY_LEFT ) ? 1 : 0);
	*up = (held( KEY_E, KEY_PGUP ) ? 1 : 0) - (held( KEY_Q, KEY_PGDN ) ? 1 : 0);
	*fast = TheKeyboard != nullptr && TheKeyboard->isShift();
	*slow = TheKeyboard != nullptr && TheKeyboard->isCtrl();
}

Real gxPhotoTakeSpin()
{
	const Real spin = GXPhoto::s_spin;
	GXPhoto::s_spin = 0.0f;
	return spin;
}

Bool gxPhotoTakesShot( Int format )
{
	if (!GXPhoto::s_on)
		return FALSE;
	GXPhoto::s_shot = format;
	GXPhoto::s_cleanFrames = 0;
	GXPhoto::s_wordsFor = 0;
	return TRUE;
}

void gxPhotoDraw( const AsciiString &fontName )
{
	using namespace GXPhoto;
	if (s_shot >= 0)
	{
		++s_cleanFrames;
		return;
	}
	if (timeGetTime() - s_wordsFrom >= s_wordsFor || TheDisplay == nullptr || TheFontLibrary == nullptr || TheDisplayStringManager == nullptr)
		return;
	const WideChar *lines[2] = { s_words, nullptr };
	if (s_words == nullptr && s_eyes)
	{
		lines[0] = L"Mouse: look     Right button: look closer     Wheel: step back     Left click: next unit you selected";
		lines[1] = s_canFreeze ? L"Space: stop the battle or let it run     F12: take a picture     H: this help     Esc: back to the game"
			: L"F12: take a picture     H: this help     Esc: back to the game";
	}
	else if (s_words == nullptr)
	{
		lines[0] = L"Mouse: look     W A S D: fly     E, Q: up, down     Wheel: zoom     Shift: fast     Ctrl: slow";
		lines[1] = s_canFreeze ? L"F12: take the picture     Space: let the battle run or stop it     H: this help     Esc: back to the game"
			: L"F12: take the picture     H: this help     Esc: back to the game";
	}
	const Int screenW = TheDisplay->getWidth(), screenH = TheDisplay->getHeight();
	const Int points = screenH / 72 < 11 ? 11 : screenH / 72;
	GameFont *font = TheFontLibrary->getFont( fontName, points, TRUE );
	if (font == nullptr)
		return;
	Int w[2] = { 0, 0 }, h[2] = { 0, 0 }, wide = 0, tall = 0;
	for (Int i = 0; i < 2 && lines[i] != nullptr; ++i)
	{
		if (s_lines[i] == nullptr)
			s_lines[i] = TheDisplayStringManager->newDisplayString();
		if (s_lines[i] == nullptr)
			return;
		s_lines[i]->setFont( font );
		s_lines[i]->setText( UnicodeString( lines[i] ) );
		s_lines[i]->getSize( &w[i], &h[i] );
		wide = w[i] > wide ? w[i] : wide;
		tall += h[i];
	}
	Int y = screenH - tall - points * 3;
	TheDisplay->drawFillRect( (screenW - wide) / 2 - points, y - points / 2, wide + points * 2, tall + points, GameMakeColor( 0, 0, 0, 150 ) );
	for (Int i = 0; i < 2 && lines[i] != nullptr; ++i)
	{
		s_lines[i]->draw( (screenW - w[i]) / 2, y, GameMakeColor( 255, 255, 255, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
		y += h[i];
	}
}

GameMessageTranslator *gxNewPhotoTranslator()
{
	return MSGNEW( "GameClientSubsystem" ) GXPhoto::Translator;
}
