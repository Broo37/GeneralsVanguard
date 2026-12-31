/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

// FILE: JetSlowDeathBehavior.cpp /////////////////////////////////////////////////////////////////
// Author: Colin Day
// Desc:   Death sequence for jets
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include "PreRTS.h"	// This must go first in EVERY cpp file in the GameEngine

#include "Common/GlobalData.h"
#include "Common/ThingTemplate.h"
#include "Common/Xfer.h"
#include "GameClient/FXList.h"
#include "GameClient/GameClient.h"
#include "GameClient/GXBattlefieldLooks.h"		// gxLooksSetting: GXHud.ini
#include "GameClient/InGameUI.h"
#include "GameClient/ParticleSys.h"
#include "GameLogic/AI.h"
#include "GameLogic/AIPathfind.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Locomotor.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/JetSlowDeathBehavior.h"
#include "GameLogic/Module/PhysicsUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/ObjectCreationList.h"
#include "GameLogic/TerrainLogic.h"


///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
JetSlowDeathBehaviorModuleData::JetSlowDeathBehaviorModuleData()
{

	m_fxOnGroundDeath = nullptr;
	m_oclOnGroundDeath = nullptr;

	m_fxInitialDeath = nullptr;
	m_oclInitialDeath = nullptr;

	m_delaySecondaryFromInitialDeath = 0;
	m_fxSecondary = nullptr;
	m_oclSecondary = nullptr;

	m_fxHitGround = nullptr;
	m_oclHitGround = nullptr;

	m_delayFinalBlowUpFromHitGround = 0;
	m_fxFinalBlowUp = nullptr;
	m_oclFinalBlowUp = nullptr;

	m_rollRate = 0.0f;
	m_rollRateDelta = 1.0f;
	m_pitchRate = 0.0f;
	m_fallHowFast = 0.0f;

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
/*static*/ void JetSlowDeathBehaviorModuleData::buildFieldParse( MultiIniFieldParse &p )
{
  SlowDeathBehaviorModuleData::buildFieldParse( p );

	static const FieldParse dataFieldParse[] =
	{

		{ "FXOnGroundDeath",	INI::parseFXList,	nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fxOnGroundDeath ) },
		{ "OCLOnGroundDeath", INI::parseObjectCreationList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_oclOnGroundDeath ) },

		{ "FXInitialDeath",	INI::parseFXList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fxInitialDeath ) },
		{ "OCLInitialDeath", INI::parseObjectCreationList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_oclInitialDeath ) },

		{ "DelaySecondaryFromInitialDeath",	INI::parseDurationUnsignedInt, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_delaySecondaryFromInitialDeath ) },
		{ "FXSecondary",	INI::parseFXList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fxSecondary ) },
		{ "OCLSecondary", INI::parseObjectCreationList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_oclSecondary ) },

		{ "FXHitGround", INI::parseFXList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fxHitGround ) },
		{ "OCLHitGround", INI::parseObjectCreationList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_oclHitGround ) },

		{ "DelayFinalBlowUpFromHitGround", INI::parseDurationUnsignedInt, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_delayFinalBlowUpFromHitGround ) },
		{ "FXFinalBlowUp", INI::parseFXList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fxFinalBlowUp ) },
		{ "OCLFinalBlowUp", INI::parseObjectCreationList, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_oclFinalBlowUp ) },

		{ "DeathLoopSound", INI::parseAudioEventRTS, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_deathLoopSound ) },

// @todo srj -- RollRate and RollRateDelta and PitchRate should use parseAngularVelocityReal
		{ "RollRate",	INI::parseReal, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_rollRate ) },
		{ "RollRateDelta", INI::parsePercentToReal, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_rollRateDelta ) },
		{ "PitchRate", INI::parseReal, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_pitchRate ) },
		{ "FallHowFast", INI::parsePercentToReal, nullptr, offsetof( JetSlowDeathBehaviorModuleData, m_fallHowFast ) },

		{ nullptr, nullptr, nullptr, 0 }

	};

  p.add( dataFieldParse );

}

///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
JetSlowDeathBehavior::JetSlowDeathBehavior( Thing *thing, const ModuleData *moduleData )
										: SlowDeathBehavior( thing, moduleData )
{

	m_timerDeathFrame = 0;
	m_timerOnGroundFrame = 0;
	m_rollRate = 0.0f;

	m_gxSlide = GXPlaneSkid::Slide();
	m_gxSkidFrom.zero();
	m_gxSkidNormal.zero();
	m_gxSkidHeading = 0.0f;
	m_gxSkidYaw = 0.0f;
	m_gxSkidMarked = 0.0f;

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
JetSlowDeathBehavior::~JetSlowDeathBehavior()
{

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
void JetSlowDeathBehavior::onDie( const DamageInfo *damageInfo )
{
	Object *us = getObject();

	// if the jet is on the ground we do just our ground fx death
	if( us->isSignificantlyAboveTerrain() == FALSE || us->getStatusBits().test( OBJECT_STATUS_DECK_HEIGHT_OFFSET ) )
	{
		const JetSlowDeathBehaviorModuleData *modData = getJetSlowDeathBehaviorModuleData();

		// execute fx
		FXList::doFXObj( modData->m_fxOnGroundDeath, us );

		// execute ocl
		ObjectCreationList::create( modData->m_oclOnGroundDeath, us, nullptr );

		// destroy object
		TheGameLogic->destroyObject( us );

	}
	else
	{

		// extend base class for slow death and begin the slow death behavior
		SlowDeathBehavior::onDie( damageInfo );

	}

	getObject()->clearStatus( MAKE_OBJECT_STATUS_MASK( OBJECT_STATUS_DECK_HEIGHT_OFFSET ) );

}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
void JetSlowDeathBehavior::beginSlowDeath( const DamageInfo *damageInfo )
{

	// extend functionality
	SlowDeathBehavior::beginSlowDeath( damageInfo );

	// get our info
	Object *us = getObject();
	const JetSlowDeathBehaviorModuleData *modData = getJetSlowDeathBehaviorModuleData();

	// record the frame we died on
	m_timerDeathFrame = TheGameLogic->getFrame();

	// do some effects
	FXList::doFXObj( modData->m_fxInitialDeath, us );
	ObjectCreationList::create( modData->m_oclInitialDeath, us, nullptr );

	// start audio loop playing
	m_deathLoopSound = modData->m_deathLoopSound;
	if( m_deathLoopSound.getEventName().isEmpty() == FALSE )
	{

		m_deathLoopSound.setObjectID( us->getID() );
		m_deathLoopSound.setPlayingHandle( TheAudio->addAudioEvent( &m_deathLoopSound ) );

	}

	// initialize our roll rate to that defined as the initial value in the module data
	m_rollRate = modData->m_rollRate;

	// set the locomotor so that the plane starts falling
	Locomotor *locomotor = us->getAIUpdateInterface()->getCurLocomotor();
	locomotor->setMaxLift( -TheGlobalData->m_gravity * (1.0f - modData->m_fallHowFast) );

	// do not allow the jet to turn anymore
	locomotor->setMaxTurnRate( 0.0f );

}

// ------------------------------------------------------------------------------------------------
// GeneralsX: skidding planes. The rules are in GXPlaneSkid.h; here is what they need of the engine.
// ------------------------------------------------------------------------------------------------
static Bool gxSkidOn()
{
	static const Bool s_on = gxLooksSetting( "PlaneSkid", 1 ) != 0;
	return s_on && !TheGameLogic->isInMultiplayerGame();
}

static Bool gxSkidBlocked( const Coord3D &spot )
{
	const PathfindCell *cell = TheAI->pathfinder()->getCell( LAYER_GROUND, &spot );
	if( cell == nullptr || TheTerrainLogic->isUnderwater( spot.x, spot.y ) )
		return TRUE;		// off the map, or water
	const PathfindCell::CellType type = cell->getType();
	return type == PathfindCell::CELL_OBSTACLE || type == PathfindCell::CELL_CLIFF || type == PathfindCell::CELL_WATER;
}

static void gxSkidEffect( const char *name, const Object *plane, UnsignedInt frames, Real amount )
{
	const ParticleSystemTemplate *tmplate = TheParticleSystemManager->findTemplate( name );
	ParticleSystem *sys = tmplate ? TheParticleSystemManager->createParticleSystem( tmplate ) : nullptr;
	if( sys == nullptr )
		return;
	sys->attachToObject( plane );
	sys->setSystemLifetime( frames );
	sys->setBurstCountMultiplier( amount );
}

// ------------------------------------------------------------------------------------------------
Bool JetSlowDeathBehavior::gxStartSkid()
{
	Object *us = getObject();
	PhysicsBehavior *physics = us->getPhysics();

	// a flying bomb has no time on the ground: it goes off where it hits
	if( !gxSkidOn() || physics == nullptr || getJetSlowDeathBehaviorModuleData()->m_delayFinalBlowUpFromHitGround == 0
			|| us->isKindOf( KINDOF_PROJECTILE ) || us->getLayer() != LAYER_GROUND )
		return FALSE;

	const Coord3D velocity = *physics->getVelocity();
	const Real speed = sqrtf( sqr( velocity.x ) + sqr( velocity.y ) ) * LOGICFRAMES_PER_SECOND;
	const Matrix3D *mtx = us->getTransformMatrix();
	const Vector3 nose = mtx->Get_X_Vector(), side = mtx->Get_Y_Vector(), top = mtx->Get_Z_Vector();
	const Real pitch = -asinf( clamp( -1.0f, nose.Z, 1.0f ) );
	const GXPlaneSkid::Slide slide = GXPlaneSkid::plan( speed, WWMath::Atan2( side.Z, top.Z ), pitch, us->getID() );

	m_gxSkidFrom = *us->getPosition();
	if( slide.seconds <= 0.0f || gxSkidBlocked( m_gxSkidFrom ) )
		return FALSE;

	m_gxSlide = slide;
	m_gxSkidHeading = WWMath::Atan2( velocity.y, velocity.x );
	m_gxSkidYaw = WWMath::Atan2( nose.Y, nose.X );
	m_gxSkidNormal.set( 0.0f, 0.0f, 1.0f );
	m_gxSkidMarked = 0.0f;

	// from here on this module moves it, not the physics
	us->setDisabled( DISABLED_HELD );
	physics->resetDynamicPhysics();		// the wreck takes over the speed of the plane: it has none when it stops

	const UnsignedInt frames = REAL_TO_UNSIGNEDINT( slide.seconds * LOGICFRAMES_PER_SECOND );
	gxSkidEffect( "TrackDebrisDirtLeft", us, frames, 4.0f );
	gxSkidEffect( "SparksMedium", us, frames * 2 / 3, 1.0f );

	gxLooksLog( "plane skid: %s comes down at %.0f a second, slides %.0f in %.1f s", us->getTemplate()->getName().str(), speed,
							GXPlaneSkid::distance( slide, slide.seconds ), slide.seconds );
	return TRUE;
}

// ------------------------------------------------------------------------------------------------
Bool JetSlowDeathBehavior::gxSkid()
{
	const Real t = (TheGameLogic->getFrame() - m_timerOnGroundFrame) * SECONDS_PER_LOGICFRAME_REAL;
	if( t >= m_gxSlide.seconds )
		return FALSE;		// also when there is no slide

	Object *us = getObject();
	const Real way = GXPlaneSkid::distance( m_gxSlide, t );
	const Real dirX = Cos( m_gxSkidHeading ), dirY = Sin( m_gxSkidHeading );
	Coord3D pos = m_gxSkidFrom;
	pos.x += dirX * way;
	pos.y += dirY * way;

	// a building, a cliff, water or the edge of the map ends it
	Coord3D front = pos;
	front.x += dirX * us->getGeometryInfo().getMajorRadius() * 0.6f;
	front.y += dirY * us->getGeometryInfo().getMajorRadius() * 0.6f;
	if( gxSkidBlocked( front ) )
	{
		m_gxSlide.seconds = 0.0f;
		FXList::doFXObj( getJetSlowDeathBehaviorModuleData()->m_fxHitGround, us );
		return FALSE;
	}

	Coord3D normal;
	pos.z = TheTerrainLogic->getGroundHeight( pos.x, pos.y, &normal );
	const Real follow = min( 1.0f, 8.0f * SECONDS_PER_LOGICFRAME_REAL );
	m_gxSkidNormal.x += (normal.x - m_gxSkidNormal.x) * follow;
	m_gxSkidNormal.y += (normal.y - m_gxSkidNormal.y) * follow;
	m_gxSkidNormal.z += (normal.z - m_gxSkidNormal.z) * follow;
	m_gxSkidNormal.normalize();

	Matrix3D mtx;
	makeAlignToNormalMatrix( m_gxSkidYaw + GXPlaneSkid::turnAt( m_gxSlide, t ), pos, m_gxSkidNormal, mtx );
	mtx.Rotate_Y( GXPlaneSkid::pitchAt( m_gxSlide, t ) );
	mtx.Rotate_X( GXPlaneSkid::rollAt( m_gxSlide, t ) );
	us->setTransformMatrix( &mtx );

	// the burnt streak behind it
	const Real width = clamp( 5.0f, us->getGeometryInfo().getMinorRadius(), 14.0f );
	if( way >= m_gxSkidMarked )
	{
		TheGameClient->addScorch( &pos, width, SCORCH_1 );
		m_gxSkidMarked = way + width * 0.8f;
	}
	return TRUE;
}

// ------------------------------------------------------------------------------------------------
// ------------------------------------------------------------------------------------------------
UpdateSleepTime JetSlowDeathBehavior::update()
{

	// extend functionality of base class
	SlowDeathBehavior::update();

	// if the death is not activated, do nothing else
	if( isSlowDeathActivated() == FALSE )
		return UPDATE_SLEEP_NONE;

	// get object info
	Object *us = getObject();
	const JetSlowDeathBehaviorModuleData *modData = getJetSlowDeathBehaviorModuleData();

	// roll us around in the air
	PhysicsBehavior *physics = us->getPhysics();
	DEBUG_ASSERTCRASH( physics, ("JetSlowDeathBehavior::beginSlowDeath - '%s' has no physics",
															us->getTemplate()->getName().str()) );
	if( physics )
		physics->setRollRate( m_rollRate );

	// adjust the roll rate over time
	m_rollRate *= modData->m_rollRateDelta;

	// do effects for death while in the air
	if( m_timerOnGroundFrame == 0 )
	{

		PathfindLayerEnum layer = TheTerrainLogic->getLayerForDestination(us->getPosition());
		us->setLayer(layer);
		Real height;
		if (layer == LAYER_GROUND)
		{
			// (this is more efficient than getGroundHeight because the info is cached)
			height = us->getHeightAboveTerrain();
		}
		else
		{
			Real layerHeight = TheTerrainLogic->getLayerHeight( us->getPosition()->x, us->getPosition()->y, layer );
			height = us->getPosition()->z - layerHeight;
			// slop a little bit for bridges, since we tend to end up fractionally
			// above 'em, and it's easier to just slop it here
			if (height >= 0.0f && height <= 1.0f)
				height = 0.0f;
		}



		Bool hitATree = FALSE;
		// Here we want to make sure we crash if we collide with a tree on the way down
		PhysicsBehavior *phys = us->getPhysics();
		if ( m_timerOnGroundFrame == 0 && phys )
		{
			ObjectID treeID = phys->getLastCollidee();
			Object *tree = TheGameLogic->findObjectByID( treeID );
			if ( tree )
			{
				if (tree->isKindOf( KINDOF_SHRUBBERY ) )
				hitATree = TRUE;
			}
		}



		// when we've hit the ground, we're totally done
		if( height <= 0.0f || hitATree )
		{

			// stop the death looping sound at the right time
			TheAudio->removeAudioEvent( m_deathLoopSound.getPlayingHandle() );

			// do some effects
			// GeneralsX: a plane on its back had its fire below the ground, because the effect is turned as the plane is
			if( height <= 0.0f && gxSkidOn() )
			{
				Matrix3D level;
				Coord3D up;
				up.set( 0.0f, 0.0f, 1.0f );
				makeAlignToNormalMatrix( us->getOrientation(), *us->getPosition(), up, level );
				FXList::doFXPos( modData->m_fxHitGround, us->getPosition(), &level );
			}
			else
				FXList::doFXObj( modData->m_fxHitGround, us );
			ObjectCreationList::create( modData->m_oclHitGround, us, nullptr );

			// we are now on the ground
			m_timerOnGroundFrame = TheGameLogic->getFrame();

			// start us rolling on another axis too
			if( physics )
				physics->setPitchRate( modData->m_pitchRate );

			if( height <= 0.0f )
				gxStartSkid();

		}

		// timers for the secondary effect
		if( m_timerDeathFrame != 0 &&
				TheGameLogic->getFrame() - m_timerDeathFrame >= modData->m_delaySecondaryFromInitialDeath )
		{

			// do some effects
			FXList::doFXObj( modData->m_fxSecondary, us );
			ObjectCreationList::create( modData->m_oclSecondary, us, nullptr );

			// clear the death frame timer since we've already executed the event now
			m_timerDeathFrame = 0;

		}

	}
	else
	{
		// GeneralsX: a plane that slides breaks up where it stops
		if( gxSkid() )
			return UPDATE_SLEEP_NONE;

		// we are on the ground, pay attention to the final explosion timers
		if( TheGameLogic->getFrame() - m_timerOnGroundFrame >= modData->m_delayFinalBlowUpFromHitGround )
		{

			// do some effects
			FXList::doFXObj( modData->m_fxFinalBlowUp, us );
			ObjectCreationList::create( modData->m_oclFinalBlowUp, us, nullptr );

			// we're all done now
			TheGameLogic->destroyObject( us );

		}

	}

	return UPDATE_SLEEP_NONE;

}

// ------------------------------------------------------------------------------------------------
/** CRC */
// ------------------------------------------------------------------------------------------------
void JetSlowDeathBehavior::crc( Xfer *xfer )
{

	// extend base class
	SlowDeathBehavior::crc( xfer );

}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void JetSlowDeathBehavior::xfer( Xfer *xfer )
{

	// version
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	// extend base class
	SlowDeathBehavior::xfer( xfer );

	// timer death frame
	xfer->xferUnsignedInt( &m_timerDeathFrame );

	// on ground frame
	xfer->xferUnsignedInt( &m_timerOnGroundFrame );

	// roll rate
	xfer->xferReal( &m_rollRate );

}

// ------------------------------------------------------------------------------------------------
/** Load post process */
// ------------------------------------------------------------------------------------------------
void JetSlowDeathBehavior::loadPostProcess()
{

	// extend base class
	SlowDeathBehavior::loadPostProcess();

}
