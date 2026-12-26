// GXPlaySoldier.inl
// GeneralsX @feature Play a soldier, the simulation's half, see GXPlaySoldier.h. Included by GameLogic.cpp (a new .cpp would
// have to be listed in GameEngine/CMakeLists.txt). Walking, sliding, jumping and climbing are after woshibide's
// FirstPersonMovement.cpp (GPL-3.0); speed, shooting and the way out of a blocked cell are own code.
// One soldier or tank at a time (the tank's own part is GXDriveTank.inl). Not saved: the mode ends before the menu can save.

#include <algorithm>

#include "Common/Recorder.h"
#include "GameLogic/GXDriveRule.h"
#include "GameLogic/GXFootRule.h"
#include "GameLogic/GXPlaySoldier.h"
#include "GameLogic/Module/PhysicsUpdate.h"
#include "GameLogic/TurretAI.h"

namespace GXFoot
{

struct State
{
	ObjectID unit = INVALID_ID;
	const Player *owner = nullptr;
	Int buttons = 0;
	Real yaw = 0.0f;
	ObjectID target = INVALID_ID;
	Coord3D spot = { 0.0f, 0.0f, 0.0f };
	Real vx = 0.0f, vy = 0.0f, vz = 0.0f;
	Real air = 0.0f;									///< the feet over the floor
	Bool jump = FALSE;								///< the key went down since the last tick
	Bool moving = FALSE;							///< it shows its walk
	Bool shooting = FALSE;						///< it shows its shooting pose
	Bool ready = FALSE;								///< the weapon has had its wind-up for this shot
	UnsignedInt lastShot = 0;
	Int climb = 0;										///< the step of a climb, 0 = none
	Coord3D climbFrom = { 0.0f, 0.0f, 0.0f }, climbTo = { 0.0f, 0.0f, 0.0f };
	Real climbOver = 0.0f;

	// a tank only
	Bool drives = FALSE;
	Real speed = 0.0f, turn = 0.0f;		///< a tick, back and right are below 0
	Real across = 0.0f;								///< how far the last tick moved it
	Coord3D at = { 0.0f, 0.0f, 0.0f };	///< where that left it
	Bool turretWas[MAX_TURRETS] = {};	///< it had its own will before the player took it
	Bool onTarget = FALSE;						///< the barrel points where the player does
	Bool face = FALSE;								///< no turret and the trigger held: the hull turns to the spot
	Real faceOff = 0.0f;
	AudioHandle engine = AHSV_NoSound;
};
static State s;

static void stopEngine( Object *unit );
static void takeTurrets( Object *unit );
static void giveTurrets( Object *unit );

static Bool rightKindOfMatch()
{
	const Int mode = TheGameLogic->isInReplayGame() && TheRecorder != nullptr ? TheRecorder->getGameMode() : (Int)TheGameLogic->getGameMode();
	return mode == GAME_SINGLE_PLAYER || mode == GAME_SKIRMISH;
}

static Real floorAt( const Coord3D &at, PathfindLayerEnum layer ) { return TheTerrainLogic->getLayerHeight( at.x, at.y, layer ); }

/// May it stand there? Soldiers pass each other, a tank or a jet is in the way.
static Bool isFree( const Object &unit, PathfindCell *cell )
{
	if (cell == nullptr)
		return FALSE;
	if (cell->getPosUnit() != INVALID_ID && cell->getPosUnit() != unit.getID())
	{
		const Object *other = TheGameLogic->findObjectByID( cell->getPosUnit() );
		if (other != nullptr && !other->isKindOf( KINDOF_INFANTRY ))
			return FALSE;
	}
	return TheAI->pathfinder()->validMovementPosition( false, unit.getAIUpdateInterface()->getLocomotorSet().getValidSurfaces(), cell );
}

/// The ground's or the bridge's cell there. getCell answers with the ground's past the end of a bridge: that one is none of the bridge's.
static PathfindCell *cellOn( PathfindLayerEnum layer, const Coord3D &at )
{
	PathfindCell *cell = TheAI->pathfinder()->getCell( layer, &at );
	return cell == nullptr || (cell->getLayer() != layer && layer != LAYER_GROUND) ? nullptr : cell;
}

static Bool passes( const Object &unit, PathfindCell *cell )
{
	return cell != nullptr && TheAI->pathfinder()->validMovementPosition( unit.getCrusherLevel() > 0,
		unit.getAIUpdateInterface()->getLocomotorSet().getValidSurfaces(), cell );
}

/// The cell at `next` and its layer: from the ground to a bridge or back only where the path grid joins them, which is one row of
/// cells. So there it looks ahead: the one that goes on is taken. nullptr = no way.
static PathfindCell *cellOf( const Object &unit, PathfindCell *from, const Coord3D &at, const Coord3D &next, PathfindLayerEnum layer, PathfindLayerEnum &nextLayer )
{
	PathfindCell *to = cellOn( layer, next );
	nextLayer = layer;
	PathfindLayerEnum other = from != nullptr ? from->getConnectLayer() : LAYER_INVALID;
	if (other == LAYER_INVALID && to != nullptr)
		other = to->getConnectLayer();
	if (other == LAYER_INVALID || other == layer)
		return to;
	PathfindCell *joined = cellOn( other, next );
	Bool here = passes( unit, to ), there = passes( unit, joined );
	if (!there)
		return to;
	const Real dx = next.x - at.x, dy = next.y - at.y, length = sqrtf( dx * dx + dy * dy );
	for (Int i = 1; i <= 6 && here == there && length > 0.0f; ++i)		// the bank under a bridge is free ground for a while
	{
		const Real ahead = i * PATHFIND_CELL_SIZE_F / length;
		const Coord3D further = { next.x + dx * ahead, next.y + dy * ahead, next.z };
		here = passes( unit, cellOn( layer, further ) );
		there = passes( unit, cellOn( other, further ) );
	}
	// both go on, or none: the nearer one in height
	if (here == there ? TheTerrainLogic->getLayerForDestination( &next ) != other : here)
		return to;
	nextLayer = other;
	return joined;
}

/// One step on the ground or on a bridge.
static Bool step( const Object &unit, Coord3D &at, PathfindLayerEnum &layer, Real dx, Real dy )
{
	if (dx == 0.0f && dy == 0.0f)
		return TRUE;
	Pathfinder *paths = TheAI->pathfinder();
	Coord3D next = { at.x + dx, at.y + dy, at.z };
	PathfindCell *from = paths->getCell( layer, &at );
	PathfindLayerEnum nextLayer = layer;
	PathfindCell *to = cellOf( unit, from, at, next, layer, nextLayer );
	if (to == nullptr)
		return FALSE;
	// one that stands in a blocked cell already (out of a building's door) may walk on until it is out
	if (from != to && isFree( unit, from ))
	{
		if (!isFree( unit, to ))
			return FALSE;
		if (dx != 0.0f && dy != 0.0f && layer == nextLayer)
		{
			// not through between two obstacles that touch at a corner
			const Coord3D acrossX = { next.x, at.y, at.z }, acrossY = { at.x, next.y, at.z };
			if (!isFree( unit, paths->getCell( layer, &acrossX ) ) || !isFree( unit, paths->getCell( layer, &acrossY ) ))
				return FALSE;
		}
	}
	Coord3D normal;
	const Real floor = TheTerrainLogic->getLayerHeight( next.x, next.y, nextLayer, &normal );
	const Real rise = floor > floorAt( at, layer ) ? floor - at.z : 0.0f;
	if (!GXFootRule::canStep( rise, normal.z ))
		return FALSE;
	at.x = next.x;
	at.y = next.y;
	layer = nextLayer;
	return TRUE;
}

/// Over a fence, a barrier or a low wall, if there is free ground at its other side.
static Bool beginClimb( const Object &unit, const Coord3D &at, GXFootRule::Way w )
{
	const PathfindLayerEnum layer = unit.getLayer();
	const Real base = floorAt( at, layer );
	Real highest = base;
	Bool crossed = FALSE;
	for (Real distance = 1.0f; distance <= 2 * PATHFIND_CELL_SIZE_F; distance += 1.0f)
	{
		Coord3D probe = { at.x + w.x * distance, at.y + w.y * distance, base };
		PathfindCell *cell = TheAI->pathfinder()->getCell( layer, &probe );
		if (cell == nullptr || cell->getLayer() != layer)
			return FALSE;
		if (isFree( unit, cell ))
		{
			if (!crossed)
				continue;
			probe.z = floorAt( probe, layer );
			if (probe.z > base + GXFootRule::CLIMB || probe.z < base - GXFootRule::STEP_UP)
				return FALSE;
			s.climbFrom = at;
			s.climbFrom.z = base;
			s.climbTo = probe;
			s.climbOver = std::max( (Real)GXFootRule::STEP_UP, highest - std::min( base, probe.z ) + 1.0f );
			s.climb = 1;
			s.vx = s.vy = s.vz = s.air = 0.0f;
			return TRUE;
		}
		const Object *cover = TheGameLogic->findObjectByID( cell->getObstacleID() );
		if (cover == nullptr || !cover->isKindOf( KINDOF_IMMOBILE ))
			return FALSE;
		const Real top = cover->getPosition()->z + cover->getGeometryInfo().getMaxHeightAbovePosition();
		if (top > base + GXFootRule::CLIMB)
			return FALSE;
		highest = std::max( highest, top );
		crossed = TRUE;
	}
	return FALSE;
}

static void endShooting( Object *unit )
{
	s.ready = FALSE;
	if (!s.shooting)
		return;
	s.shooting = FALSE;
	// as AIAttackState::onExit and AIAttackFireWeaponState::onExit
	unit->clearStatus( MAKE_OBJECT_STATUS_MASK2( OBJECT_STATUS_IS_FIRING_WEAPON, OBJECT_STATUS_IS_ATTACKING ) );
	unit->clearModelConditionState( MODELCONDITION_ATTACKING );
	Weapon *weapon = unit->getCurrentWeapon();
	if (weapon != nullptr && weapon->getStatus() == PRE_ATTACK)
		weapon->setPreAttackFinishedFrame( 0 );
}

/// The trigger is held: a shot as soon as the weapon has one, at what the player points at. Weapon, range, wind-up, clip
/// and reload are the game's own (AIAttackFireWeaponState); only the walk to the target and the turn are the player's.
static void shoot( Object *unit )
{
	const UnsignedInt now = TheGameLogic->getFrame();
	Object *victim = nullptr;
	Bool can = (s.buttons & GXFootRule::FIRE) != 0 && !unit->isDisabled() && s.climb == 0;
	if (can && s.target != INVALID_ID)
	{
		victim = TheGameLogic->findObjectByID( s.target );
		const Relationship side = victim != nullptr ? unit->getRelationship( victim ) : ALLIES;
		can = side != ALLIES && unit->getAbleToAttackSpecificObject( side == ENEMIES ? ATTACK_NEW_TARGET : ATTACK_NEW_TARGET_FORCED, victim,
			CMD_FROM_PLAYER ) >= ATTACKRESULT_POSSIBLE_AFTER_MOVING;
	}
	else if (can)
		can = unit->getAbleToUseWeaponAgainstTarget( ATTACK_NEW_TARGET_FORCED, nullptr, &s.spot, CMD_FROM_PLAYER ) >= ATTACKRESULT_POSSIBLE_AFTER_MOVING;
	Weapon *weapon = unit->getCurrentWeapon();
	if (can && (weapon == nullptr || weapon->getStatus() != PRE_ATTACK))
	{
		unit->chooseBestWeaponForTarget( victim, PREFER_MOST_DAMAGE, CMD_FROM_PLAYER );
		weapon = unit->getCurrentWeapon();
	}
	can = can && weapon != nullptr
		&& (victim != nullptr ? weapon->isWithinAttackRange( unit, victim ) : weapon->isWithinAttackRange( unit, &s.spot ))
		&& (!s.drives || s.onTarget);
	if (!can)
	{
		if (now > s.lastShot + LOGICFRAMES_PER_SECOND / 2 || (weapon != nullptr && weapon->getStatus() == PRE_ATTACK))
			endShooting( unit );
		return;
	}
	if (!s.shooting)
	{
		s.shooting = TRUE;
		s.ready = FALSE;
		s.lastShot = now;
		weapon->setMaxShotCount( NO_MAX_SHOTS_LIMIT );
		unit->setStatus( MAKE_OBJECT_STATUS_MASK2( OBJECT_STATUS_IS_FIRING_WEAPON, OBJECT_STATUS_IS_ATTACKING ) );
		unit->setModelConditionState( MODELCONDITION_ATTACKING );
	}
	if (weapon->getStatus() != READY_TO_FIRE)
		return;
	if (!s.ready)
	{
		s.ready = TRUE;
		unit->preFireCurrentWeapon( victim );
		if (weapon->getStatus() != READY_TO_FIRE)
			return;
	}
	s.ready = FALSE;
	s.lastShot = now;
	unit->setFiringConditionForCurrentWeapon();
	if (victim != nullptr)
		unit->fireCurrentWeapon( victim );
	else
		unit->fireCurrentWeapon( &s.spot );
}

static void walk( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	PhysicsBehavior *physics = unit->getPhysics();
	const Coord3D start = *unit->getPosition();
	Coord3D at = start;
	PathfindLayerEnum layer = unit->getLayer();
	Real floor = floorAt( at, layer );
	at.z = floor + s.air;

	// its own speed: upgrades and wounds count
	const Locomotor *legs = ai->getCurLocomotor();
	const Real own = legs != nullptr && !unit->isDisabled()
		? legs->getMaxSpeedForCondition( unit->getBodyModule()->getDamageState() ) * LOGICFRAMES_PER_SECOND : 0.0f;
	const Real sinYaw = WWMath::SinTrig( s.yaw ), cosYaw = WWMath::CosTrig( s.yaw );
	const GXFootRule::Way w = GXFootRule::way( own > 0.0f ? s.buttons : 0, sinYaw, cosYaw );
	const Real wanted = GXFootRule::speed( s.buttons, own );
	if (s.jump && own > 0.0f && s.air == 0.0f && s.climb == 0)
		s.vz = GXFootRule::jumpSpeed();
	s.jump = FALSE;

	for (Int i = 0; i < GXFootRule::STEPS_A_SECOND / LOGICFRAMES_PER_SECOND; ++i)
	{
		if (s.climb != 0)
		{
			if (!isFree( *unit, TheAI->pathfinder()->getCell( layer, &s.climbTo ) ))
			{
				at = s.climbFrom;		// something came to stand there
				floor = at.z;
				s.climb = 0;
				continue;
			}
			Real across = 0.0f, up = 0.0f;
			GXFootRule::climb( (Real)s.climb / GXFootRule::CLIMB_STEPS, s.climbOver, across, up );
			at.x = s.climbFrom.x + across * (s.climbTo.x - s.climbFrom.x);
			at.y = s.climbFrom.y + across * (s.climbTo.y - s.climbFrom.y);
			at.z = s.climbFrom.z + across * (s.climbTo.z - s.climbFrom.z) + up;
			if (++s.climb > GXFootRule::CLIMB_STEPS)
			{
				at = s.climbTo;
				floor = at.z;
				s.climb = 0;
			}
			continue;
		}
		if (s.air == 0.0f || w.x != 0.0f || w.y != 0.0f)
			GXFootRule::speedUp( s.vx, s.vy, w, wanted, own > 0.0f ? own : 30.0f, s.air > 0.0f );
		if (!step( *unit, at, layer, s.vx * GXFootRule::STEP, s.vy * GXFootRule::STEP ))
		{
			if ((s.buttons & GXFootRule::JUMP) && (w.x != 0.0f || w.y != 0.0f) && beginClimb( *unit, at, w ))
				continue;
			GXFootRule::slide( s.vx, s.vy, [&]( Real x, Real y ) { return step( *unit, at, layer, x, y ) != FALSE; } );
		}
		const Real nextFloor = floorAt( at, layer );
		if (s.air > 0.0f || s.vz > 0.0f || floor - nextFloor > GXFootRule::STEP_UP)
			s.air = GXFootRule::fall( at.z, nextFloor, s.vz );
		floor = nextFloor;
		at.z = floor + s.air;
	}

	const Bool moved = at.x != start.x || at.y != start.y;
	if (moved || at.z != start.z)
	{
		Matrix3D transform( true );
		transform.Rotate_Z( sinYaw, cosYaw );
		transform.Set_Translation( Vector3( at.x, at.y, at.z ) );
		unit->setTransformMatrix( &transform );
		if (layer != unit->getLayer())
			unit->setLayer( layer );		// Pathfinder::updateLayer says no to the first steps onto a bridge
		if (moved)
			TheAI->pathfinder()->updateGoal( unit, &at, unit->getLayer() );
		if (physics != nullptr)
			physics->scrubVelocityZ( 0.0f );
	}
	else if (fabsf( unit->getOrientation() - s.yaw ) > 0.001f)
		unit->setOrientation( s.yaw );

	if (moved != s.moving)
	{
		s.moving = moved;
		if (moved)
			unit->setModelConditionState( MODELCONDITION_MOVING );
		else
			unit->clearModelConditionState( MODELCONDITION_MOVING );
	}
	ai->setFinalPosition( &at );		// no drift back to where its last order ended
}

}  // namespace GXFoot

#include "GXDriveTank.inl"

namespace GXFoot
{

static void letGo()
{
	Object *unit = s.unit != INVALID_ID ? TheGameLogic->findObjectByID( s.unit ) : nullptr;
	if (unit != nullptr && !unit->isDestroyed())
	{
		endShooting( unit );
		if (s.moving)
			unit->clearModelConditionState( MODELCONDITION_MOVING );
		if (s.drives)
		{
			stopEngine( unit );
			giveTurrets( unit );
		}
		if (!unit->isEffectivelyDead() && unit->getContainedBy() == nullptr)
		{
			if (s.climb != 0)
				unit->setPosition( &s.climbFrom );
			else if (s.air > 0.0f && unit->getPhysics() != nullptr)
			{
				// the rest of the jump is the game's own fall, in its units a tick
				PhysicsBehavior *physics = unit->getPhysics();
				physics->setAllowToFall( true );
				physics->scrubVelocityZ( 0.0f );
				const Coord3D speed = { 0.0f, 0.0f, s.vz * SECONDS_PER_LOGICFRAME_REAL };
				physics->addVelocityTo( &speed );
			}
			if (unit->getAIUpdateInterface() != nullptr)
				unit->getAIUpdateInterface()->aiIdle( CMD_FROM_PLAYER );		// takes its own cell again and looks out for enemies
		}
	}
	if (s.unit != INVALID_ID)
		fprintf( stderr, "[GXFOOT] unit %u let go, frame %u\n", (unsigned)s.unit, TheGameLogic->getFrame() );
	s = State();
}

}  // namespace GXFoot

Bool gxFootCan( const Object *unit, const Player *owner )
{
	return unit != nullptr && owner != nullptr && unit->getControllingPlayer() == owner
		&& (unit->isKindOf( KINDOF_INFANTRY ) || GXFoot::canDrive( unit ))
		&& !unit->isKindOf( KINDOF_MOB_NEXUS ) && !unit->isKindOf( KINDOF_IGNORED_IN_GUI ) && !unit->isKindOf( KINDOF_IMMOBILE )
		&& !unit->isEffectivelyDead() && !unit->isDestroyed() && unit->getContainedBy() == nullptr
		&& unit->getAIUpdateInterface() != nullptr && unit->getAIUpdateInterface()->isDoingGroundMovement();
}

Bool gxFootDrives( const Object *unit ) { return unit != nullptr && !unit->isKindOf( KINDOF_INFANTRY ); }

Bool gxFootControls( ObjectID unit ) { return unit != INVALID_ID && unit == GXFoot::s.unit; }

/// (soldier, keys, heading, target or none, spot). Keys 0 = let go.
void gxFootOrder( const GameMessage *msg, const Player *sender )
{
	using namespace GXFoot;
	if (msg->getArgumentCount() != 5 || msg->getArgumentDataType( 0 ) != ARGUMENTDATATYPE_OBJECTID
		|| msg->getArgumentDataType( 1 ) != ARGUMENTDATATYPE_INTEGER || msg->getArgumentDataType( 2 ) != ARGUMENTDATATYPE_REAL
		|| msg->getArgumentDataType( 3 ) != ARGUMENTDATATYPE_OBJECTID || msg->getArgumentDataType( 4 ) != ARGUMENTDATATYPE_LOCATION)
		return;
	const ObjectID id = msg->getArgument( 0 )->objectID;
	const Int buttons = msg->getArgument( 1 )->integer;
	const Real yaw = msg->getArgument( 2 )->real;
	const Coord3D spot = msg->getArgument( 4 )->location;
	if (!(buttons & GXFootRule::ON))
	{
		if (id == s.unit && sender == s.owner)
			letGo();
		return;
	}
	Object *unit = TheGameLogic->findObjectByID( id );
	if (!rightKindOfMatch() || !(yaw >= -7.0f && yaw <= 7.0f) || !gxFootCan( unit, sender )
		|| !(fabsf( spot.x ) < 1.0e6f && fabsf( spot.y ) < 1.0e6f && fabsf( spot.z ) < 1.0e6f))
		return;
	if (id != s.unit)
	{
		letGo();
		s.unit = id;
		s.owner = sender;
		unit->getAIUpdateInterface()->aiIdle( CMD_FROM_PLAYER );
		if (unit->getPhysics() != nullptr)
			unit->getPhysics()->scrubVelocity2D( 0.0f );
		s.drives = gxFootDrives( unit );
		if (s.drives)
		{
			s.at = *unit->getPosition();
			takeTurrets( unit );
		}
		fprintf( stderr, "[GXFOOT] unit %u played, frame %u\n", (unsigned)id, TheGameLogic->getFrame() );
	}
	if ((buttons & GXFootRule::JUMP) && !(s.buttons & GXFootRule::JUMP))
		s.jump = TRUE;
	s.buttons = buttons;
	s.yaw = yaw;
	s.target = msg->getArgument( 3 )->objectID;
	s.spot = spot;
}

void gxFootUpdate()
{
	using namespace GXFoot;
	if (s.unit == INVALID_ID)
		return;
	Object *unit = TheGameLogic->findObjectByID( s.unit );
	if (!gxFootCan( unit, s.owner ))
	{
		letGo();
		return;
	}
	if (unit->getPhysics() != nullptr && unit->getPhysics()->getIsStunned())
	{
		// a blast throws it: that flight is the game's
		endShooting( unit );
		s.vx = s.vy = s.vz = s.air = 0.0f;
		s.climb = 0;
		s.speed = s.turn = s.across = 0.0f;
		s.at = *unit->getPosition();
		return;
	}
	if (!unit->getAIUpdateInterface()->isIdle())
		unit->getAIUpdateInterface()->aiIdle( CMD_FROM_PLAYER );		// a script or a crate called it
	if (s.drives)
	{
		drive( unit );
		aim( unit );
	}
	else
		walk( unit );
	shoot( unit );
}

void gxFootReset() { GXFoot::s = GXFoot::State(); }
