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

// GeneralsX: finds the units for the lines of GameClient/GXUnitLines.h and draws them: the builders', the aircraft's and the
// selected units'. Over the finished ground, objects and water, under smoke and blasts; what stands in front of a line leaves
// only a faint trace of it.
//
// Display only: nothing here writes game state. Included by W3DScene.cpp alone, which calls draw() before the particles.

#pragma once

#include "Common/GameUtility.h"
#include "Common/Player.h"

#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameClient/GXAimCircle.h"
#include "GameClient/GXBattlefieldLooks.h"
#include "GameClient/GXPhotoMode.h"
#include "GameClient/GXUnitLines.h"
#include "GameClient/InGameUI.h"

#include "GameLogic/AIStateMachine.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Module/DozerAIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"

#include "W3DDevice/GameClient/GXAimRings.h"	// the soft edge's picture

namespace gxlines
{

using GXUnitLines::Point;

enum
{
	LOOK_AGAIN_MS = 200,			///< the lists of builders and aircraft are made this often
	BATCH_QUADS = 4096
};

const Real LIFT = 1.5f;
const Real MARK_LIFT = 3.0f;			///< the aircraft marks are wide: more, so that no bump of the ground cuts them
const Real LOW = 12.0f;						///< an aircraft lower than this needs no line
const Real NEAR_ENOUGH = 12.0f;		///< nor does an order that is as good as done
const Real FAINT = 0.28f;					///< of a line's strength behind what hides it

struct Modes
{
	Bool builders, orders;
	Int air, airLook;
};

inline const Modes &modes( void )
{
	static Modes s_modes = { FALSE, FALSE, 0, 0 };
	static Int s_read = -1;
	static const GXForgetSwitch s_again( &s_read );
	if( s_read < 0 )
	{
		s_read = 1;
		s_modes.builders = gxLooksSetting( "BuilderLines", 1 ) != 0;
		s_modes.orders = gxLooksSetting( "OrderLines", 1 ) != 0;
		s_modes.air = GXUnitLines::airMode( gxLooksSetting( "AirLines", 1 ) );
		s_modes.airLook = GXUnitLines::airLook( gxLooksSetting( "AirLineLook", GXUnitLines::LOOK_ARROW ) );
	}
	return s_modes;
}

/// The top of what one sees at a spot: the ground, the water or a bridge.
inline Real askSurface( Real x, Real y )
{
	Real water = 0.0f, ground = 0.0f;
	Real z = TheTerrainLogic->getGroundHeight( x, y );
	if( TheTerrainLogic->isUnderwater( x, y, &water, &ground ) && water > z )
		z = water;
	if( TheTerrainLogic->getFirstBridge() != nullptr )
	{
		Coord3D at;
		at.set( x, y, z + 500.0f );
		const PathfindLayerEnum layer = TheTerrainLogic->getHighestLayerForDestination( &at );
		if( layer != LAYER_GROUND )
		{
			const Real deck = TheTerrainLogic->getLayerHeight( x, y, layer );
			if( deck > z )
				z = deck;
		}
	}
	return z;
}

inline GXUnitLines::Heights &heights( void )
{
	static GXUnitLines::Heights s_heights;
	return s_heights;
}

/// The same, from the heights kept (GXUnitLines::Heights).
inline Real surfaceAt( Real x, Real y, unsigned now )
{
	return heights().at( x, y, now, askSurface );
}

/// Where a unit is drawn in this picture.
inline Point drawnAt( const Object *obj )
{
	Coord3D at = *obj->getPosition();
	const Drawable *draw = obj->getDrawable();
	if( draw != nullptr )
	{
		const Coord3D off = draw->getInterpolationOffset();
		at.add( off );
	}
	return GXUnitLines::point( at.x, at.y, at.z );
}

inline Real sizeOf( const Object *obj )
{
	const Real r = obj->getGeometryInfo().getMajorRadius();
	return r < 4.0f ? 4.0f : r > 60.0f ? 60.0f : r;
}

/// May the player be told where this is? Not what the fog or a cloak hides.
inline Bool mayShow( const Object *obj, const Player *viewer )
{
	if( obj->getControllingPlayer() == viewer )
		return TRUE;
	const ObjectShroudStatus seen = obj->getShroudedStatus( viewer->getPlayerIndex() );
	if( seen == OBJECTSHROUD_SHROUDED || ( seen == OBJECTSHROUD_FOGGED && !obj->isKindOf( KINDOF_STRUCTURE ) ) )
		return FALSE;
	const Drawable *draw = obj->getDrawable();
	return draw != nullptr && !draw->isDrawableEffectivelyHidden();
}

// ---- the builders ---------------------------------------------------------------------------------------------------
inline void keepBuilder( Object *obj, void *list )
{
	if( obj != nullptr && obj->isKindOf( KINDOF_DOZER ) && !obj->isEffectivelyDead() )
		static_cast<std::vector<ObjectID> *>( list )->push_back( obj->getID() );
}

/// The site a builder is on its way to, or null.
inline const Object *siteAhead( Object *obj )
{
	if( obj->isEffectivelyDead() || obj->isContained() )
		return nullptr;
	AIUpdateInterface *ai = obj->getAIUpdateInterface();
	DozerAIInterface *dozer = ai != nullptr ? ai->getDozerAIInterface() : nullptr;
	if( dozer == nullptr || dozer->getCurrentTask() != DOZER_TASK_BUILD || dozer->getBuildSubTask() == DOZER_DO_BUILD_AT_DOCK )
		return nullptr;
	const Object *site = TheGameLogic->findObjectByID( dozer->getTaskTarget( DOZER_TASK_BUILD ) );
	return site != nullptr && !site->isEffectivelyDead() ? site : nullptr;
}

inline void builders( GXUnitLines::Builder &build, const Player *viewer, Real away, unsigned now, Bool lookAgain )
{
	static std::vector<ObjectID> s_builders;
	if( lookAgain )
	{
		s_builders.clear();
		viewer->iterateObjects( keepBuilder, &s_builders );
	}
	const GXUnitLines::Colour colour = GXUnitLines::clear( GXAimCircle::bright( (GXAimCircle::Colour)viewer->getPlayerColor() ) );
	std::vector<Point> way;
	Int shown = 0;
	for( size_t i = 0; i < s_builders.size() && shown < GXUnitLines::MAX_LINES; ++i )
	{
		Object *obj = TheGameLogic->findObjectByID( s_builders[i] );
		const Object *site = obj != nullptr && obj->getControllingPlayer() == viewer ? siteAhead( obj ) : nullptr;
		if( site == nullptr )
			continue;
		Point from = drawnAt( obj ), to = drawnAt( site );
		if( GXUnitLines::flatLength( from, to ) <= sizeOf( site ) )
			continue;
		from.z += 6.0f;
		to.z += 3.0f;
		way.clear();
		GXUnitLines::arch( way, from, to );
		build.dashes( way, GXUnitLines::dashStep( away ), GXUnitLines::flowAt( now ), colour );
		++shown;
	}
}

// ---- the aircraft ---------------------------------------------------------------------------------------------------
inline Bool isFlyer( const Object *obj )
{
	return obj != nullptr && ( obj->isKindOf( KINDOF_AIRCRAFT ) || obj->isAirborneTarget() ) && !obj->isKindOf( KINDOF_PROJECTILE )
			&& !obj->isEffectivelyDead() && !obj->isContained();
}

/// The plumb line of one aircraft, unless it is too low for one.
inline void plumb( GXUnitLines::Builder &build, const Object *obj, Real strength, unsigned now )
{
	const Point at = drawnAt( obj );
	const Real ground = surfaceAt( at.x, at.y, now ) + LIFT;
	if( at.z - ground < LOW )
		return;
	const Player *owner = obj->getControllingPlayer();
	const GXUnitLines::Colour colour = GXUnitLines::fade( GXUnitLines::clear( GXAimCircle::bright( owner != nullptr ? (GXAimCircle::Colour)owner->getPlayerColor() : 0u ) ), strength );
	const Point foot = GXUnitLines::point( at.x, at.y, ground );
	const Real r = sizeOf( obj ) * 0.8f;
	const auto onGround = [now]( float x, float y ) { return surfaceAt( x, y, now ) + MARK_LIFT; };
	build.aircraft( modes().airLook, at, foot, r < 12.0f ? 12.0f : r > 22.0f ? 22.0f : r, obj->getOrientation(),
			(Real)( now % 18000u ) * ( 6.2831853f / 18000.0f ), colour, onGround );
}

/// Is any of it on the screen: the aircraft, its line, its mark?
inline Bool inSight( const CameraClass &camera, const Object *obj )
{
	const Point at = drawnAt( obj );
	const Real high = at.z - TheTerrainLogic->getGroundHeight( at.x, at.y );
	return !camera.Cull_Sphere( SphereClass( Vector3( at.x, at.y, at.z - high * 0.5f ), fabsf( high ) * 0.5f + 80.0f ) );
}

inline void aircraft( GXUnitLines::Builder &build, const CameraClass &camera, const Player *viewer, Int mode, unsigned now, Bool lookAgain )
{
	static std::vector<ObjectID> s_flyers;
	if( mode == GXUnitLines::AIR_ALL )
	{
		if( lookAgain )
		{
			s_flyers.clear();
			for( Drawable *draw = TheGameClient->firstDrawable(); draw != nullptr; draw = draw->getNextDrawable() )
				if( isFlyer( draw->getObject() ) && !draw->getObject()->isKindOf( KINDOF_DRONE ) )		// not the little helpers
					s_flyers.push_back( draw->getObject()->getID() );
		}
	}
	else
	{
		s_flyers.clear();
		const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
		if( selected != nullptr )
			for( DrawableListCIt it = selected->begin(); it != selected->end(); ++it )
				if( *it != nullptr && isFlyer( ( *it )->getObject() ) )
					s_flyers.push_back( ( *it )->getObject()->getID() );
		const Drawable *under = TheGameClient->findDrawableByID( TheInGameUI->getMousedOverDrawableID() );
		if( under != nullptr && !under->isSelected() && isFlyer( under->getObject() ) )
			s_flyers.push_back( under->getObject()->getID() );
	}
	std::vector<const Object *> seen;
	for( size_t i = 0; i < s_flyers.size() && (Int)seen.size() < GXUnitLines::MAX_LINES; ++i )
	{
		const Object *obj = TheGameLogic->findObjectByID( s_flyers[i] );
		if( isFlyer( obj ) && mayShow( obj, viewer ) && inSight( camera, obj ) )
			seen.push_back( obj );
	}
	const Real strength = 0.95f * GXUnitLines::crowdAlpha( (Int)seen.size() );		// only those on the screen count
	for( size_t i = 0; i < seen.size(); ++i )
		plumb( build, seen[i], strength, now );
}

// ---- the selected units' orders -------------------------------------------------------------------------------------
struct Going
{
	GXUnitLines::Order order;
	Coord3D to;
};

/// What the unit has been told and where that is.
inline Going goingTo( Object *obj, AIUpdateInterface *ai, const Player *viewer )
{
	Going g;
	g.order = GXUnitLines::ORDER_NONE;
	g.to.zero();
	const Object *goal = nullptr;
	const Coord3D *spot = nullptr;
	switch( ai->getAIStateType() )
	{
		case AI_MOVE_TO:
		case AI_MOVE_AND_TIGHTEN:
		case AI_MOVE_AND_EVACUATE:
		case AI_MOVE_AND_EVACUATE_AND_EXIT:
		case AI_PICK_UP_CRATE:
			g.order = GXUnitLines::ORDER_MOVE;
			goal = ai->getGoalObject();
			spot = ai->getGoalPosition();
			break;
		case AI_ATTACK_MOVE_TO:
			g.order = GXUnitLines::ORDER_ATTACK_MOVE;
			spot = ai->getGoalPosition();
			break;
		case AI_ATTACK_POSITION:
			g.order = GXUnitLines::ORDER_ATTACK;
			spot = ai->getGoalPosition();
			break;
		case AI_ATTACK_OBJECT:
		case AI_FORCE_ATTACK_OBJECT:
		case AI_ATTACK_AND_FOLLOW_OBJECT:
			g.order = GXUnitLines::ORDER_ATTACK;
			goal = ai->getGoalObject();
			if( goal == nullptr )
				goal = ai->getCurrentVictim();
			break;
		case AI_ENTER:
		case AI_DOCK:
		case AI_GET_REPAIRED:
			g.order = GXUnitLines::ORDER_ENTER;
			goal = ai->getGoalObject();
			break;
		case AI_GUARD:
			g.order = GXUnitLines::ORDER_GUARD;
			if( ai->getGuardTargetType() == GUARDTARGET_LOCATION )
				spot = ai->getGuardLocation();
			else if( ai->getGuardTargetType() == GUARDTARGET_OBJECT )
				goal = TheGameLogic->findObjectByID( ai->getGuardObject() );
			break;
		default:
			return g;
	}
	if( goal != nullptr )
	{
		if( goal == obj || !mayShow( goal, viewer ) )
			g.order = GXUnitLines::ORDER_NONE;
		else
		{
			const Point at = drawnAt( goal );
			g.to.set( at.x, at.y, at.z );
		}
	}
	else if( spot != nullptr )
		g.to = *spot;
	else
		g.order = GXUnitLines::ORDER_NONE;
	return g;
}

inline void orders( GXUnitLines::Builder &build, const Player *viewer, Real away, unsigned now, Bool builderLines )
{
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	if( selected == nullptr || selected->empty() || TheInGameUI->isInWaypointMode() )		// that key shows the ways itself
		return;
	const Real strength = 0.9f * GXUnitLines::crowdAlpha( (Int)selected->size() );
	const Real step = GXUnitLines::dashStep( away ), flow = GXUnitLines::flowAt( now );
	const auto ground = [now]( float x, float y ) { return surfaceAt( x, y, now ); };
	GXUnitLines::Drawn drawn( (Int)selected->size() );
	std::vector<Point> way;
	Int shown = 0;
	for( DrawableListCIt it = selected->begin(); it != selected->end() && shown < GXUnitLines::MAX_LINES; ++it )
	{
		Object *obj = *it != nullptr ? ( *it )->getObject() : nullptr;
		if( obj == nullptr || obj->getControllingPlayer() != viewer || obj->isEffectivelyDead() || obj->isContained()
				|| obj->isKindOf( KINDOF_IGNORED_IN_GUI ) || obj->isKindOf( KINDOF_STRUCTURE ) )
			continue;
		AIUpdateInterface *ai = obj->getAIUpdateInterface();
		if( ai == nullptr || ai->gxOnPatrol() || ( builderLines && siteAhead( obj ) != nullptr ) )		// those have their own
			continue;

		GXUnitLines::Order order = GXUnitLines::ORDER_NONE;
		std::vector<Coord3D> stops;
		if( ai->getAIStateType() == AI_FOLLOW_PATH )
		{
			const Int size = ai->friend_getWaypointGoalPathSize();
			for( Int i = ai->friend_getCurrentGoalPathIndex(); i >= 0 && i < size; ++i )
			{
				const Coord3D *stop = ai->friend_getGoalPathPosition( i );
				if( stop != nullptr )
					stops.push_back( *stop );
			}
			order = GXUnitLines::ORDER_MOVE;
		}
		else
		{
			const Going g = goingTo( obj, ai, viewer );
			order = g.order;
			stops.push_back( g.to );
		}
		if( order == GXUnitLines::ORDER_NONE || stops.empty() )
			continue;

		Point from = drawnAt( obj );
		const Point first = GXUnitLines::point( stops[0].x, stops[0].y, stops[0].z );
		const Real gone = GXUnitLines::flatLength( from, first ), edge = sizeOf( obj );
		if( stops.size() == 1 && gone < edge + NEAR_ENOUGH )
			continue;
		if( !drawn.isNew( order, from, GXUnitLines::point( stops.back().x, stops.back().y, stops.back().z ) ) )
			continue;
		if( gone > edge )
			from = GXUnitLines::mix( from, first, edge / gone );			// from the unit's edge, not its middle
		way.clear();
		for( size_t i = 0; i < stops.size(); ++i )
		{
			const Point to = GXUnitLines::point( stops[i].x, stops[i].y, stops[i].z );
			GXUnitLines::lay( way, from, to, LIFT, i == 0, ground );
			from = to;
		}
		const GXUnitLines::Colour colour = GXUnitLines::fade( GXUnitLines::orderColour( order ), strength );
		build.dashes( way, step, flow, colour );
		build.ring( way.back(), 4.0f, colour );
		++shown;
	}
}

// ---- drawing --------------------------------------------------------------------------------------------------------
inline void drawBatch( const GXUnitLines::Vert *verts, Int quads, Real strength )
{
	DynamicVBAccessClass vbAccess( BUFFER_TYPE_DYNAMIC_DX8, DX8_FVF_XYZNDUV2, (unsigned short)( quads * 4 ) );
	DynamicIBAccessClass ibAccess( BUFFER_TYPE_DYNAMIC_DX8, (unsigned short)( quads * 6 ) );
	{
		DynamicVBAccessClass::WriteLockClass vbLock( &vbAccess );
		DynamicIBAccessClass::WriteLockClass ibLock( &ibAccess );
		VertexFormatXYZNDUV2 *vb = vbLock.Get_Formatted_Vertex_Array();
		unsigned short *ib = ibLock.Get_Index_Array();
		if( vb == nullptr || ib == nullptr )
			return;
		for( Int i = 0; i < quads * 4; ++i, ++vb )
		{
			const GXUnitLines::Vert &v = verts[i];
			vb->x = v.x;
			vb->y = v.y;
			vb->z = v.z;
			vb->nx = 0.0f;
			vb->ny = 0.0f;
			vb->nz = 1.0f;
			vb->diffuse = GXUnitLines::fade( v.colour, strength );
			vb->u1 = v.across;
			vb->v1 = 0.5f;
			vb->u2 = 0.0f;
			vb->v2 = 0.0f;
		}
		for( Int q = 0; q < quads; ++q )
		{
			const Int first = q * 4;
			*ib++ = (unsigned short)first;
			*ib++ = (unsigned short)( first + 1 );
			*ib++ = (unsigned short)( first + 2 );
			*ib++ = (unsigned short)first;
			*ib++ = (unsigned short)( first + 2 );
			*ib++ = (unsigned short)( first + 3 );
		}
	}
	DX8Wrapper::Set_Index_Buffer( ibAccess, 0 );
	DX8Wrapper::Set_Vertex_Buffer( vbAccess );
	DX8Wrapper::Draw_Triangles( 0, (unsigned short)( quads * 2 ), 0, (unsigned short)( quads * 4 ) );
}

inline void drawAll( const GXUnitLines::Verts &verts, Bool throughAll, Real strength )
{
	// see-through by the picture and the colour
	DX8Wrapper::Set_Shader( ShaderClass( SHADE_CNST( throughAll ? ShaderClass::PASS_ALWAYS : ShaderClass::PASS_LEQUAL,
			ShaderClass::DEPTH_WRITE_DISABLE, ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA,
			ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA, ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE,
			ShaderClass::SECONDARY_GRADIENT_DISABLE, ShaderClass::TEXTURING_ENABLE, ShaderClass::ALPHATEST_DISABLE,
			ShaderClass::CULL_MODE_DISABLE, ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE ) ) );
	DX8Wrapper::Apply_Render_State_Changes();
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXCOORDINDEX, 0 );
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );
	const Int total = (Int)( verts.size() / 4 );
	for( Int first = 0; first < total; first += BATCH_QUADS )
		drawBatch( &verts[(size_t)first * 4], total - first < BATCH_QUADS ? total - first : (Int)BATCH_QUADS, strength );
}

inline void draw( RenderInfoClass &rinfo )
{
	if( ShaderClass::Is_Backface_Culling_Inverted() )		// not the water's mirrored pass
		return;
	const Modes &on = modes();
	if( !on.builders && !on.orders && on.air == GXUnitLines::AIR_OFF )
		return;
	if( TheInGameUI == nullptr || TheGameLogic == nullptr || TheTerrainLogic == nullptr || TheGameClient == nullptr || !TheGameLogic->isInGame() || TheGameLogic->isInShellGame() )
		return;
	if( gxPhotoOn() || gxEyesOn() || !TheGameLogic->getDrawIconUI() )		// a clean picture, a unit's eyes, or a script says so
		return;
	const Player *viewer = rts::getObservedOrLocalPlayer();
	if( viewer == nullptr )
		return;

	const unsigned now = timeGetTime();
	static unsigned s_looked = 0;
	static const Player *s_viewer = nullptr;
	const Bool lookAgain = viewer != s_viewer || now - s_looked >= (unsigned)LOOK_AGAIN_MS;
	if( lookAgain )
	{
		s_looked = now;
		s_viewer = viewer;
	}

	// a new match or a load has another map
	static UnsignedInt s_frame = 0;
	if( TheGameLogic->getFrame() < s_frame )
		heights().forget();
	s_frame = TheGameLogic->getFrame();
	Region3D map;
	TheTerrainLogic->getExtent( &map );
	heights().size( map.hi.x, map.hi.y );

	const Vector3 eye = rinfo.Camera.Get_Position();
	const Real away = eye.Z - TheTerrainLogic->getGroundHeight( eye.X, eye.Y );		// the zoom: one dash length for the whole picture
	static GXUnitLines::Verts s_verts;
	s_verts.clear();
	GXUnitLines::Builder build( s_verts, GXUnitLines::point( eye.X, eye.Y, eye.Z ) );
	if( on.orders )
		orders( build, viewer, away, now, on.builders );
	if( on.builders )
		builders( build, viewer, away, now, lookAgain );
	if( on.air != GXUnitLines::AIR_OFF )
		aircraft( build, rinfo.Camera, viewer, on.air, now, lookAgain );
	if( s_verts.empty() )
		return;

	TextureClass *picture = gxaim::edgePicture();
	if( picture == nullptr )
		return;
	VertexMaterialClass *material = VertexMaterialClass::Get_Preset( VertexMaterialClass::PRELIT_DIFFUSE );
	DX8Wrapper::Set_Material( material );
	REF_PTR_RELEASE( material );
	DX8Wrapper::Set_Texture( 0, picture );
	DX8Wrapper::Set_Texture( 1, nullptr );
	DX8Wrapper::Set_Transform( D3DTS_WORLD, Matrix3D( true ) );
	drawAll( s_verts, TRUE, FAINT );
	drawAll( s_verts, FALSE, 1.0f );
	DX8Wrapper::Set_Texture( 0, nullptr );
}

}	// namespace gxlines
