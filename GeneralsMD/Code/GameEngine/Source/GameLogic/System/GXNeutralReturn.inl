// GXNeutralReturn.inl
// GeneralsX @feature A destroyed neutral building can come back (GameLogic/GXNeutralReturn.h). Included once, in GameLogic.cpp.

#include "Common/BuildAssistant.h"
#include "Common/Money.h"
#include "Common/ScoreKeeper.h"
#include "Common/Team.h"
#include "GameLogic/GXNeutralBuilding.h"
#include "GameLogic/GXNeutralReturn.h"
#include "GameLogic/GXNeutralReturnRule.h"
#include "GameLogic/Module/AutoDepositUpdate.h"
#include "GameLogic/Module/DozerAIUpdate.h"

#include <map>

namespace GXReturn
{
	using namespace GXNeutralReturnRule;

	/// One that fell.
	struct Fallen
	{
		UnsignedInt serial = 0;
		AsciiString thing;								///< the template's name
		Coord3D at;
		Real lift = 0.0f;									///< it stood this far above the ground
		Real angle = 0.0f;
		TeamID team = TEAM_ID_INVALID;		///< whose it was when the map began; invalid = the civilians'
		UnsignedInt fell = 0;							///< frame
		UnsignedInt mark = 0;							///< things that cannot move and have a lower id stood there already
		UnsignedInt notBefore = 0;				///< the next try to come back
		Bool tech = FALSE;
		Bool named = FALSE;								///< the map's scripts know it
		Bool paid = FALSE;								///< the money for its first capture was given
		Bool swept = FALSE;								///< its ruin is gone
		ObjectID dead = INVALID_ID;				///< itself, while the game keeps it; what it left behind names it as producer
		std::vector<ObjectID> ruins;			///< what it left behind, once a loaded game no longer knows `dead`
		ObjectID site = INVALID_ID;				///< somebody puts it up again
		UnsignedInt seen = 0;							///< the players who saw the spot since, a bit each
		Bool occupied = TRUE;							///< a new building is there. Not saved: looked up again within a second
	};

	struct Kept
	{
		Bool known = FALSE;								///< `first` was filled
		UnsignedInt serial = 0;
		std::map<ObjectID, TeamID> first;	///< every neutral building there is, and whose it was when the map began
		std::vector<Fallen> fallen;
	};
	static Kept s;
	static Int s_mode = -1;							///< -1 = GXHud.ini is not read yet for this match

	static Int modeNow()
	{
		if( s_mode < 0 )
		{
			s_mode = mode( gxLooksSetting( "NeutralReturn", TECH_ALONE ) );
			fprintf( stderr, "[GXRETURN] neutral buildings return %d\n", s_mode );
		}
		return s_mode;
	}

	/// PROBE: XX_RETURN_SECONDS, so that a hidden test need not wait five minutes
	static Int returnSeconds()
	{
		static const char *const probe = getenv( "XX_RETURN_SECONDS" );
		return probe != nullptr && atoi( probe ) > 0 ? atoi( probe ) : (Int)RETURN_SECONDS;
	}

	static const ThingTemplate *thingOf( const Fallen &f ) { return TheThingFactory->findTemplate( f.thing, FALSE ); }

	static Bool isCivil( const Player *p )
	{
		return p != nullptr && ( p == ThePlayerList->getNeutralPlayer() || p->getSide().compareNoCase( "Civilian" ) == 0 );
	}

	/// The team it has, if nobody who plays holds it.
	static TeamID civilTeam( const Object *obj )
	{
		return obj->getTeam() != nullptr && isCivil( obj->getControllingPlayer() ) ? obj->getTeam()->getID() : TEAM_ID_INVALID;
	}

	static Team *teamOf( const Fallen &f )
	{
		Team *team = f.team != TEAM_ID_INVALID ? TheTeamFactory->findTeamByID( f.team ) : nullptr;
		if( team != nullptr && isCivil( team->getControllingPlayer() ) )
			return team;
		for( Int i = 0; i < ThePlayerList->getPlayerCount(); ++i )
		{
			Player *p = ThePlayerList->getNthPlayer( i );
			if( p != nullptr && p != ThePlayerList->getNeutralPlayer() && isCivil( p ) )
				return p->getDefaultTeam();
		}
		return ThePlayerList->getNeutralPlayer()->getDefaultTeam();
	}

	static AutoDepositUpdate *depositOf( const Object *obj )
	{
		static const NameKeyType key = NAMEKEY( "AutoDepositUpdate" );
		for( BehaviorModule **m = obj->getBehaviorModules(); *m; ++m )
			if( (*m)->getModuleNameKey() == key )
				return static_cast<AutoDepositUpdate *>( *m );
		return nullptr;
	}

	static Fallen *bySite( const Object *site )
	{
		if( site != nullptr )
			for( Fallen &f : s.fallen )
				if( f.site == site->getID() )
					return &f;
		return nullptr;
	}

	/// For the eye only.
	static void showSolid( Object *site, Real opacity )
	{
		if( Drawable *draw = site->getDrawable() )
			draw->setDrawableOpacity( opacity );
	}

	/// What `f` left behind. Somebody who came out of it alive, and a crate, is no ruin.
	static Bool isRuin( const Fallen &f, const Object *obj )
	{
		const ObjectID id = obj->getID(), from = obj->getProducerID();
		if( f.dead != INVALID_ID && id == f.dead )
			return TRUE;
		if( ( f.dead == INVALID_ID || from != f.dead ) && std::find( f.ruins.begin(), f.ruins.end(), id ) == f.ruins.end() )
			return FALSE;
		return obj->isEffectivelyDead() || ( obj->getAIUpdateInterface() == nullptr && !obj->isKindOf( KINDOF_CRATE ) );
	}

	static There look( const Fallen &f, const Object *obj, const Player *builder )
	{
		There t;
		t.fixed = obj->isKindOf( KINDOF_STRUCTURE ) || obj->isKindOf( KINDOF_IMMOBILE );
		t.nothing = obj->isEffectivelyDead() || obj->isDestroyed() || obj->isKindOf( KINDOF_INERT ) || obj->isKindOf( KINDOF_MINE )
			|| obj->isKindOf( KINDOF_SHRUBBERY ) || obj->isKindOf( KINDOF_CLEARED_BY_BUILD ) || obj->isKindOf( KINDOF_CRATE )
			|| obj->isKindOf( KINDOF_PROJECTILE ) || obj->isKindOf( KINDOF_PARACHUTE ) || obj->isKindOf( KINDOF_NO_COLLIDE )
			|| obj->isAirborneTarget() || ( !t.fixed && obj->getAIUpdateInterface() == nullptr );
		if( t.nothing )
			return t;
		// neighbours overlap on many maps: one that came back itself, or is being put up again, is as old as the map
		t.before = (UnsignedInt)obj->getID() < f.mark || s.first.find( obj->getID() ) != s.first.end() || bySite( obj ) != nullptr;
		if( t.fixed && !t.before )
			for( const Fallen &other : s.fallen )
				if( isRuin( other, obj ) )
				{
					t.nothing = TRUE;
					break;
				}
		t.enemy = builder != nullptr && obj->getTeam() != nullptr && builder->getRelationship( obj->getTeam() ) == ENEMIES;
		return t;
	}

	typedef bool (*Blocks)( const There & );
	static Bool blocked( const Fallen &f, const ThingTemplate *thing, Blocks blocks, const Player *builder )
	{
		ObjectIterator *iter = ThePartitionManager->iteratePotentialCollisions( &f.at, thing->getTemplateGeometryInfo(), f.angle );
		MemoryPoolObjectHolder hold( iter );
		for( Object *obj = iter->first(); obj != nullptr; obj = iter->next() )
			if( blocks( look( f, obj, builder ) ) )
				return TRUE;
		return FALSE;
	}

	/// Its ruin goes, just before something stands there again: the one time the whole list of objects is read.
	static void sweep( Fallen &f )
	{
		Int gone = 0;
		for( Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject() )
			if( !obj->isDestroyed() && isRuin( f, obj ) )
			{
				// off the map's grid now: where a ruin lies a new site would not count as an obstacle
				TheAI->pathfinder()->removeObjectFromPathfindMap( obj );
				TheGameLogic->destroyObject( obj );		// it leaves the list at the end of the frame
				++gone;
			}
		f.dead = INVALID_ID;
		f.ruins.clear();
		f.swept = TRUE;
		fprintf( stderr, "[GXRETURN] f=%u %s at %.0f %.0f: %d pieces of its ruin cleared\n", TheGameLogic->getFrame(), f.thing.str(), f.at.x, f.at.y, gone );
	}

	static void fallsNow( Fallen &f )
	{
		f.fell = f.notBefore = TheGameLogic->getFrame();
		f.mark = (UnsignedInt)TheGameLogic->getObjectIDCounter();
		f.swept = FALSE;
		f.seen = 0;
		f.occupied = TRUE;
		f.site = INVALID_ID;
	}

	/// It stands again, by itself: whole, empty, and whose it was when the map began.
	static void standUp( const Fallen &f, const ThingTemplate *thing )
	{
		Team *team = teamOf( f );
		Object *obj = TheThingFactory->newObject( thing, team );
		if( obj == nullptr )
			return;
		Coord3D at = f.at;
		at.z = TheTerrainLogic->getGroundHeight( at.x, at.y ) + f.lift;
		obj->setOrientation( f.angle );
		obj->setPosition( &at );
		obj->setLayer( TheTerrainLogic->getLayerForDestination( &at ) );
		for( BehaviorModule **m = obj->getBehaviorModules(); *m; ++m )
			if( CreateModuleInterface *create = (*m)->getCreate() )
				create->onBuildComplete();
		team->setActive();
		TheAI->pathfinder()->addObjectToPathfindMap( obj );
		if( f.paid )
			if( AutoDepositUpdate *deposit = depositOf( obj ) )
				deposit->gxSetCaptureBonusPaid();
		s.first[ obj->getID() ] = team->getID();
		fprintf( stderr, "[GXRETURN] f=%u %s at %.0f %.0f stands again, object %u\n", TheGameLogic->getFrame(), f.thing.str(), f.at.x, f.at.y, (UnsignedInt)obj->getID() );
	}

	/// Once a second. FALSE = it is off the list.
	static Bool think( Fallen &f, UnsignedInt now )
	{
		if( f.site != INVALID_ID )
		{
			if( TheGameLogic->findObjectByID( f.site ) != nullptr )
				return TRUE;
			fallsNow( f );		// a script took the site away
		}
		const ThingTemplate *thing = thingOf( f );
		if( thing == nullptr )
			return FALSE;
		for( Int i = 0; i < ThePlayerList->getPlayerCount() && i < 32; ++i )
		{
			const Player *p = ThePlayerList->getNthPlayer( i );
			if( p != nullptr && p->getPlayerType() == PLAYER_HUMAN && ( f.seen & ( 1u << i ) ) == 0
					&& ThePartitionManager->getShroudStatusForPlayer( i, &f.at ) == CELLSHROUD_CLEAR )
				f.seen |= 1u << i;
		}
		f.occupied = blocked( f, thing, newBuilding, nullptr );
		if( !comesAlone( s_mode, f.tech != FALSE, f.named != FALSE ) || !passed( now, f.fell, returnSeconds(), LOGICFRAMES_PER_SECOND )
				|| now < f.notBefore )
			return TRUE;
		if( f.occupied || blocked( f, thing, blocksReturn, nullptr ) )
		{
			f.notBefore = now + RETRY_SECONDS * LOGICFRAMES_PER_SECOND;
			return TRUE;
		}
		if( !f.swept )
		{
			sweep( f );				// it stands up a second later, when the ruin has left the map's grids too
			return TRUE;
		}
		standUp( f, thing );
		return FALSE;
	}

	static Bool offered( const Fallen &f, const Player *player )
	{
		const Int i = player != nullptr ? player->getPlayerIndex() : 32;
		return i < 32 && ( f.seen & ( 1u << i ) ) != 0 && f.site == INVALID_ID && !f.occupied
			&& passed( TheGameLogic->getFrame(), f.fell, OFFER_SECONDS, LOGICFRAMES_PER_SECOND );
	}

	static Bool offer( const Fallen &f, GXReturnOffer *o )
	{
		o->thing = thingOf( f );
		o->at = f.at;
		o->angle = f.angle;
		o->price = price( f.tech != FALSE );
		return o->thing != nullptr;
	}

	/// Can this builder get beside the spot? Not asked for its middle: there lies the ruin, which the map's grid holds for impassable.
	static Bool inReach( const AIUpdateInterface *ai, const Fallen &f, const ThingTemplate *thing )
	{
		static const Real dir[8][2] = { { 1.0f, 0.0f }, { 0.7071f, 0.7071f }, { 0.0f, 1.0f }, { -0.7071f, 0.7071f },
			{ -1.0f, 0.0f }, { -0.7071f, -0.7071f }, { 0.0f, -1.0f }, { 0.7071f, -0.7071f } };
		const Real away = thing->getTemplateGeometryInfo().getBoundingCircleRadius() + 2.0f * PATHFIND_CELL_SIZE_F;
		for( Int i = 0; i < 8; ++i )
		{
			Coord3D at;
			at.x = f.at.x + dir[i][0] * away;
			at.y = f.at.y + dir[i][1] * away;
			at.z = TheTerrainLogic->getGroundHeight( at.x, at.y );
			if( ai->isQuickPathAvailable( &at ) )
				return TRUE;
		}
		return FALSE;
	}

	static void refuse( const Player *sender, LegalBuildCode why )
	{
		if( sender == ThePlayerList->getLocalPlayer() )
			TheInGameUI->displayCantBuildMessage( why );
	}
}

void gxReturnReset()
{
	GXReturn::s = GXReturn::Kept();
	GXReturn::s_mode = -1;
}

void gxReturnDied( Object *obj )
{
	using namespace GXReturn;
	if( !obj->isKindOf( KINDOF_STRUCTURE ) || TheGameLogic->isClearingGameData() || !gxNeutralMatch() )
		return;
	if( Fallen *f = bySite( obj ) )
	{
		// shot down or called off before it was finished: the spot waits again
		fallsNow( *f );
		f->dead = obj->getID();
		// a site shows no damage (ActiveBody::internalChangeHealth), so without this the whole building would go on standing there.
		// It keeps its status: taking that off sets off the mines around it
		showSolid( obj, 1.0f );
		obj->clearModelConditionFlags( MAKE_MODELCONDITION_MASK3( MODELCONDITION_AWAITING_CONSTRUCTION,
			MODELCONDITION_PARTIALLY_CONSTRUCTED, MODELCONDITION_ACTIVELY_BEING_CONSTRUCTED ) );
		obj->getBodyModule()->evaluateVisualCondition();
		fprintf( stderr, "[GXRETURN] f=%u %s at %.0f %.0f: the site %u is gone at %.0f%%, a ruin again\n", f->fell, f->thing.str(),
			f->at.x, f->at.y, (UnsignedInt)obj->getID(), obj->getConstructionPercent() );
		return;
	}
	if( obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || !gxIsNeutralBuilding( obj ) )
		return;
	Fallen f;
	const std::map<ObjectID, TeamID>::iterator first = s.first.find( obj->getID() );
	f.team = first != s.first.end() ? first->second : civilTeam( obj );
	if( first != s.first.end() )
		s.first.erase( first );
	if( modeNow() == OFF )
		return;
	f.serial = ++s.serial;
	f.thing = obj->getTemplate()->getName();
	f.at = *obj->getPosition();
	f.lift = f.at.z - TheTerrainLogic->getGroundHeight( f.at.x, f.at.y );
	f.angle = obj->getOrientation();
	f.tech = GXNeutralRule::isTech( gxNeutralFacts( obj ) );
	f.named = !obj->getName().isEmpty();
	const AutoDepositUpdate *deposit = depositOf( obj );
	f.paid = deposit != nullptr && deposit->gxCaptureBonusPaid();
	fallsNow( f );
	f.dead = obj->getID();
	s.fallen.push_back( f );
	fprintf( stderr, "[GXRETURN] f=%u %s (object %u) fell at %.0f %.0f: tech %d, named %d, first team %u\n", f.fell, f.thing.str(),
		(UnsignedInt)obj->getID(), f.at.x, f.at.y, f.tech, f.named, (UnsignedInt)f.team );
}

void gxReturnUpdate()
{
	using namespace GXReturn;
	if( !gxNeutralMatch() )
		return;
	if( !s.known )
	{
		// the map's first frame, or a save from before this: who holds one now says nothing about whose it was
		s.known = TRUE;
		for( const Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject() )
			if( !obj->isEffectivelyDead() && !obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) && gxIsNeutralBuilding( obj ) )
				s.first[ obj->getID() ] = civilTeam( obj );
		fprintf( stderr, "[GXRETURN] f=%u %d neutral buildings\n", TheGameLogic->getFrame(), (Int)s.first.size() );
	}
	if( s.fallen.empty() || modeNow() == OFF )
		return;
	const UnsignedInt now = TheGameLogic->getFrame();
	for( size_t i = 0; i < s.fallen.size(); )
	{
		// each has its own frame of the second
		if( s.fallen[i].serial % LOGICFRAMES_PER_SECOND != now % LOGICFRAMES_PER_SECOND || think( s.fallen[i], now ) )
			++i;
		else
			s.fallen.erase( s.fallen.begin() + i );
	}
}

Int gxReturnPrice( const Object *site )
{
	const GXReturn::Fallen *f = GXReturn::bySite( site );
	return f != nullptr ? GXNeutralReturnRule::price( f->tech != FALSE ) : 0;
}

Int gxReturnBuildFrames( const Object *site )
{
	const GXReturn::Fallen *f = GXReturn::bySite( site );
	return f != nullptr ? GXNeutralReturnRule::buildFrames( f->tech != FALSE, LOGICFRAMES_PER_SECOND ) : 0;
}

void gxReturnProgress( Object *site )
{
	using namespace GXReturn;
	if( bySite( site ) != nullptr )
		showSolid( site, siteOpacity( site->getConstructionPercent() ) );
}

void gxReturnFinished( Object *site )
{
	using namespace GXReturn;
	const Fallen *f = bySite( site );
	if( f == nullptr )
		return;
	showSolid( site, 1.0f );
	if( AutoDepositUpdate *deposit = depositOf( site ) )
		deposit->gxSetCaptureBonusPaid();		// bought, not captured: and nobody who captures it later gets that money
	Team *team = teamOf( *f );
	s.first[ site->getID() ] = team->getID();
	const Bool house = !f->tech;
	fprintf( stderr, "[GXRETURN] f=%u %s at %.0f %.0f is rebuilt, object %u\n", TheGameLogic->getFrame(), f->thing.str(), f->at.x, f->at.y, (UnsignedInt)site->getID() );
	s.fallen.erase( s.fallen.begin() + ( f - s.fallen.data() ) );
	if( house )
		site->setTeam( team );							// empty, for whoever goes in
}

void gxReturnOrder( const GameMessage *msg, Player *sender, const std::vector<ObjectID> &selected )
{
	using namespace GXReturn;
	if( msg->getArgumentCount() != 1 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_LOCATION || sender == nullptr
			|| !gxNeutralMatch() || modeNow() == OFF )
		return;
	const Coord3D spot = msg->getArgument( 0 )->location;
	Fallen *f = nullptr;
	for( Fallen &each : s.fallen )
		if( sameSpot( each.at.x, each.at.y, spot.x, spot.y ) && offered( each, sender ) )
		{
			f = &each;
			break;
		}
	const ThingTemplate *thing = f != nullptr ? thingOf( *f ) : nullptr;
	if( thing == nullptr )
		return;

	Object *builder = nullptr;
	Real nearest = 0.0f;
	for( size_t i = 0; i < selected.size(); ++i )
	{
		Object *obj = TheGameLogic->findObjectByID( selected[i] );
		if( obj == nullptr || obj->getControllingPlayer() != sender || !obj->isKindOf( KINDOF_DOZER ) || obj->isEffectivelyDead()
				|| obj->isContained() || obj->isDisabled() || obj->getAIUpdateInterface() == nullptr
				|| obj->getAIUpdateInterface()->getDozerAIInterface() == nullptr )
			continue;
		const Real dx = obj->getPosition()->x - f->at.x, dy = obj->getPosition()->y - f->at.y, away = dx * dx + dy * dy;
		if( builder == nullptr || away < nearest )
		{
			builder = obj;
			nearest = away;
		}
	}
	if( builder == nullptr )
		return;
	AIUpdateInterface *ai = builder->getAIUpdateInterface();
	const UnsignedInt cost = (UnsignedInt)price( f->tech != FALSE );
	if( sender->getMoney()->countMoney() < cost )
	{
		if( sender == ThePlayerList->getLocalPlayer() )
			TheInGameUI->message( "GUI:NotEnoughMoneyToBuild" );
		return;
	}
	if( blocked( *f, thing, blocksBuilder, sender ) )
	{
		refuse( sender, LBC_OBJECTS_IN_THE_WAY );
		return;
	}
	if( !inReach( ai, *f, thing ) )
	{
		refuse( sender, LBC_NO_CLEAR_PATH );
		return;
	}

	// from here as BuildAssistant::buildObjectNow does it
	gxEndShiftList( builder );
	sweep( *f );
	TheBuildAssistant->gxMakeRoom( thing, &f->at, f->angle, sender );
	ai->aiIdle( CMD_FROM_AI );
	// "rebuild" leaves out what a side may build, the place and the price: all looked at above
	Object *site = ai->construct( thing, &f->at, f->angle, sender, TRUE );
	if( site == nullptr )
		return;
	site->clearStatus( MAKE_OBJECT_STATUS_MASK( OBJECT_STATUS_RECONSTRUCTING ) );		// that is a GLA hole's: no money back
	f->site = site->getID();
	showSolid( site, siteOpacity( 0.0f ) );
	sender->getMoney()->withdraw( cost );
	sender->getScoreKeeper()->addMoneySpent( (Int)cost );
	static AudioEventRTS placeBuilding( "PlaceBuilding" );
	placeBuilding.setObjectID( builder->getID() );
	TheAudio->addAudioEvent( &placeBuilding );
	fprintf( stderr, "[GXRETURN] f=%u builder %u rebuilds %s at %.0f %.0f for %u, site %u\n", TheGameLogic->getFrame(), (UnsignedInt)builder->getID(),
		f->thing.str(), f->at.x, f->at.y, cost, (UnsignedInt)site->getID() );
}

void gxReturnOffers( const Player *player, std::vector<GXReturnOffer> *offers )
{
	using namespace GXReturn;
	offers->clear();
	if( s.fallen.empty() || !gxNeutralMatch() || modeNow() == OFF )
		return;
	GXReturnOffer o;
	for( const Fallen &f : s.fallen )
		if( offered( f, player ) && offer( f, &o ) )
			offers->push_back( o );
}

Bool gxReturnOfferAt( const Player *player, const Coord3D *ground, const Object *obj, GXReturnOffer *o )
{
	using namespace GXReturn;
	if( s.fallen.empty() || !gxNeutralMatch() || modeNow() == OFF )
		return FALSE;
	for( const Fallen &f : s.fallen )
	{
		if( !offered( f, player ) || ( obj != nullptr && !obj->isEffectivelyDead() && !isRuin( f, obj ) ) || !offer( f, o ) )
			continue;
		const GeometryInfo &shape = o->thing->getTemplateGeometryInfo();
		if( inside( ground->x - f.at.x, ground->y - f.at.y, f.angle, shape.getMajorRadius(),
				shape.getGeomType() == GEOMETRY_BOX ? shape.getMinorRadius() : 0.0f ) )
			return TRUE;
	}
	return FALSE;
}

// CHUNK_GXNeutralReturn: the last block of a save. In no crc(): what comes of it is objects, which the CRC sees.
class GXNeutralReturnState : public Snapshot
{
protected:
	virtual void crc( Xfer * ) override {}
	/** Version Info:
		* 1: Initial version - whether the buildings were counted, the serial counter, whose each neutral building was when the map
		*    began, and what fell (GXReturn::Fallen in its order, without `occupied`) */
	virtual void xfer( Xfer *xfer ) override
	{
		using namespace GXReturn;
		XferVersion currentVersion = 1;
		XferVersion version = currentVersion;
		xfer->xferVersion( &version, currentVersion );
		const Bool loads = xfer->getXferMode() == XFER_LOAD;
		if( loads )
			s = Kept();
		xfer->xferBool( &s.known );
		xfer->xferUnsignedInt( &s.serial );

		UnsignedInt count = (UnsignedInt)s.first.size();
		xfer->xferUnsignedInt( &count );
		std::map<ObjectID, TeamID>::iterator it = s.first.begin();
		for( UnsignedInt i = 0; i < count; ++i )
		{
			ObjectID id = loads ? INVALID_ID : it->first;
			UnsignedInt team = loads ? 0 : (UnsignedInt)it->second;
			xfer->xferObjectID( &id );
			xfer->xferUnsignedInt( &team );
			if( loads )
				s.first[ id ] = (TeamID)team;
			else
				++it;
		}

		count = (UnsignedInt)s.fallen.size();
		xfer->xferUnsignedInt( &count );
		for( UnsignedInt i = 0; i < count; ++i )
		{
			if( loads )
				s.fallen.push_back( Fallen() );
			Fallen &f = s.fallen[i];
			UnsignedInt team = (UnsignedInt)f.team;
			xfer->xferUnsignedInt( &f.serial );
			xfer->xferAsciiString( &f.thing );
			xfer->xferCoord3D( &f.at );
			xfer->xferReal( &f.lift );
			xfer->xferReal( &f.angle );
			xfer->xferUnsignedInt( &team );
			f.team = (TeamID)team;
			xfer->xferUnsignedInt( &f.fell );
			xfer->xferUnsignedInt( &f.mark );
			xfer->xferUnsignedInt( &f.notBefore );
			xfer->xferBool( &f.tech );
			xfer->xferBool( &f.named );
			xfer->xferBool( &f.paid );
			xfer->xferBool( &f.swept );
			xfer->xferObjectID( &f.dead );
			xfer->xferSTLObjectIDVector( &f.ruins );
			xfer->xferObjectID( &f.site );
			xfer->xferUnsignedInt( &f.seen );
		}
	}
	/// A loaded game gives out the numbers of objects that are gone again: no such number may stay here.
	virtual void loadPostProcess() override
	{
		using namespace GXReturn;
		for( std::map<ObjectID, TeamID>::iterator it = s.first.begin(); it != s.first.end(); )
			if( TheGameLogic->findObjectByID( it->first ) == nullptr )
				it = s.first.erase( it );
			else
				++it;
		const UnsignedInt next = (UnsignedInt)TheGameLogic->getObjectIDCounter();
		for( Fallen &f : s.fallen )
		{
			f.mark = min( f.mark, next );
			if( f.site != INVALID_ID && TheGameLogic->findObjectByID( f.site ) == nullptr )
				f.site = INVALID_ID;
			if( f.dead == INVALID_ID || TheGameLogic->findObjectByID( f.dead ) != nullptr )
				continue;
			for( const Object *obj = TheGameLogic->getFirstObject(); obj != nullptr; obj = obj->getNextObject() )
				if( obj->getProducerID() == f.dead )
					f.ruins.push_back( obj->getID() );
			f.dead = INVALID_ID;
		}
		fprintf( stderr, "[GXRETURN] loaded: %d neutral buildings, %d fallen\n", (Int)s.first.size(), (Int)s.fallen.size() );
	}
};
static GXNeutralReturnState s_gxNeutralReturnState;
Snapshot *TheGXNeutralReturnState = &s_gxNeutralReturnState;
