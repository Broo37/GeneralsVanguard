// GeneralsX: one rally point for all factories. The rules and the why are in Common/GXRallyAll.h.

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "GameClient/GXRallyAllOrder.h"

#include <stdio.h>

#include "Common/AudioEventRTS.h"
#include "Common/GameAudio.h"
#include "Common/GXRallyAll.h"
#include "Common/GXRallyInside.h"	// a rally point on a bunker, tunnel or transport
#include "Common/MessageStream.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/Recorder.h"
#include "Common/ThingTemplate.h"
#include "GameClient/ControlBar.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameText.h"
#include "GameClient/GXBattlefieldLooks.h"	// gxLooksSetting
#include "GameClient/InGameUI.h"
#include "GameClient/Keyboard.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameNetwork/NetworkInterface.h"

static GXRallyAll::Lots s_lots;		// what this machine sent; only the line and the sound depend on it, never the match

/// into: the thing the rally point means, or nullptr when it is a spot on the ground.
static Bool isFactory( const Object *obj, const Object *into )
{
	GXRallyAll::Building b;
	b.own = obj->isLocallyControlled();
	b.underConstruction = obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION );
	b.sold = obj->testStatus( OBJECT_STATUS_SOLD );
	b.dead = obj->isEffectivelyDead();
	b.autoRally = obj->isKindOf( KINDOF_AUTO_RALLYPOINT );
	b.hasExit = obj->hasExitInterface();
	b.factory = obj->isKindOf( KINDOF_FS_FACTORY );
	b.barracks = obj->isKindOf( KINDOF_FS_BARRACKS );
	b.warFactory = obj->isKindOf( KINDOF_FS_WARFACTORY );
	b.airfield = obj->isKindOf( KINDOF_FS_AIRFIELD );
	b.commandCenter = obj->isKindOf( KINDOF_COMMANDCENTER );
	b.target = obj == into;
	return GXRallyAll::isFactory( b );
}

/// Every factory that gets this rally point now. FALSE: it is not for all.
static Bool forAll( const Object *into, std::vector<unsigned> *factories )
{
	static Int s_on = -1;		// GXHud.ini RallyAll, read once: Field Desk writes it while the game is closed
	if( s_on < 0 )
	{
		s_on = gxLooksSetting( "RallyAll", 1 ) != 0 ? 1 : 0;
		fprintf( stderr, "[GXRALLYALL] on %d\n", s_on );
	}

	const Bool shift = TheKeyboard != nullptr && TheKeyboard->isShift();
	if( s_on != 1 || !shift || TheInGameUI->getSelectCount() != 1 )
		return FALSE;
	const Drawable *draw = TheInGameUI->getFirstSelectedDrawable();
	const Object *selected = draw != nullptr ? draw->getObject() : nullptr;
	if( selected == nullptr )
		return FALSE;

	for( const Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject() )
		if( isFactory( obj, into ) )
			factories->push_back( (unsigned)obj->getID() );
	return GXRallyAll::forAll( s_on == 1, shift, TheNetwork != nullptr, TheRecorder != nullptr && TheRecorder->isPlaybackMode(),
			isFactory( selected, into ), (int)factories->size() );
}

Bool gxRallyAllInto( const Object *container )
{
	std::vector<unsigned> factories;
	return gxRallyInsideOn() && gxIsRallyContainer( container, ThePlayerList->getLocalPlayer() ) && forAll( container, &factories );
}

Bool gxRallyAllSend( const Coord3D *pos )
{
	const Object *into = gxRallyContainerAt( pos, ThePlayerList->getLocalPlayer() );
	std::vector<unsigned> factories;
	if( !forAll( into, &factories ) )
		return FALSE;

	const UnsignedInt frame = TheGameLogic->getFrame();
	s_lots.sent( factories, pos->x, pos->y, frame );
	for( unsigned id : factories )
	{
		GameMessage *msg = TheMessageStream->appendMessage( GameMessage::MSG_SET_RALLY_POINT );
		msg->appendObjectIDArgument( (ObjectID)id );
		msg->appendLocationArgument( *pos );
	}
	fprintf( stderr, "[GXRALLYALL] f=%u sent to %d buildings%s%s\n", frame, (Int)factories.size(),
			into != nullptr ? ", into " : "", into != nullptr ? into->getTemplate()->getName().str() : "" );
	return TRUE;
}

Bool gxRallyAllResult( const Object *obj, const Coord3D *pos, Bool pathFound )
{
	return s_lots.result( (unsigned)obj->getID(), pos->x, pos->y, TheGameLogic->getFrame(), pathFound != FALSE );
}

void gxRallyAllRan( const GameMessage *msg )
{
	const Coord3D pos = msg->getArgument( 1 )->location;
	const UnsignedInt frame = TheGameLogic->getFrame();
	int set = 0, noPath = 0;
	if( !s_lots.ran( (unsigned)msg->getArgument( 0 )->objectID, pos.x, pos.y, frame, &set, &noPath ) )
		return;
	fprintf( stderr, "[GXRALLYALL] f=%u set %d, no path %d\n", frame, set, noPath );
	if( set + noPath == 0 )
		return;		// every one of them was gone

	if( set > 0 )
	{
		TheInGameUI->messageNoFormat( UnicodeString( GXRallyAll::line( set, noPath ).c_str() ) );
		const Object *into = gxRallyContainerAt( &pos, ThePlayerList->getLocalPlayer() );
		if( into != nullptr )
			gxRallyInsideTell( into );
	}
	else
		TheInGameUI->message( TheGameText->fetchGameOnly( "GUI:RallyPointNoPath" ) );

	AudioEventRTS sound( set > 0 ? "RallyPointSet" : "UnableToSetRallyPoint" );
	sound.setPosition( &pos );
	sound.setPlayerIndex( ThePlayerList->getLocalPlayer()->getPlayerIndex() );
	TheAudio->addAudioEvent( &sound );

	TheControlBar->markUIDirty();		// the flag of the selected building
}
