// GXOrderQueue.cpp
// GeneralsX @feature Orders one after another. Common/GXOrderQueue.h says what it is and has the rules.
//
// Everything here but gxOrderQueueMark is simulation: it reads the order's tag and the units, never the switch or the keyboard.

#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include <algorithm>

#include "GameLogic/GXOrderQueueList.h"

#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "GameClient/Keyboard.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/DozerAIUpdate.h"
#include "GameLogic/Module/HackInternetAIUpdate.h"
#include "GameNetwork/NetworkInterface.h"

static std::vector<GXWaitingOrder> s_waiting;		///< oldest first
static UnsignedInt s_serial = 0;
static const std::vector<ObjectID> *s_givingTo = nullptr;

const std::vector<GXWaitingOrder> &gxOrderQueueList() { return s_waiting; }
const std::vector<ObjectID> *gxOrderQueueUnits() { return s_givingTo; }

void gxOrderQueueReset()
{
	s_waiting.clear();
	s_serial = 0;
	s_givingTo = nullptr;
}

static GXOrderQueue::Kind kindOfOrder( GameMessage::Type type )
{
	switch( type )
	{
		case GameMessage::MSG_DO_MOVETO:
		case GameMessage::MSG_DO_ATTACKMOVETO:
		case GameMessage::MSG_DO_FORCEMOVETO:
		case GameMessage::MSG_DO_SALVAGE:
			return GXOrderQueue::KIND_MOVE;
		case GameMessage::MSG_DO_ATTACK_OBJECT:
		case GameMessage::MSG_DO_FORCE_ATTACK_OBJECT:
			return GXOrderQueue::KIND_FIGHT;
		case GameMessage::MSG_DO_GUARD_POSITION:
		case GameMessage::MSG_DO_GUARD_OBJECT:
			return GXOrderQueue::KIND_GUARD;
		case GameMessage::MSG_ENTER:
		case GameMessage::MSG_DOCK:
		case GameMessage::MSG_GET_REPAIRED:
		case GameMessage::MSG_GET_HEALED:
		case GameMessage::MSG_DO_REPAIR:
		case GameMessage::MSG_RESUME_CONSTRUCTION:
			return GXOrderQueue::KIND_WORK;
		default:
			return GXOrderQueue::KIND_NONE;
	}
}

/// Orders that cannot wait, and end what waits. A special power only when the selected units use it: one fired from the side bar
/// names its building, and is nothing the units do.
static Bool endsTheList( const GameMessage *msg )
{
	Int source = -1;
	switch( msg->getType() )
	{
		case GameMessage::MSG_ADD_WAYPOINT:
		case GameMessage::MSG_GX_QUEUE_ENTER:
		case GameMessage::MSG_DO_STOP:
		case GameMessage::MSG_DO_SCATTER:
		case GameMessage::MSG_CREATE_FORMATION:
		case GameMessage::MSG_EVACUATE:
		case GameMessage::MSG_EXIT:
		case GameMessage::MSG_COMBATDROP_AT_LOCATION:
		case GameMessage::MSG_COMBATDROP_AT_OBJECT:
		case GameMessage::MSG_DO_WEAPON:
		case GameMessage::MSG_DO_WEAPON_AT_LOCATION:
		case GameMessage::MSG_DO_WEAPON_AT_OBJECT:
		case GameMessage::MSG_DO_FORCE_ATTACK_GROUND:
		case GameMessage::MSG_DOZER_CONSTRUCT:
		case GameMessage::MSG_DOZER_CONSTRUCT_LINE:
		case GameMessage::MSG_INTERNET_HACK:
			return TRUE;
		case GameMessage::MSG_DO_SPECIAL_POWER:
			source = 2;
			break;
		case GameMessage::MSG_DO_SPECIAL_POWER_AT_LOCATION:
			source = msg->getArgumentCount() >= 6 ? 5 : 4;
			break;
		case GameMessage::MSG_DO_SPECIAL_POWER_AT_OBJECT:
			source = 3;
			break;
		default:
			return FALSE;
	}
	return source < msg->getArgumentCount() && msg->getArgument( source )->objectID == INVALID_ID;
}

static Bool isTagged( const GameMessage *msg )
{
	const Int last = msg->getArgumentCount() - 1;
	return last >= 1 && msg->getArgumentDataType( last ) == ARGUMENTDATATYPE_INTEGER && msg->getArgument( last )->integer == GXOrderQueue::TAG;
}

static Bool hasUnit( const GXWaitingOrder &o, ObjectID id )
{
	return std::find( o.units.begin(), o.units.end(), id ) != o.units.end();
}

// ---- the client ---------------------------------------------------------------------------------------------------------
void gxOrderQueueMark( GameMessage *first )
{
	if( first == nullptr || TheKeyboard == nullptr || !TheKeyboard->isShift() || TheKeyboard->isAlt() || !gxOrderQueueOn() )
		return;
	for( GameMessage *msg = first; msg != nullptr; msg = msg->next() )
		if( kindOfOrder( msg->getType() ) != GXOrderQueue::KIND_NONE && msg->getArgumentCount() >= 1 )
			msg->appendIntegerArgument( GXOrderQueue::TAG );
}

// ---- in -----------------------------------------------------------------------------------------------------------------
Bool gxOrderQueueTakes( const GameMessage *msg, Int player, const std::vector<ObjectID> *units )
{
	if( s_givingTo != nullptr )
		return FALSE;			// one of ours, on its way out
	const GXOrderQueue::Kind kind = kindOfOrder( msg->getType() );
	if( kind == GXOrderQueue::KIND_NONE || !isTagged( msg ) )
	{
		if( units != nullptr && !s_waiting.empty() && ( kind != GXOrderQueue::KIND_NONE || endsTheList( msg ) ) )
		{
			for( GXWaitingOrder &o : s_waiting )
				o.units.erase( std::remove_if( o.units.begin(), o.units.end(), [units]( ObjectID id )
					{ return std::find( units->begin(), units->end(), id ) != units->end(); } ), o.units.end() );
		}
		return FALSE;
	}
	if( units == nullptr )
		return TRUE;

	GXWaitingOrder o;
	for( ObjectID id : *units )
	{
		Int waiting = 0;
		for( const GXWaitingOrder &w : s_waiting )
			waiting += hasUnit( w, id ) ? 1 : 0;
		if( !GXOrderQueue::full( waiting ) )
			o.units.push_back( id );
	}
	if( o.units.empty() )
		return TRUE;
	o.serial = ++s_serial;
	o.type = msg->getType();
	o.kind = kind;
	o.player = player;
	for( Int i = 0; i < msg->getArgumentCount() - 1; ++i )
	{
		const GXOrderArgument a = { *msg->getArgument( i ), msg->getArgumentDataType( i ) };
		o.args.push_back( a );
	}
	o.target = INVALID_ID;
	o.at.zero();
	const size_t what = o.type == GameMessage::MSG_ENTER ? 1 : 0;
	if( what >= o.args.size() )
		return TRUE;
	if( o.args[what].type == ARGUMENTDATATYPE_LOCATION )
		o.at = o.args[what].data.location;
	else
	{
		o.target = o.args[what].data.objectID;
		const Object *target = TheGameLogic->findObjectByID( o.target );
		if( target == nullptr )
			return TRUE;
		o.at = *target->getPosition();
	}
	o.notBefore = o.freeSince = o.halfSince = 0;
	o.restMark = 0.0f;
	s_waiting.push_back( o );
	fprintf( stderr, "[GXORDERS] f=%u %u waits: %s for %d units at %.0f %.0f\n", TheGameLogic->getFrame(), (unsigned)o.serial,
		msg->getCommandAsString(), (Int)o.units.size(), o.at.x, o.at.y );
	return TRUE;
}

// ---- out ----------------------------------------------------------------------------------------------------------------
Bool gxOrderQueueBusy( const Object *unit )
{
	AIUpdateInterface *ai = const_cast<Object *>( unit )->getAIUpdateInterface();
	if( ai == nullptr )
		return FALSE;
	if( unit->getContainedBy() != nullptr || unit->isDisabled() )
		return TRUE;
	// By what it does, not by who sent it: a dozer at its task, a jet that takes off and an attack move that met somebody all go on
	// with orders of their own (CMD_FROM_AI) in the middle of the player's.
	DozerAIInterface *dozer = ai->getDozerAIInterface();
	if( dozer != nullptr && dozer->isAnyTaskPending() )
		return TRUE;
	if( ai->isIdle() )
		return FALSE;
	const Bool itsOwn = ai->getLastCommandSource() != CMD_FROM_PLAYER;
	switch( ai->getAIStateType() )
	{
		// a guard never ends. In the middle of a list it is a walk to its spot
		case AI_GUARD:
		{
			const Object *whom = ai->getGuardObject() != INVALID_ID ? TheGameLogic->findObjectByID( ai->getGuardObject() ) : nullptr;
			const Coord3D *post = whom != nullptr ? whom->getPosition() : ai->getGuardLocation();
			const Coord3D *at = unit->getPosition();
			return ai->isMoving() && post != nullptr && hypotf( post->x - at->x, post->y - at->y ) > 120.0f;
		}
		case AI_GUARD_TUNNEL_NETWORK:
		case AI_GUARD_RETALIATE:
			return FALSE;
		// stood idle and found itself a target
		case AI_ATTACK_OBJECT:
		// gathers supplies, round after round
		case AI_DOCK:
			return !itsOwn;
		default:
			break;
	}
	if( ai->gxOnPatrol() )
		return FALSE;
	const HackInternetAIInterface *hacker = ai->getHackInternetAIInterface();
	return hacker == nullptr || !hacker->isHacking();
}

/// Still one of them? A dead one, one that changed sides and one that rides in something is not. Being healed is not riding.
static Bool stillThere( ObjectID id, const Player *player )
{
	const Object *unit = TheGameLogic->findObjectByID( id );
	if( unit == nullptr || unit->isEffectivelyDead() || unit->isDestroyed() || unit->getControllingPlayer() != player
			|| unit->getAIUpdateInterface() == nullptr )
		return FALSE;
	const Object *in = unit->getContainedBy();
	return in == nullptr || ( in->getContain() != nullptr && in->getContain()->isHealContain() );
}

static void give( const GXWaitingOrder &o )
{
	GameMessage *msg = newInstance(GameMessage)( o.type );
	msg->friend_setPlayerIndex( o.player );
	for( const GXOrderArgument &a : o.args )
	{
		switch( a.type )
		{
			case ARGUMENTDATATYPE_INTEGER:		msg->appendIntegerArgument( a.data.integer ); break;
			case ARGUMENTDATATYPE_REAL:				msg->appendRealArgument( a.data.real ); break;
			case ARGUMENTDATATYPE_BOOLEAN:		msg->appendBooleanArgument( a.data.boolean ); break;
			case ARGUMENTDATATYPE_OBJECTID:		msg->appendObjectIDArgument( a.data.objectID ); break;
			case ARGUMENTDATATYPE_LOCATION:		msg->appendLocationArgument( a.data.location ); break;
			default: break;			// none of these orders has another kind
		}
	}
	fprintf( stderr, "[GXORDERS] f=%u %u given: %s to %d units\n", TheGameLogic->getFrame(), (unsigned)o.serial, msg->getCommandAsString(),
		(Int)o.units.size() );
	s_givingTo = &o.units;
	TheGameLogic->logicMessageDispatcher( msg, nullptr );
	s_givingTo = nullptr;
	deleteInstance( msg );
}

/// TRUE = its turn has come.
static Bool itsTurn( GXWaitingOrder &o, size_t place, UnsignedInt now )
{
	for( size_t k = 0; k < place; ++k )
		for( ObjectID id : o.units )
			if( hasUnit( s_waiting[k], id ) )
				return FALSE;
	if( now < o.notBefore )
		return FALSE;

	const Int units = (Int)o.units.size();
	Int freeOnes = 0;
	Bool restWalks = TRUE;
	Real mark = 0.0f;
	for( ObjectID id : o.units )
	{
		const Object *unit = TheGameLogic->findObjectByID( id );
		if( !gxOrderQueueBusy( unit ) )
		{
			++freeOnes;
			continue;
		}
		const AIStateType state = unit->getAIUpdateInterface()->getAIStateType();
		restWalks = restWalks && state == AI_MOVE_TO && unit->getContainedBy() == nullptr;
		mark += unit->getPosition()->x + unit->getPosition()->y;
	}
	// a unit can look idle for a moment between two parts of one order
	if( freeOnes < units )
		o.freeSince = 0;
	else if( o.freeSince == 0 )
		o.freeSince = now;
	if( !restWalks || !GXOrderQueue::halfFree( units, freeOnes ) || freeOnes == units )
		o.halfSince = 0;
	else if( o.halfSince == 0 || fabsf( mark - o.restMark ) > 20.0f )
	{
		o.halfSince = now;		// it still gets nearer
		o.restMark = mark;
	}
	if( freeOnes == units )
		return now - o.freeSince >= LOGICFRAMES_PER_SECOND / 6;
	return GXOrderQueue::goesOn( units, freeOnes, restWalks != FALSE, o.halfSince != 0 ? now - o.halfSince : 0, 5 * LOGICFRAMES_PER_SECOND );
}

void gxOrderQueueUpdate()
{
	if( s_waiting.empty() )
		return;
	const UnsignedInt now = TheGameLogic->getFrame();
	for( size_t i = 0; i < s_waiting.size(); )
	{
		GXWaitingOrder &o = s_waiting[i];
		const Player *player = ThePlayerList->getNthPlayer( o.player );
		o.units.erase( std::remove_if( o.units.begin(), o.units.end(), [player]( ObjectID id ) { return !stillThere( id, player ); } ),
			o.units.end() );
		const Object *target = o.target != INVALID_ID ? TheGameLogic->findObjectByID( o.target ) : nullptr;
		if( o.units.empty() || ( o.target != INVALID_ID && ( target == nullptr || target->isEffectivelyDead() || target->isDestroyed() ) ) )
		{
			fprintf( stderr, "[GXORDERS] f=%u %u dropped: %s\n", now, (unsigned)o.serial, o.units.empty() ? "nobody left for it" : "its target is gone" );
			s_waiting.erase( s_waiting.begin() + i );
			continue;
		}
		if( !itsTurn( o, i, now ) )
		{
			++i;
			continue;
		}
		const GXWaitingOrder go = o;
		s_waiting.erase( s_waiting.begin() + i );
		for( GXWaitingOrder &later : s_waiting )
			for( ObjectID id : go.units )
				if( hasUnit( later, id ) )
				{
					later.notBefore = now + LOGICFRAMES_PER_SECOND / 2;		// a big group starts to move only after some frames
					break;
				}
		give( go );
	}
}
