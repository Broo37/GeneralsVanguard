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

// THROWAWAY TEST: attack-range rings drawn on the ground, as thin lines that follow the terrain.
//
//   SELECT    every selected object shows how far its weapons reach: a solid ring for ground targets and a dashed
//             ring for air targets when that reach differs. Own objects green / blue, anyone else's red / orange
//             (only an object the local player can see).
//   PLACE     while a building with a weapon is being placed: its rings at the mouse, and faint rings for the local
//             player's armed structures close enough to matter.
//   HOLD KEY  while Caps Lock is held: every armed structure of the local player.
//
//   OFF       SELECT and PLACE can be switched off; HOLD KEY always works. The start value comes from GXRings.ini in
//             the user-data folder (Rings = Off), and Ctrl+Caps Lock flips it until the game is closed.
//
// Reach is the weapon's range plus the owner's bounding circle, which is how the game measures an attack
// (Weapon.cpp ATTACK_RANGE_CALC_TYPE = FROM_BOUNDINGSPHERE_2D). Display only: nothing here writes game state.
// Included by W3dWaypointBuffer.cpp alone, which draws these with its own line after the waypoint lines.

#pragma once

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "Common/GlobalData.h"
#include "Common/KindOf.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/ThingTemplate.h"

#include "GameClient/Drawable.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Mouse.h"
#include "GameClient/View.h"

#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Weapon.h"
#include "GameLogic/WeaponSet.h"

#include "WW3D2/rinfo.h"
#include "WW3D2/segline.h"

namespace gxrings
{

enum
{
	MAX_RINGS = 64,							///< rings drawn in one frame
	MAX_SELECTED_EACH = 12,			///< above this many selected objects, one ring set per kind of object
	MAX_POINTS = 161,						///< points of one ring
	DASHES = 28									///< dashes of a dashed ring
};

const Real MAX_SANE_RANGE = 3000.0f;		///< longer than any map-wide weapon worth a ring
const Real LIFT = 0.6f;									///< above the ground, so the line does not sink into it

struct Reach
{
	Real ground;		///< 0 = cannot hit ground targets
	Real air;				///< 0 = cannot hit air targets
};

struct Ring
{
	Coord3D center;
	Real radius;
	Vector3 color;
	Real width;
	Bool dashed;
};

struct Frame
{
	Ring rings[MAX_RINGS];
	Int count;
};

inline void takeWeapon( Reach &reach, Int antiMask, Real range )
{
	if( range <= 0.0f || range >= MAX_SANE_RANGE )
		return;
	if( ( antiMask & WEAPON_ANTI_GROUND ) != 0 && range > reach.ground )
		reach.ground = range;
	if( ( antiMask & ( WEAPON_ANTI_AIRBORNE_VEHICLE | WEAPON_ANTI_AIRBORNE_INFANTRY ) ) != 0 && range > reach.air )
		reach.air = range;
}

inline Reach reachOf( const Object *obj )
{
	Reach reach = { 0.0f, 0.0f };
	for( Int slot = 0; slot < WEAPONSLOT_COUNT; ++slot )
	{
		const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)slot );
		if( weapon != nullptr )
			takeWeapon( reach, weapon->getAntiMask(), weapon->getAttackRange( obj ) );
	}
	const Real body = obj->getGeometryInfo().getBoundingCircleRadius();
	if( reach.ground > 0.0f )
		reach.ground += body;
	if( reach.air > 0.0f )
		reach.air += body;
	return reach;
}

inline Reach reachOf( const ThingTemplate *thing )
{
	Reach reach = { 0.0f, 0.0f };
	WeaponSetFlags plain;
	const WeaponTemplateSet *set = thing->findWeaponTemplateSet( plain );
	if( set == nullptr )
		return reach;
	const WeaponBonus noBonus;
	for( Int slot = 0; slot < WEAPONSLOT_COUNT; ++slot )
	{
		const WeaponTemplate *weapon = set->getNth( (WeaponSlotType)slot );
		if( weapon != nullptr )
			takeWeapon( reach, weapon->getAntiMask(), weapon->getAttackRange( noBonus ) );
	}
	const Real body = thing->getTemplateGeometryInfo().getBoundingCircleRadius();
	if( reach.ground > 0.0f )
		reach.ground += body;
	if( reach.air > 0.0f )
		reach.air += body;
	return reach;
}

inline void addRing( Frame &frame, const Coord3D &center, Real radius, const Vector3 &color, Real width, Bool dashed )
{
	if( frame.count >= MAX_RINGS || radius <= 1.0f )
		return;
	Ring &ring = frame.rings[frame.count++];
	ring.center = center;
	ring.radius = radius;
	ring.color = color;
	ring.width = width;
	ring.dashed = dashed;
}

/// The one or two rings of a reach: solid for ground, dashed for air when it differs (solid when air is all it has).
inline void addReach( Frame &frame, const Coord3D &center, const Reach &reach, Bool mine, Real brightness, Real width )
{
	const Vector3 ground = ( mine ? Vector3( 0.25f, 1.0f, 0.35f ) : Vector3( 1.0f, 0.2f, 0.15f ) ) * brightness;
	const Vector3 air = ( mine ? Vector3( 0.35f, 0.7f, 1.0f ) : Vector3( 1.0f, 0.6f, 0.15f ) ) * brightness;

	if( reach.ground > 0.0f )
		addRing( frame, center, reach.ground, ground, width, FALSE );
	if( reach.air > 0.0f && ( reach.ground <= 0.0f || fabs( reach.air - reach.ground ) > 2.0f ) )
		addRing( frame, center, reach.air, air, width, TRUE );
}

inline Bool isArmedStructure( const Object *obj )
{
	if( obj == nullptr || obj->isEffectivelyDead() || !obj->isKindOf( KINDOF_STRUCTURE ) )
		return FALSE;
	if( obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) || obj->testStatus( OBJECT_STATUS_SOLD ) )
		return FALSE;
	const Reach reach = reachOf( obj );
	return reach.ground > 0.0f || reach.air > 0.0f;
}

struct OwnStructures
{
	Frame *frame;
	Bool nearOnly;				///< only those whose reach comes near `nearCenter`
	Coord3D nearCenter;
	Real nearReach;
	Real brightness;
	Real width;
};

inline void addOwnStructure( Object *obj, void *userData )
{
	OwnStructures *want = (OwnStructures *)userData;
	if( !isArmedStructure( obj ) )
		return;
	const Reach reach = reachOf( obj );
	const Coord3D *pos = obj->getPosition();
	if( want->nearOnly )
	{
		const Real mine = reach.ground > reach.air ? reach.ground : reach.air;
		const Real dx = pos->x - want->nearCenter.x, dy = pos->y - want->nearCenter.y;
		const Real limit = ( mine + want->nearReach ) * 1.5f;
		if( dx * dx + dy * dy > limit * limit )
			return;
	}
	addReach( *want->frame, *pos, reach, TRUE, want->brightness, want->width );
}

/// Keys are asked of the system, because the game's own key table is not public.
#if defined(_WIN32)
inline Bool ctrlDown( void ) { return ( GetAsyncKeyState( VK_CONTROL ) & 0x8000 ) != 0; }
inline Bool capsDown( void ) { return ( GetAsyncKeyState( VK_CAPITAL ) & 0x8000 ) != 0; }
#else
inline Bool ctrlDown( void ) { return FALSE; }
inline Bool capsDown( void ) { return FALSE; }
#endif

/// Caps Lock held alone: with Ctrl it is the on/off switch instead.
inline Bool holdKeyDown( void )
{
	return capsDown() && !ctrlDown();
}

inline Bool sameWord( const char *text, const char *word )
{
	for( ; *word != 0; ++text, ++word )
	{
		char c = *text;
		if( c >= 'A' && c <= 'Z' )
			c = (char)( c - 'A' + 'a' );
		if( c != *word )
			return FALSE;
	}
	return TRUE;
}

/// "Rings = Off" (also No, False, 0) in the text of GXRings.ini. Anything else, or no such line, means on.
inline Bool ringsOnIn( const char *text )
{
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		const char *p = line;
		while( *p == ' ' || *p == '\t' )
			++p;
		if( sameWord( p, "rings" ) )
		{
			p += 5;
			while( *p == ' ' || *p == '\t' )
				++p;
			if( *p == '=' )
			{
				++p;
				while( *p == ' ' || *p == '\t' || *p == '"' )
					++p;
				return !( sameWord( p, "off" ) || sameWord( p, "no" ) || sameWord( p, "false" ) || *p == '0' );
			}
		}
		line = strchr( line, '\n' );
		if( line != nullptr )
			++line;
	}
	return TRUE;
}

/// The start value: GXRings.ini in the user-data folder. No file, or a file that cannot be read, means on.
inline Bool ringsOnAtStart( void )
{
	if( TheGlobalData == nullptr )
		return TRUE;
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXRings.ini" );
	FILE *file = fopen( path.str(), "rb" );
	if( file == nullptr )
		return TRUE;
	char text[1024];
	const size_t got = fread( text, 1, sizeof( text ) - 1, file );
	fclose( file );
	text[got] = 0;
	return ringsOnIn( text );
}

/// Whether SELECT and PLACE rings show. Ctrl+Caps Lock flips it, once per press.
inline Bool ringsOn( void )
{
	static Bool s_read = FALSE;
	static Bool s_on = TRUE;
	static Bool s_wasDown = FALSE;
	if( !s_read )
	{
		s_read = TRUE;
		s_on = ringsOnAtStart();
	}
	const Bool down = capsDown() && ctrlDown();
	if( down && !s_wasDown )
	{
		s_on = !s_on;
		if( TheInGameUI != nullptr )
			TheInGameUI->messageNoFormat( UnicodeString( s_on ? L"Range rings: ON" : L"Range rings: OFF (hold Caps Lock to see them)" ) );
	}
	s_wasDown = down;
	return s_on;
}

inline void collect( Frame &frame )
{
	frame.count = 0;
	if( TheInGameUI == nullptr || ThePlayerList == nullptr || TheTerrainLogic == nullptr )
		return;
	const Player *local = ThePlayerList->getLocalPlayer();
	if( local == nullptr )
		return;

	const Bool on = ringsOn();

	// PLACE
	const ThingTemplate *placing = on ? TheInGameUI->getPendingPlaceType() : nullptr;
	if( placing != nullptr && TheMouse != nullptr && TheTacticalView != nullptr )
	{
		const Reach reach = reachOf( placing );
		Coord3D at;
		if( ( reach.ground > 0.0f || reach.air > 0.0f ) && TheTacticalView->screenToTerrain( &TheMouse->getMouseStatus()->pos, &at ) )
		{
			addReach( frame, at, reach, TRUE, 1.0f, 2.2f );

			OwnStructures want;
			want.frame = &frame;
			want.nearOnly = TRUE;
			want.nearCenter = at;
			want.nearReach = reach.ground > reach.air ? reach.ground : reach.air;
			want.brightness = 0.4f;
			want.width = 1.3f;
			local->iterateObjects( addOwnStructure, &want );
		}
		return;
	}

	// HOLD KEY
	if( holdKeyDown() )
	{
		OwnStructures want;
		want.frame = &frame;
		want.nearOnly = FALSE;
		want.nearCenter.zero();
		want.nearReach = 0.0f;
		want.brightness = 0.8f;
		want.width = 1.5f;
		local->iterateObjects( addOwnStructure, &want );
	}

	// SELECT
	if( !on )
		return;
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	if( selected == nullptr )
		return;
	const Bool onePerKind = selected->size() > (size_t)MAX_SELECTED_EACH;
	const ThingTemplate *seen[MAX_RINGS];
	Int seenCount = 0;
	for( DrawableListCIt it = selected->begin(); it != selected->end(); ++it )
	{
		const Object *obj = ( *it ) != nullptr ? ( *it )->getObject() : nullptr;
		if( obj == nullptr || obj->isEffectivelyDead() || obj->isKindOf( KINDOF_IGNORED_IN_GUI ) )
			continue;

		const Bool mine = obj->getControllingPlayer() == local;
		if( !mine )
		{
			if( obj->getShroudedStatus( local->getPlayerIndex() ) != OBJECTSHROUD_CLEAR )
				continue;
			if( obj->testStatus( OBJECT_STATUS_STEALTHED ) && !obj->testStatus( OBJECT_STATUS_DETECTED ) )
				continue;
		}

		if( onePerKind )
		{
			Bool had = FALSE;
			for( Int i = 0; i < seenCount && !had; ++i )
				had = seen[i] == obj->getTemplate();
			if( had )
				continue;
			if( seenCount < MAX_RINGS )
				seen[seenCount++] = obj->getTemplate();
		}

		addReach( frame, *obj->getPosition(), reachOf( obj ), mine, 1.0f, 2.2f );
	}
}

inline void pointOn( const Ring &ring, Real angle, Vector3 &out )
{
	const Real x = ring.center.x + ring.radius * (Real)cos( angle );
	const Real y = ring.center.y + ring.radius * (Real)sin( angle );
	out.Set( x, y, TheTerrainLogic->getGroundHeight( x, y ) + LIFT );
}

/// Draws this frame's rings with `line`, whose shader and texture the caller has set.
inline void draw( SegmentedLineClass *line, RenderInfoClass &rinfo )
{
	static Frame s_frame;
	collect( s_frame );
	if( s_frame.count == 0 || line == nullptr )
		return;

	const Real fullTurn = 6.2831853f;
	Vector3 points[MAX_POINTS];
	for( Int r = 0; r < s_frame.count; ++r )
	{
		const Ring &ring = s_frame.rings[r];
		line->Set_Color( ring.color );
		line->Set_Width( ring.width );

		if( !ring.dashed )
		{
			Int steps = (Int)( ring.radius / 4.0f );
			if( steps < 48 )
				steps = 48;
			if( steps > MAX_POINTS - 1 )
				steps = MAX_POINTS - 1;
			for( Int i = 0; i <= steps; ++i )
				pointOn( ring, fullTurn * (Real)i / (Real)steps, points[i] );
			line->Set_Points( steps + 1, points );
			line->Render( rinfo );
		}
		else
		{
			// each dash covers the first half of its slice of the circle, bent in 3 pieces so it follows the ground
			const Real slice = fullTurn / (Real)DASHES;
			for( Int d = 0; d < DASHES; ++d )
			{
				for( Int i = 0; i <= 3; ++i )
					pointOn( ring, slice * (Real)d + slice * 0.5f * (Real)i / 3.0f, points[i] );
				line->Set_Points( 4, points );
				line->Render( rinfo );
			}
		}
	}
}

}	// namespace gxrings
