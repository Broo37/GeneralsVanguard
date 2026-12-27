// GXPhotoMode.inl
// GeneralsX @feature Photo mode, see GXPhotoMode.h. Included by InGameUI.cpp (a new .cpp would have to be listed in
// GameEngine/CMakeLists.txt, which is inside the SimID digest).
// `PhotoMode = 0` in GXHud.ini switches the key off. All of the unit's eyes is on the Options screen's First Person page.

#include <vector>

#include "GameClient/GXEyesRule.h"
#include "GameClient/GXFirstPersonRule.h"
#include "GameClient/GXGunView.h"
#include "GameClient/GXSpectatorHud.h"		// reads and replaces GXHud.ini safely
#include "GameLogic/GXFootRule.h"
#include "GameLogic/GXPlaySoldier.h"
#include "GameLogic/TerrainLogic.h"
#include "Common/DrawModule.h"
#include "WWMath/obbox.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/BodyModule.h"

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
enum { LINES = 4 };
static DisplayString *s_lines[LINES] = {};	///< two of the help, the played soldier's health, how far the sight's middle is

static Bool s_eyes = FALSE;					///< the camera is on a unit
static std::vector<ObjectID> s_group;	///< the units that were selected
static size_t s_at = 0;
static ObjectID s_seen = INVALID_ID;	///< the one gxEyesSeat told of last
static Real s_back = 0.0f;
static Bool s_closer = FALSE;				///< the right button, held or switched on
static UnsignedInt s_goneFrom = 0;		///< when the unit was lost, 0 = it lives
static UnsignedInt s_eyesFrom = 0, s_eyesDrawn = 0;

static ObjectID s_play = INVALID_ID;	///< the soldier the keys walk
static UnsignedInt s_playTick = 0;		///< the tick the picture was last asked about
static Int s_playAt = 0;							///< what is in the middle: 0 nothing, 1 an enemy in reach, 2 one too far, 3 a friend
struct PlayOrder
{
	Int keys;
	Real heading;
	ObjectID target;
	Coord3D spot;
};
static PlayOrder s_playSent;
static Bool s_drive = FALSE;					///< it is a tank or a car
static Coord3D s_driveSpot = { 0.0f, 0.0f, 0.0f };	///< what the player looks at, however far

enum { GONE_MS = 2000 };

static Int setting( GXFirstPersonRule::Setting s ) { return gxFirstPerson( s ); }
enum { HELP_MS = 9000, WORD_MS = 1500, CLEAN_FRAMES = 4 };		// 4: more than the pictures a swap chain keeps in turn

static void say( const WideChar *words, UnsignedInt ms )
{
	s_words = words;
	s_wordsFrom = timeGetTime();
	s_wordsFor = ms;
}

static void freeStrings()
{
	for (Int i = 0; i < LINES; ++i)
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

static void playSend( const PlayOrder &order )
{
	s_playSent = order;
	GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_GX_PLAY_SOLDIER );
	msg->appendObjectIDArgument( s_play );
	msg->appendIntegerArgument( order.keys );
	msg->appendRealArgument( order.heading );
	msg->appendObjectIDArgument( order.target );
	msg->appendLocationArgument( order.spot );
}

static void playStop()
{
	if (s_play == INVALID_ID)
		return;
	PlayOrder none = { 0, 0.0f, INVALID_ID, { 0.0f, 0.0f, 0.0f } };
	playSend( none );
	s_play = INVALID_ID;
}

/// May the player walk or drive the unit he looks out of?
static Object *playable()
{
	Object *obj = s_at < s_group.size() ? TheGameLogic->findObjectByID( s_group[s_at] ) : nullptr;
	return (TheGameLogic->isInSinglePlayerGame() || TheGameLogic->isInSkirmishGame()) && obj != nullptr
		&& setting( gxFootDrives( obj ) ? GXFirstPersonRule::DRIVE : GXFirstPersonRule::PLAY ) != 0 && obj->isLocallyControlled() && gxFootCan( obj, ThePlayerList->getLocalPlayer() ) ? obj : nullptr;
}

static void playToggle()
{
	if (s_play != INVALID_ID)
	{
		playStop();
		say( s_drive ? L"The crew drives again" : L"The soldier is on its own again", WORD_MS );
		return;
	}
	const Object *obj = playable();
	if (obj == nullptr)
	{
		say( L"Only your own soldiers on foot, tanks and cars can be played", GONE_MS );
		return;
	}
	s_play = obj->getID();
	s_playTick = 0;
	s_playAt = 0;
	memset( &s_playSent, 0, sizeof( s_playSent ) );
	s_drive = gxFootDrives( obj );
	s_driveSpot = *obj->getPosition();
	if (s_drive && s_back <= 0.0f && setting( GXFirstPersonRule::DRIVE_BEHIND ) != 0)
		s_back = GXEyesRule::behindTank( obj->getGeometryInfo().getMajorRadius() );
	if (setting( GXFirstPersonRule::HELP ) != 0)
		say( nullptr, HELP_MS );
	else
		say( s_drive ? L"You drive" : L"You play this soldier", WORD_MS );
}

static void leave( const char *why )
{
	if (!s_on)
		return;
	playStop();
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
	if (!eyes && gxHudSetting( "PhotoMode", 1 ) == 0)
		return "off in GXHud.ini";
	if (const char *no = whyNot())
		return no;
	if (eyes && setting( GXFirstPersonRule::ON ) == 0)
	{
		TheInGameUI->message( UnicodeString( L"First person is off: Options, First Person" ) );
		return "off on the Options screen";
	}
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
	s_closer = FALSE;
	s_goneFrom = 0;
	s_eyesFrom = timeGetTime();
	s_eyesDrawn = 0;
	if (!eyes)
		freeze( TRUE );
	if (!eyes || setting( GXFirstPersonRule::HELP ) != 0)
		say( nullptr, HELP_MS );
	else
		s_wordsFor = 0;
	if (eyes && setting( GXFirstPersonRule::PLAY_AT_ONCE ) != 0 && playable() != nullptr)
		playToggle();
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
		else if (s_eyes && key == KEY_E)
			playToggle();
		else if (s_canFreeze && (key == KEY_P || (key == KEY_SPACE && s_play == INVALID_ID)))
		{
			const Bool still = !TheGameLogic->isGamePaused();
			freeze( still );
			say( still ? L"The battle stands still" : L"The battle runs", WORD_MS );
		}
		else if (s_play != INVALID_ID && key != KEY_H)
			{}		// a key of the soldier: gxPlayAim reads what is held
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
		if (button == 2 && setting( GXFirstPersonRule::CLOSER_STAYS ) == 0)
			s_closer = FALSE;
		return ours ? DESTROY_MESSAGE : KEEP_MESSAGE;
	}
	if (down)
	{
		s_buttons[button] = s_on;
		if (s_on && s_eyes && button == 2)
			s_closer = setting( GXFirstPersonRule::CLOSER_STAYS ) == 0 || !s_closer;
		if (s_on && s_eyes && button == 0 && s_play == INVALID_ID)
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

static Bool gxGunTurns( const Object *obj )
{
	const AIUpdateInterface *ai = obj->getAIUpdateInterface();
	const WhichTurretType turret = ai != nullptr ? ai->getWhichTurretForCurWeapon() : TURRET_INVALID;
	return turret != TURRET_INVALID && ai->getTurretTurnRate( turret ) > 0.0f;
}

/// How tall it looks. One whose gun cannot turn has it, or its rider, right in front of the eyes: those sit over the model there,
/// which is higher than the size the match counts with.
static Real gxEyesTall( const Object *obj, Real feet )
{
	const Real tall = obj->getGeometryInfo().getMaxHeightAbovePosition();
	if (!obj->isKindOf( KINDOF_VEHICLE ) || obj->isKindOf( KINDOF_AIRCRAFT ) || gxGunTurns( obj ))
		return tall;
	DrawModule **draw = obj->getDrawable()->getDrawModules();
	const ObjectDrawInterface *model = draw != nullptr && *draw != nullptr ? (*draw)->getObjectDrawInterface() : nullptr;
	OBBoxClass box;
	if (model == nullptr || !model->clientOnly_getRenderObjBoundBox( &box ))
		return tall;
	Vector3 half;
	box.Compute_Axis_Aligned_Extent( &half );
	const Real top = box.Center.Z + half.Z - feet;
	return top < tall ? tall : top > tall + 12.0f ? tall + 12.0f : top;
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
	eye->z = feet.Z + GXEyesRule::eyeHeight( gxEyesTall( obj, feet.Z ), obj->isKindOf( KINDOF_INFANTRY ),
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

Bool gxEyesCloser() { return GXPhoto::s_closer; }

//-------------------------------------------------------------------------------------------------
// The First Person page
//-------------------------------------------------------------------------------------------------
static Int s_gxFirstPerson[GXFirstPersonRule::COUNT];
static Bool s_gxFirstPersonRead = FALSE;

Int gxFirstPerson( Int setting )
{
	using namespace GXFirstPersonRule;
	if (setting < 0 || setting >= COUNT)
		return 0;
	if (!s_gxFirstPersonRead)
	{
		s_gxFirstPersonRead = TheGlobalData != nullptr;
		for (Int i = 0; i < COUNT; ++i)
			s_gxFirstPerson[i] = inRange( i, gxHudSetting( ROWS[i].key, ROWS[i].normal ) );
	}
	return s_gxFirstPerson[setting];
}

/// Only the lines that change, the rest of the file stays as it is. A file that cannot be read is left alone.
void gxFirstPersonSave( const Int *values )
{
	using namespace GXFirstPersonRule;
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXHud.ini" );
	std::string text;
	Int err = 0;
	const Bool readable = GXSpectatorHud::readWholeFile( path.str(), text, &err ) != GXSpectatorHud::FILE_UNREADABLE;
	std::string out = text;
	for (Int i = 0; i < COUNT; ++i)
	{
		const Int value = inRange( i, values[i] );
		if (value != gxFirstPerson( i ))
			out = GXSpectatorHud::mergeSetting( out, ROWS[i].key, std::to_string( value ) );
		s_gxFirstPerson[i] = value;
	}
	if (out == text)
		return;
	std::string tmp;
	FILE *f = readable ? gxCreateTempFor( path.str(), tmp ) : nullptr;
	Bool done = FALSE;
	if (f != nullptr)
	{
		if (fwrite( out.data(), 1, out.size(), f ) == out.size())
			done = gxCommitAndReplace( f, tmp.c_str(), path.str() );
		else
		{
			fclose( f );
			remove( tmp.c_str() );
		}
	}
	fprintf( stderr, "[GXFIRST] settings %s\n", done ? "saved in GXHud.ini" : "not saved, they count until the game ends" );
}

/// The gun of the soldier the player looks out of, GXGunRule::NONE if it shows none.
static GXGunRule::Kind gxGunOf( const Object *unit )
{
	const Weapon *weapon = unit != nullptr ? unit->getCurrentWeapon() : nullptr;
	if (weapon == nullptr)
		return GXGunRule::NONE;
	const WeaponTemplate *t = weapon->getTemplate();
	GXGunRule::Facts f;
	const AsciiString name = t->getName();
	f.soldier = unit->getTemplate()->getName().str();
	f.weapon = name.str();
	f.projectile = t->getProjectileTemplate() != nullptr ? t->getProjectileTemplate()->getName().str() : "";
	f.laser = weapon->isLaser();
	f.range = t->getUnmodifiedAttackRange();
	f.clip = t->getClipSize();
	switch (t->getDamageType())
	{
		case DAMAGE_FLAME:						f.harm = GXGunRule::HARM_FLAME; break;
		case DAMAGE_POISON:						f.harm = GXGunRule::HARM_POISON; break;
		case DAMAGE_INFANTRY_MISSILE:	f.harm = GXGunRule::HARM_MISSILE; break;
		case DAMAGE_PARTICLE_BEAM:		f.harm = GXGunRule::HARM_BEAM; break;
		case DAMAGE_STATUS:						f.harm = GXGunRule::HARM_NOTHING; break;
		default:											f.harm = GXGunRule::HARM_OTHER; break;
	}
	return GXGunRule::kindOf( f );
}

/// The soldier whose hands the picture shows: in its own eyes, not from behind and not in a vehicle.
static const Object *gxGunSoldier()
{
	using namespace GXPhoto;
	if (!gxEyesOn() || s_back > 0.0f || setting( GXFirstPersonRule::GUN ) == 0)
		return nullptr;
	const Object *unit = eyesObject();
	return unit != nullptr && unit->getID() == s_group[s_at] && unit->isKindOf( KINDOF_INFANTRY ) ? unit : nullptr;
}

Real gxEyesLens( Bool closer )
{
	const Real wide = GXFirstPersonRule::ROWS[GXFirstPersonRule::VIEW_WIDTH].normal == gxFirstPerson( GXFirstPersonRule::VIEW_WIDTH )
		? GXEyesRule::LENS : DEG_TO_RADF( (Real)gxFirstPerson( GXFirstPersonRule::VIEW_WIDTH ) );
	if (!closer)
		return wide;
	const GXGunRule::Kind gun = gxGunOf( gxGunSoldier() );
	return gun != GXGunRule::NONE ? GXGunRule::closerLens( gun ) : GXEyesRule::LENS_CLOSER;
}

void gxEyesMouse( Real *right, Real *down )
{
	const Real speed = gxFirstPerson( GXFirstPersonRule::MOUSE_SPEED ) / 100.0f;
	*right *= speed;
	*down *= gxFirstPerson( GXFirstPersonRule::TURNED ) != 0 ? -speed : speed;
}

Bool gxGunWanted( GXGunView *view )
{
	using namespace GXPhoto;
	const Object *unit = gxGunSoldier();
	const GXGunRule::Kind gun = gxGunOf( unit );
	if (gun == GXGunRule::NONE)
		return FALSE;
	const Weapon *weapon = unit->getCurrentWeapon();
	const WeaponStatus status = weapon->getStatus();
	const UnsignedInt now = TheGameLogic->getFrame(), next = weapon->getPossibleNextShotFrame();
	const Real wait = next > now ? (next - now) * SECONDS_PER_LOGICFRAME_REAL : 0.0f;
	const Bool ready = status == READY_TO_FIRE || status == PRE_ATTACK;

	view->unit = unit->getID();
	view->gun = gun;
	view->aiming = s_closer;
	view->scope = s_closer && gun == GXGunRule::SNIPER && setting( GXFirstPersonRule::SCOPE ) != 0;
	// the hands go down for a wait one can see; a bottle is gone, the next one comes up
	const Bool one = gun == GXGunRule::LAUNCHER || gun == GXGunRule::BOTTLE;
	const Bool waits = wait > 0.35f && (one ? !ready : status == RELOADING_CLIP);
	view->down = !waits ? 0.0f : gun == GXGunRule::BOTTLE ? 1.0f : GXGunRule::DIP;
	view->loaded = ready;
	view->toxic = weapon->getDamageType() == DAMAGE_POISON;
	view->moves = setting( GXFirstPersonRule::GUN_MOVES ) != 0;
	view->kicks = setting( GXFirstPersonRule::GUN_KICKS ) != 0;
	view->size = setting( GXFirstPersonRule::GUN_SIZE ) / 100.0f;
	view->shotFrame = unit->getLastShotFiredFrame();
	view->frame = now;
	view->still = TheGameLogic->isGamePaused();
	Matrix3D drawn;
	unit->getDrawable()->getDrawnBase( drawn );
	const Vector3 feet = drawn.Get_Translation();
	view->x = feet.X;
	view->y = feet.Y;

	const char *name = unit->getTemplate()->getName().str();
	static const UnsignedByte LOOKS[3][2][3] = {
		{ { 118, 116, 88 }, { 66, 64, 56 } },			// America: sleeves, gloves
		{ { 96, 104, 68 }, { 84, 66, 48 } },			// China
		{ { 172, 150, 112 }, { 178, 130, 96 } } };	// GLA: bare hands
	const Int army = GXGunRule::has( name, "gla" ) ? 2 : GXGunRule::has( name, "china" ) ? 1 : 0;
	memcpy( view->sleeve, LOOKS[army][0], 3 );
	memcpy( view->hands, LOOKS[army][1], 3 );
	return TRUE;
}

/// The gunner's sight: the right button in the tank the player drives. The barrel would stand in the middle of it.
static Bool gxSightUp() { return gxPlayOn() && GXPhoto::s_drive && GXPhoto::s_closer && GXPhoto::s_back <= 0.0f; }

const Drawable *gxEyesOver()
{
	const Object *obj = gxEyesOn() && GXPhoto::s_back <= 0.0f ? GXPhoto::eyesObject() : nullptr;
	return obj != nullptr && obj->isKindOf( KINDOF_VEHICLE ) && !gxEyesOwnModelAway( obj ) ? obj->getDrawable() : nullptr;
}

const Drawable *gxEyesHidden()
{
	if (!gxEyesOn() || GXPhoto::s_back > 0.0f)
		return nullptr;
	const Object *obj = GXPhoto::eyesObject();
	return obj != nullptr && (gxEyesOwnModelAway( obj ) || gxSightUp()) ? obj->getDrawable() : nullptr;
}

Bool gxPlayOn() { return GXPhoto::s_on && GXPhoto::s_play != INVALID_ID; }

const Drawable *gxPlayOwn()
{
	const Object *obj = gxPlayOn() ? TheGameLogic->findObjectByID( GXPhoto::s_play ) : nullptr;
	return obj != nullptr ? obj->getDrawable() : nullptr;
}

Bool gxPlayAsks()
{
	if (!gxPlayOn() || TheGameLogic->isGamePaused() || GXPhoto::s_playTick == TheGameLogic->getFrame())
		return FALSE;
	GXPhoto::s_playTick = TheGameLogic->getFrame();
	return TRUE;
}

void gxPlayAim( const Drawable *hit, const Coord3D &spot, Real heading )
{
	using namespace GXPhoto;
	const Object *unit = TheGameLogic->findObjectByID( s_play );
	if (unit == nullptr)
		return;
	PlayOrder order = { GXFootRule::ON, heading, INVALID_ID, { 0.0f, 0.0f, 0.0f } };
	order.keys |= held( KEY_W, KEY_UP ) ? GXFootRule::AHEAD : 0;
	order.keys |= held( KEY_S, KEY_DOWN ) ? GXFootRule::BACK : 0;
	order.keys |= held( KEY_A, KEY_LEFT ) ? GXFootRule::LEFT : 0;
	order.keys |= held( KEY_D, KEY_RIGHT ) ? GXFootRule::RIGHT : 0;
	order.keys |= held( KEY_LSHIFT, KEY_RSHIFT ) != (setting( GXFirstPersonRule::ALWAYS_RUN ) != 0) ? GXFootRule::RUN : 0;
	order.keys |= s_keys[KEY_SPACE] != 0 ? GXFootRule::JUMP : 0;
	if (s_drive)
	{
		s_driveSpot = spot;
		order.keys &= ~GXFootRule::RUN;
		if (setting( GXFirstPersonRule::DRIVE_LOOK ) != 0)
			order.keys |= GXFootRule::STEER;
		else
			order.heading = 0.0f;
	}

	const Object *target = hit != nullptr ? hit->getObject() : nullptr;
	if (target != nullptr && target->isEffectivelyDead())
		target = nullptr;
	s_playAt = 0;
	if (target != nullptr)
	{
		const Relationship side = unit->getRelationship( target );
		if (side == ALLIES)
			s_playAt = 3;
		else if (side == ENEMIES)
		{
			const CanAttackResult can = unit->getAbleToAttackSpecificObject( ATTACK_NEW_TARGET, target, CMD_FROM_PLAYER );
			s_playAt = can == ATTACKRESULT_POSSIBLE ? 1 : 2;
		}
		else if (unit->getAbleToAttackSpecificObject( ATTACK_NEW_TARGET_FORCED, target, CMD_FROM_PLAYER ) < ATTACKRESULT_POSSIBLE_AFTER_MOVING)
			target = nullptr;		// a neutral thing nobody can shoot at: the spot on it. Bullets do nothing at a spot, so the thing itself where it can be
	}
	const Bool fires = s_buttons[0] && s_playAt != 3;		// never at the own side
	if (fires)
		order.keys |= GXFootRule::FIRE;
	if (fires || s_drive)		// a turret follows with the trigger up too
	{
		if (target != nullptr && s_playAt != 3)
			order.target = target->getID();
		else
		{
			order.spot = spot;
			const Weapon *weapon = unit->getCurrentWeapon();
			const Coord3D *feet = unit->getPosition();
			if (weapon != nullptr && GXFootRule::reach( feet->x, feet->y, weapon->getAttackRange( unit ), order.spot.x, order.spot.y ))
				order.spot.z = TheTerrainLogic->getGroundHeight( order.spot.x, order.spot.y );
		}
	}
	if (order.keys != s_playSent.keys || order.heading != s_playSent.heading || order.target != s_playSent.target
		|| order.spot.x != s_playSent.spot.x || order.spot.y != s_playSent.spot.y || order.spot.z != s_playSent.spot.z)
		playSend( order );
}

void gxPhotoReset()
{
	GXPhoto::s_play = INVALID_ID;		// the match lets go of it itself (GameLogic::reset)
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
	if (s_play != INVALID_ID && playable() == nullptr)
	{
		// dead, or something picked it up. The match has let go of it too.
		playStop();
		say( s_drive ? L"The crew drives again" : L"The soldier is on its own again", GONE_MS );
	}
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

/// Where the barrel of the driven tank points now, on the screen: as far away as what the player looks at. FALSE = not in the picture.
static Bool gxBarrelAt( const Object *unit, ICoord2D *at )
{
	const Drawable *drawn = unit->getDrawable();
	const AIUpdateInterface *ai = unit->getAIUpdateInterface();
	if (drawn == nullptr || ai == nullptr)
		return FALSE;
	Matrix3D base;
	drawn->getDrawnBase( base );
	Real turret = 0.0f;
	const WhichTurretType which = ai->getWhichTurretForCurWeapon();
	if (which != TURRET_INVALID)
		ai->getTurretRotAndPitch( which, &turret, nullptr );
	const Vector3 feet = base.Get_Translation();
	const Real dx = GXPhoto::s_driveSpot.x - feet.X, dy = GXPhoto::s_driveSpot.y - feet.Y, away = sqrtf( dx * dx + dy * dy );
	const Real heading = base.Get_Z_Rotation() + turret;
	const Coord3D there = { feet.X + away * Cos( heading ), feet.Y + away * Sin( heading ), GXPhoto::s_driveSpot.z };
	return TheTacticalView->worldToScreen( &there, at );
}

/// A thin ring where the player looks, for the tank's cross to come to.
static void gxPlayRing( Int x, Int y, Int size, Int thick )
{
	enum { PARTS = 20 };
	for (Int pass = 0; pass < 2; ++pass)
		for (Int i = 0; i < PARTS; ++i)
		{
			const Real a = 2.0f * PI * i / PARTS, b = 2.0f * PI * (i + 1) / PARTS;
			TheDisplay->drawLine( x + REAL_TO_INT( size * Cos( a ) ), y + REAL_TO_INT( size * Sin( a ) ), x + REAL_TO_INT( size * Cos( b ) ),
				y + REAL_TO_INT( size * Sin( b ) ), (Real)(pass == 0 ? thick + 2 : thick), pass == 0 ? GameMakeColor( 0, 0, 0, 120 ) : GameMakeColor( 255, 255, 255, 200 ) );
		}
}

/// The gunner's sight: long thin lines with marks, and how far away the middle is.
static void gxPlaySight( const Object *unit, GameFont *font, Int thick )
{
	using namespace GXPhoto;
	const Int w = TheDisplay->getWidth(), h = TheDisplay->getHeight(), x = w / 2, y = h / 2;
	const Int from = h / 14, to = h / 3, mark = h / 90;
	const Color c = GameMakeColor( 20, 24, 20, 210 );
	TheDisplay->drawFillRect( x - to, y - thick / 2, to - from, thick, c );
	TheDisplay->drawFillRect( x + from, y - thick / 2, to - from, thick, c );
	TheDisplay->drawFillRect( x - thick / 2, y + from, thick, to - from, c );
	for (Int i = 1; i <= 4; ++i)
	{
		const Int d = from + i * (to - from) / 5;
		TheDisplay->drawFillRect( x - d, y - mark, thick, 2 * mark, c );
		TheDisplay->drawFillRect( x + d, y - mark, thick, 2 * mark, c );
		TheDisplay->drawFillRect( x - mark, y + d, 2 * mark, thick, c );
	}
	if (s_lines[3] == nullptr)
		s_lines[3] = TheDisplayStringManager->newDisplayString();
	const Weapon *weapon = unit->getCurrentWeapon();
	if (font == nullptr || s_lines[3] == nullptr || weapon == nullptr)
		return;
	const Real dx = s_driveSpot.x - unit->getPosition()->x, dy = s_driveSpot.y - unit->getPosition()->y;
	UnicodeString words;
	words.format( L"Distance %d     Range %d", REAL_TO_INT( sqrtf( dx * dx + dy * dy ) ), REAL_TO_INT( weapon->getAttackRange( unit ) ) );
	Int tw = 0, th = 0;
	s_lines[3]->setFont( font );
	s_lines[3]->setText( words );
	s_lines[3]->getSize( &tw, &th );
	const Int top = y + to + th / 2;
	TheDisplay->drawFillRect( x - tw / 2 - th / 2, top - th / 4, tw + th, th + th / 2, GameMakeColor( 0, 0, 0, 130 ) );
	s_lines[3]->draw( x - tw / 2, top, GameMakeColor( 255, 255, 255, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
}

/// The cross in the middle, and the soldier's health and clip at the bottom left. A tank's cross is where its barrel points.
static void gxPlayDraw( const AsciiString &fontName )
{
	using namespace GXPhoto;
	const Object *unit = TheGameLogic->findObjectByID( s_play );
	if (unit == nullptr || TheDisplay == nullptr || TheFontLibrary == nullptr || TheDisplayStringManager == nullptr)
		return;
	const Int screenW = TheDisplay->getWidth(), screenH = TheDisplay->getHeight();
	const Int size = screenH / 90 < 8 ? 8 : screenH / 90, gap = size / 3, thick = screenH / 540 < 2 ? 2 : screenH / 540;
	const Color colour = s_playAt == 1 ? GameMakeColor( 255, 60, 40, 255 ) : s_playAt == 2 ? GameMakeColor( 255, 190, 60, 255 )
		: s_playAt == 3 ? GameMakeColor( 90, 230, 90, 255 ) : GameMakeColor( 255, 255, 255, 220 );
	Int x = screenW / 2, y = screenH / 2;
	Bool cross = setting( GXFirstPersonRule::CROSS ) != 0;
	if (s_drive && gxSightUp())
		gxPlaySight( unit, TheFontLibrary->getFont( fontName, screenH / 54 < 13 ? 13 : screenH / 54, TRUE ), thick );
	if (s_drive && cross)
	{
		gxPlayRing( x, y, size * 2, thick );
		ICoord2D barrel;
		cross = gxBarrelAt( unit, &barrel );
		if (cross)
		{
			x = barrel.x;
			y = barrel.y;
		}
	}
	for (Int pass = cross ? 0 : 2; pass < 2; ++pass)
	{
		const Int o = pass == 0 ? 1 : 0;		// a dark edge under it, for a white wall
		const Color c = pass == 0 ? GameMakeColor( 0, 0, 0, 150 ) : colour;
		TheDisplay->drawFillRect( x - gap - size - o, y - thick / 2 - o, size + 2 * o, thick + 2 * o, c );
		TheDisplay->drawFillRect( x + gap - o, y - thick / 2 - o, size + 2 * o, thick + 2 * o, c );
		TheDisplay->drawFillRect( x - thick / 2 - o, y - gap - size - o, thick + 2 * o, size + 2 * o, c );
		TheDisplay->drawFillRect( x - thick / 2 - o, y + gap - o, thick + 2 * o, size + 2 * o, c );
	}

	if (setting( GXFirstPersonRule::HEALTH ) == 0)
		return;
	const Int points = screenH / 54 < 13 ? 13 : screenH / 54;
	GameFont *font = TheFontLibrary->getFont( fontName, points, TRUE );
	if (s_lines[2] == nullptr)
		s_lines[2] = TheDisplayStringManager->newDisplayString();
	if (font == nullptr || s_lines[2] == nullptr)
		return;
	UnicodeString words;
	const BodyModuleInterface *body = unit->getBodyModule();
	words.format( L"Health %d / %d", (Int)ceilf( body->getHealth() ), (Int)ceilf( body->getMaxHealth() ) );
	const Weapon *weapon = unit->getCurrentWeapon();
	if (weapon == nullptr)
		words.concat( L"     No weapon" );
	else if (weapon->getStatus() == RELOADING_CLIP)
		words.concat( L"     Reloading" );
	else if (weapon->getClipSize() > 1)
	{
		UnicodeString clip;
		clip.format( L"     Shots %u / %d", weapon->getRemainingAmmo(), weapon->getClipSize() );
		words.concat( clip );
	}
	else if (s_drive)
		words.concat( weapon->getStatus() == READY_TO_FIRE ? L"     Loaded" : L"     Loading" );
	Int w = 0, h = 0;
	s_lines[2]->setFont( font );
	s_lines[2]->setText( words );
	s_lines[2]->getSize( &w, &h );
	const Int left = points * 2, top = screenH - h - points * 7;		// the help is under it
	TheDisplay->drawFillRect( left - points / 2, top - points / 4, w + points, h + points / 2, GameMakeColor( 0, 0, 0, 130 ) );
	s_lines[2]->draw( left, top, GameMakeColor( 255, 255, 255, 255 ), GameMakeColor( 0, 0, 0, 255 ) );
}

void gxPhotoDraw( const AsciiString &fontName )
{
	using namespace GXPhoto;
	if (s_shot >= 0)
	{
		++s_cleanFrames;
		return;
	}
	if (s_play != INVALID_ID)
		gxPlayDraw( fontName );
	if (timeGetTime() - s_wordsFrom >= s_wordsFor || TheDisplay == nullptr || TheFontLibrary == nullptr || TheDisplayStringManager == nullptr)
		return;
	const WideChar *lines[2] = { s_words, nullptr };
	if (s_words == nullptr && s_play != INVALID_ID && s_drive)
	{
		const Object *driven = TheGameLogic->findObjectByID( s_play );
		const Bool look = setting( GXFirstPersonRule::DRIVE_LOOK ) != 0;
		if (driven != nullptr && gxGunTurns( driven ))
			lines[0] = look
				? L"W S: drive where you look, back     Space: brake     Mouse: turret     Left button: shoot     Right button: the gunner's sight     Wheel: step back"
				: L"W S: ahead, back     A D: turn     Space: brake     Mouse: turret     Left button: shoot     Right button: the gunner's sight     Wheel: step back";
		else
			lines[0] = look
				? L"W S: drive where you look, back     Space: brake     Left button: turn the gun there and shoot     Right button: the gunner's sight     Wheel: step back"
				: L"W S: ahead, back     A D: turn     Space: brake     Left button: turn the gun there and shoot     Right button: the gunner's sight     Wheel: step back";
		lines[1] = L"E: let the crew drive     P: stop the battle or let it run     F12: take a picture     H: this help     Esc: back to the game";
	}
	else if (s_words == nullptr && s_play != INVALID_ID)
	{
		lines[0] = L"W A S D: walk     Shift: run     Space: jump, or over something low     Left button: shoot     Right button: look closer     Wheel: step back";
		lines[1] = L"E: let the soldier go     P: stop the battle or let it run     F12: take a picture     H: this help     Esc: back to the game";
	}
	else if (s_words == nullptr && s_eyes && playable() != nullptr)
	{
		lines[0] = gxFootDrives( playable() )
			? L"E: drive it yourself     Mouse: look     Right button: look closer     Wheel: step back     Left click: next unit you selected"
			: L"E: play this soldier     Mouse: look     Right button: look closer     Wheel: step back     Left click: next unit you selected";
		lines[1] = L"Space: stop the battle or let it run     F12: take a picture     H: this help     Esc: back to the game";
	}
	else if (s_words == nullptr && s_eyes)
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
