// GXDriveTank.inl
// GeneralsX @feature Drive a tank, the simulation's half: the hull, the walls and the turret of the one the player drives. Its
// shots are the soldier's (shoot in GXPlaySoldier.inl, which includes this). See GXPlaySoldier.h, the numbers are in GXDriveRule.h.
// The place is set here every tick. The speed is handed to the game's physics too, which crushes, tilts and moves the tracks by it.

namespace GXFoot
{

/// Tracks and wheels. Not what must unfold before it shoots, and not what drives itself all the time. A DRONE may be: some mods
/// call their biggest tanks that, so that no sniper takes the crew. What follows another unit is not.
static Bool canDrive( const Object *unit )
{
	if (!unit->isKindOf( KINDOF_VEHICLE ) || unit->isKindOf( KINDOF_AIRCRAFT ) || unit->isKindOf( KINDOF_BOAT )
		|| unit->isKindOf( KINDOF_IMMOBILE ) || unit->isKindOf( KINDOF_DOZER ) || unit->isKindOf( KINDOF_HARVESTER ) || unit->getPhysics() == nullptr)
		return FALSE;
	static const NameKeyType unfolds = NAMEKEY( "DeployStyleAIUpdate" ), follows = NAMEKEY( "SlavedUpdate" );
	if (unit->findUpdateModule( unfolds ) != nullptr || unit->findUpdateModule( follows ) != nullptr)
		return FALSE;
	const AIUpdateInterface *ai = unit->getAIUpdateInterface();
	const Locomotor *loco = ai != nullptr ? ai->getCurLocomotor() : nullptr;
	return loco != nullptr
		&& (loco->getAppearance() == LOCO_TREADS || loco->getAppearance() == LOCO_WHEELS_FOUR || loco->getAppearance() == LOCO_MOTORCYCLE);
}

/// Is the cell in the way? What the tank crushes is not, and its own soldiers are told to step aside.
static Bool blocks( Object &unit, PathfindCell *cell )
{
	if (cell == nullptr)
		return TRUE;
	const ObjectID id = cell->getPosUnit();
	Object *other = id != INVALID_ID && id != unit.getID() ? TheGameLogic->findObjectByID( id ) : nullptr;
	if (other != nullptr && !other->isEffectivelyDead() && !unit.canCrushOrSquish( other ))
	{
		AIUpdateInterface *ai = other->getAIUpdateInterface();
		if (ai != nullptr && unit.getRelationship( other ) == ALLIES && ai->isIdle() && !other->testStatus( OBJECT_STATUS_IS_USING_ABILITY ))
			ai->aiMoveAwayFromUnit( &unit, CMD_FROM_AI );
		if (!other->isKindOf( KINDOF_INFANTRY ))
			return TRUE;
	}
	return !passes( unit, cell );
}

/// How many cells under the tank are in its way at this spot, and whether its middle one is.
static Int blocked( Object &unit, const Coord3D &at, PathfindLayerEnum layer, Bool &middleBlocked )
{
	Int low = 0, high = 0;
	bool middle = true;
	GXDriveRule::width( unit.getGeometryInfo().getBoundingCircleRadius(), PATHFIND_CELL_SIZE_F, low, high, middle );
	const Real half = middle ? 0.0f : 0.5f;
	const Int cx = REAL_TO_INT_FLOOR( at.x / PATHFIND_CELL_SIZE_F + half ), cy = REAL_TO_INT_FLOOR( at.y / PATHFIND_CELL_SIZE_F + half );
	Pathfinder *paths = TheAI->pathfinder();
	// where a bridge begins its cells carry the tank too, and a wide one may hang over the side a little
	PathfindLayerEnum other = layer != LAYER_GROUND ? LAYER_GROUND : LAYER_INVALID;
	for (Int x = cx + low; x <= cx + high && other == LAYER_INVALID; ++x)
		for (Int y = cy + low; y <= cy + high && other == LAYER_INVALID; ++y)
		{
			const PathfindCell *cell = paths->getCell( layer, x, y );
			other = cell != nullptr ? cell->getConnectLayer() : LAYER_INVALID;
		}
	const Bool bridge = other != LAYER_INVALID;
	Int n = 0;
	for (Int x = cx + low; x <= cx + high; ++x)
		for (Int y = cy + low; y <= cy + high; ++y)
		{
			if (bridge && (x < cx - 1 || x > cx + 1 || y < cy - 1 || y > cy + 1))
				continue;
			if (!blocks( unit, paths->getCell( layer, x, y ) ))
				continue;
			PathfindCell *joined = bridge ? paths->getCell( other, x, y ) : nullptr;
			n += joined != nullptr && joined->getLayer() == other && !blocks( unit, joined ) ? 0 : 1;
		}
	middleBlocked = blocks( unit, paths->getCell( layer, &at ) );
	return n;
}

static Bool roll( Object &unit, Coord3D &at, PathfindLayerEnum &layer, Real dx, Real dy )
{
	if (dx == 0.0f && dy == 0.0f)
		return TRUE;
	const Coord3D next = { at.x + dx, at.y + dy, at.z };
	PathfindLayerEnum nextLayer = layer;
	PathfindCell *from = TheAI->pathfinder()->getCell( layer, &at );
	if (cellOf( unit, from, at, next, layer, nextLayer ) == nullptr)
		return FALSE;
	Bool middleIn = FALSE, middleThere = FALSE;
	const Int there = blocked( unit, next, nextLayer, middleThere );
	if (there > 0 || middleThere)
	{
		const Int in = blocked( unit, at, layer, middleIn );
		if (!GXDriveRule::fits( in, there, middleIn != FALSE, middleThere != FALSE ))
			return FALSE;
	}
	at.x = next.x;
	at.y = next.y;
	layer = nextLayer;
	return TRUE;
}

/// As AIInternalMoveToState::startMoveSound.
static void startEngine( Object *unit )
{
	const ThingTemplate *t = unit->getTemplate();
	const Bool hurt = IS_CONDITION_WORSE( unit->getBodyModule()->getDamageState(), BODY_DAMAGED );
	AudioEventRTS sound = hurt ? *t->getSoundMoveStartDamaged() : *t->getSoundMoveStart();
	const Bool once = !sound.getEventName().isEmpty();
	if (!once)
		sound = hurt ? *t->getSoundMoveLoopDamaged() : *t->getSoundMoveLoop();
	if (sound.getEventName().isEmpty())
		return;
	sound.setObjectID( unit->getID() );
	const AudioHandle handle = TheAudio->addAudioEvent( &sound );
	if (!once)
		s.engine = handle;
}

static void stopEngine( Object *unit )
{
	if (s.engine != AHSV_NoSound)
		TheAudio->removeAudioEvent( s.engine );
	s.engine = AHSV_NoSound;
	PhysicsBehavior *physics = unit->getPhysics();
	if (physics != nullptr)
	{
		physics->scrubVelocity2D( 0.0f );
		physics->setTurning( TURN_NONE );
	}
}

static void drive( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	PhysicsBehavior *physics = unit->getPhysics();
	const Locomotor *loco = ai->getCurLocomotor();
	const BodyDamageType hurt = unit->getBodyModule()->getDamageState();
	const Real ticks = (Real)LOGICFRAMES_PER_SECOND;
	const Bool works = !unit->isDisabled();
	GXDriveRule::Tank tank;
	tank.speed = loco->getMaxSpeedForCondition( hurt );
	tank.faster = loco->getMaxAcceleration( hurt );
	tank.brake = loco->getBraking();
	tank.turn = loco->getMaxTurnRate( hurt );
	tank.wheels = loco->getAppearance() != LOCO_TREADS;

	// the physics rolled it on by the speed of the last tick, which this one counts itself. Anything more was somebody else.
	const Coord3D now = *unit->getPosition();
	const Real ox = now.x - s.at.x, oy = now.y - s.at.y, own = 1.5f * s.across + 0.5f;
	Coord3D at = ox * ox + oy * oy <= own * own ? s.at : now;
	PathfindLayerEnum layer = unit->getLayer();

	const Int keys = works ? s.buttons : 0;
	s.speed = works ? GXDriveRule::speed( s.speed, keys, tank, ticks ) : 0.0f;
	const Real heading = unit->getOrientation();
	const Bool byKeys = (keys & (GXFootRule::LEFT | GXFootRule::RIGHT)) != 0;
	if (!works)
		s.turn = 0.0f;
	else if (!byKeys && s.face)
		s.turn = GXDriveRule::turnTo( s.turn, tank.wheels && s.speed == 0.0f ? tank.speed * 0.1f : s.speed, s.faceOff, tank, ticks );
	else if (!byKeys && (keys & GXFootRule::STEER) && s.speed != 0.0f)
		s.turn = GXDriveRule::turnTo( s.turn, s.speed, stdAngleDiff( s.yaw, heading ), tank, ticks );
	else
		s.turn = GXDriveRule::turn( s.turn, s.speed, keys, tank, ticks );
	const Real yaw = normalizeAngle( heading + s.turn );
	const Real sinYaw = WWMath::SinTrig( yaw ), cosYaw = WWMath::CosTrig( yaw );

	// ahead, or along the wall
	const Coord3D was = at;
	const Real dx = cosYaw * s.speed, dy = sinYaw * s.speed;
	if (!roll( *unit, at, layer, dx, dy ))
	{
		roll( *unit, at, layer, dx, 0.0f );
		roll( *unit, at, layer, 0.0f, dy );
		const Real gone = sqrtf( sqr( at.x - was.x ) + sqr( at.y - was.y ) );
		s.speed = s.speed < 0.0f ? -gone : gone;
	}
	at.z = floorAt( at, layer );
	const Real mx = at.x - was.x, my = at.y - was.y;
	s.across = sqrtf( mx * mx + my * my );
	s.at = at;

	// at an even speed the physics has put it exactly there already, but its layer and its goal are still to be told
	if (s.across > 0.0f || now.x != at.x || now.y != at.y || now.z != at.z || s.turn != 0.0f || layer != unit->getLayer())
	{
		Matrix3D transform( true );
		transform.Rotate_Z( sinYaw, cosYaw );
		transform.Set_Translation( Vector3( at.x, at.y, at.z ) );
		unit->setTransformMatrix( &transform );
		if (layer != unit->getLayer())
			unit->setLayer( layer );		// Pathfinder::updateLayer says no to the first steps onto a bridge
		TheAI->pathfinder()->updateGoal( unit, &at, unit->getLayer() );
	}
	physics->scrubVelocity2D( 0.0f );
	physics->scrubVelocityZ( 0.0f );
	const Bool moved = s.across > 0.0f;
	if (moved)
	{
		const Coord3D speed = { mx, my, 0.0f }, none = { 0.0f, 0.0f, 0.0f };
		physics->addVelocityTo( &speed );
		physics->applyMotiveForce( &none );		// it is driven, not pushed
	}
	physics->setTurning( s.turn > 0.0001f ? TURN_POSITIVE : s.turn < -0.0001f ? TURN_NEGATIVE : TURN_NONE );
	if (moved != s.moving)
	{
		s.moving = moved;
		if (moved)
		{
			unit->setModelConditionState( MODELCONDITION_MOVING );
			startEngine( unit );
		}
		else
		{
			unit->clearModelConditionState( MODELCONDITION_MOVING );
			if (s.engine != AHSV_NoSound)
				TheAudio->removeAudioEvent( s.engine );
			s.engine = AHSV_NoSound;
		}
	}
	ai->setFinalPosition( &at );		// no drift back to where its last order ended
}

static void takeTurrets( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	for (Int i = 0; i < MAX_TURRETS; ++i)
	{
		const WhichTurretType which = (WhichTurretType)i;
		TurretAI *turret = ai->gxTurret( which );
		s.turretWas[i] = turret != nullptr && turret->isTurretEnabled();
		if (turret == nullptr)
			continue;
		// aim and let go: one on its way back to the middle would go on turning there
		turret->setTurretTargetPosition( unit->getPosition() );
		turret->setTurretTargetPosition( nullptr );
		turret->setTurretEnabled( FALSE );
	}
}

static void giveTurrets( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	unit->clearModelConditionState( MODELCONDITION_TURRET_ROTATE );
	for (Int i = 0; ai != nullptr && i < MAX_TURRETS; ++i)
		if (s.turretWas[i])
		{
			ai->setTurretEnabled( (WhichTurretType)i, TRUE );
			ai->recenterTurret( (WhichTurretType)i );
		}
}

/// How high the turret should point, as TurretAIAimTurretState::update.
static Real pitchTo( const Object *unit, const TurretAI &turret, const Object *victim, const Coord3D &spot )
{
	if (turret.getFirePitch() > 0.0f)
		return turret.getFirePitch();
	Coord3D v;
	ThePartitionManager->getVectorTo( unit, &spot, FROM_CENTER_3D, v );
	v.z -= unit->getGeometryInfo().getMaxHeightAbovePosition() / 2;
	const Real length = v.length();
	Real pitch = length > 0.0f ? ASin( v.z / length ) : 0.0f;
	const AIUpdateInterface *theirs = victim != nullptr ? victim->getAIUpdateInterface() : nullptr;
	if (turret.getGroundUnitPitch() > 0.0f
		&& (victim == nullptr || victim->isKindOf( KINDOF_IMMOBILE ) || (theirs != nullptr && theirs->isDoingGroundMovement())))
	{
		const Weapon *weapon = unit->getCurrentWeapon();
		const Real range = weapon != nullptr ? weapon->getAttackRange( unit ) : 1.0f;
		pitch += turret.getGroundUnitPitch() * length / (range < 1.0f ? 1.0f : range);
	}
	return pitch < turret.getMinPitch() ? turret.getMinPitch() : pitch;
}

/// The turret follows the player at its own speed. With none the hull has to point there.
static void aim( Object *unit )
{
	AIUpdateInterface *ai = unit->getAIUpdateInterface();
	const Weapon *weapon = unit->getCurrentWeapon();
	s.onTarget = s.face = FALSE;
	if (weapon == nullptr || unit->isDisabled())
		return;
	// the model finds its turret and barrels when the match first asks for them: the crew does with its first shot, too late here
	if (unit->getDrawable() != nullptr)
		unit->getDrawable()->getBarrelCount( weapon->getWeaponSlot() );
	const Object *victim = s.target != INVALID_ID ? TheGameLogic->findObjectByID( s.target ) : nullptr;
	const Coord3D spot = victim != nullptr ? *victim->getPosition() : s.spot;
	const Coord3D *at = unit->getPosition();
	const Real x = spot.x - at->x, y = spot.y - at->y;
	if (x * x + y * y < 1.0f)
		return;
	const Real off = stdAngleDiff( WWMath::Atan2( y, x ), unit->getOrientation() );
	TurretAI *turret = ai->gxTurret( ai->getWhichTurretForCurWeapon() );
	if (turret == nullptr || turret->getTurnRate() <= 0.0f)
	{
		const Real still = turret != nullptr ? turret->getTurretAngle() : 0.0f;
		s.faceOff = stdAngleDiff( off, still );
		s.onTarget = GXDriveRule::onTarget( s.faceOff, weapon->getTemplate()->getAimDelta() );
		s.face = (s.buttons & GXFootRule::FIRE) != 0 && fabsf( s.faceOff ) > 0.005f;
		return;
	}
	Bool high = TRUE;
	const Real pitch = turret->isAllowsPitch() ? pitchTo( unit, *turret, victim, spot ) : 0.0f;
#if GX_LOGIC_60HZ
	if ((TheGameLogic->getFrame() & 1) == 0)		// a turret turns every other tick, twice as far (updateTurretAI)
#endif
	{
		turret->friend_turnTowardsAngle( off, 1.0f, GXDriveRule::ON_TARGET );
		if (turret->isAllowsPitch())
			turret->friend_turnTowardsPitch( pitch, 1.0f );
	}
	if (turret->isAllowsPitch())
		high = GXDriveRule::onTarget( stdAngleDiff( pitch, turret->getTurretPitch() ), 0.1f );
	s.onTarget = high && GXDriveRule::onTarget( stdAngleDiff( off, turret->getTurretAngle() ), 0.0f );
}

}  // namespace GXFoot
