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

// Attack-range rings drawn on the ground, as thin lines that follow the terrain.
//
//   SELECT    every selected object shows how far it reaches: a solid ring for ground targets and a dashed ring for
//             air targets when that reach differs. Own objects green / blue, anyone else's red / orange (only an
//             object the local player can see).
//   PLACE     while a building that can shoot is being placed: its rings at the mouse, and faint rings for the local
//             player's armed structures close enough to matter.
//   HOLD KEY  while Caps Lock is held: every armed structure of the local player.
//
//   STRIKES   where an enemy power was just fired at: a red ring (GameClient/GXStrikeWarn.h).
//
//   OFF       SELECT and PLACE can be switched off; HOLD KEY always works. The start value comes from GXRings.ini in
//             the user-data folder (Rings = Off), and Ctrl+Caps Lock flips it until the game is closed.
//
//   LOOKS     the local player's own rings can wear their side's look: GXRings.ini "Look = Lite", "Look = Radar" or
//             any other look's name. A look is pictures laid along the ring, at a few places on it, or over the whole
//             area inside it (a fill); which pictures, and where, is the user's GXRingLooks.txt (GameClient/GXRingMath.h tells
//             its lines). No such file, a name no line of it carries, or no picture: the classic ring. Strike rings
//             and other players' rings are always the classic.
//
//   MOVING    a ring of something selected, and the ring at the mouse while placing, is a moving ring: its layers spin
//             and breathe as their lines say, and it has its filled area and its "live" layers. The rings of a crowd
//             (HOLD KEY, the faint neighbours while placing) stand still and leave those out. A filled area is a
//             sheet of triangles that follows the ground; no more than MAX_FILLS of them are drawn in one frame.
//             Filled areas hide the ground when there are many: while more than GXRingMath::MAX_FILLED_THINGS
//             things have moving rings, none of them has its filled area (the Radar's beam is one); the lines,
//             the marks, the motion and the running light stay.
//
// Reach is the weapon's range plus the shooter's bounding circle, which is how the game measures an attack
// (Weapon.cpp ATTACK_RANGE_CALC_TYPE = FROM_BOUNDINGSPHERE_2D). A thing also reaches as far as those who shoot from
// it: passengers allowed to fire (a bunker, a garrisoned building, a troop carrier with fire ports) and the soldiers
// it spawns (a Stinger Site). The sums are in GameClient/GXRingMath.h.
//
// Display only: nothing here writes game state. Included by W3dWaypointBuffer.cpp alone, which draws these with its
// own line after the waypoint lines (the filled areas are drawn here, without the line) and calls shutdown() when it
// goes.

#pragma once

#include <stdio.h>
#include <string.h>

#include "Common/GlobalData.h"
#include "Common/KindOf.h"
#include "Common/FileSystem.h"
#include "Common/Player.h"
#include "Common/PlayerList.h"
#include "Common/PlayerTemplate.h"
#include "Common/ThingFactory.h"
#include "Common/ThingTemplate.h"

#include "GameClient/Drawable.h"
#include "GameClient/GXRecorder.h"
#include "GameClient/GXRingMath.h"
#include "GameClient/GXStrikeWarn.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Mouse.h"
#include "GameClient/View.h"

#include "GameLogic/Module/ContainModule.h"
#include "GameLogic/Module/SpawnBehavior.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"
#include "GameLogic/Weapon.h"
#include "GameLogic/WeaponSet.h"

#include "WW3D2/assetmgr.h"
#include "WW3D2/dx8fvf.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/rinfo.h"
#include "WW3D2/segline.h"
#include "WW3D2/shader.h"
#include "WW3D2/surfaceclass.h"
#include "WW3D2/texture.h"
#include "WW3D2/vertmaterial.h"
#include "WW3D2/ww3d.h"

namespace gxrings
{

using GXRingMath::Reach;

enum
{
	MAX_RINGS = 128,						///< rings drawn in one frame
	MAX_FILLS = 16,							///< filled areas drawn in one frame; a ring's fill beyond that is left out
	MAX_SELECTED_EACH = 12,			///< above this many selected objects, one ring set per kind of object
	MAX_DEPTH = 2,							///< soldiers in a bunker on a tank: how deep "who shoots from it" is followed
	DASH_PICTURE_WIDTH = 8,
	DASH_PICTURE_HEIGHT = 16
};

const Real LIFT = 0.6f;				///< above the ground, so the line does not sink into it

struct Ring
{
	Coord3D center;
	Real radius;
	Vector3 color;
	Real width;
	Bool dashed;
	Bool air;										///< the air ring of a reach; else the ground ring
	const char *look;						///< the look's name, kept by the settings or a fixed word; "classic": the plain line or dashes above
	Bool moving;								///< spins, breathes, has its live layers and (with few things moving) its fill; else it stands still
	Real brightness;
};

struct Frame
{
	Ring rings[MAX_RINGS];
	Int count;
	Int movingThings;						///< things with moving rings in a look of the player's own; many of them: no filled areas
};

inline void takeWeapon( Reach &reach, Int antiMask, Real range )
{
	GXRingMath::take( reach,
		( antiMask & WEAPON_ANTI_GROUND ) != 0,
		( antiMask & ( WEAPON_ANTI_AIRBORNE_VEHICLE | WEAPON_ANTI_AIRBORNE_INFANTRY ) ) != 0,
		range );
}

/// What the plain template of a thing reaches with its own weapons, body included.
inline Reach ownReachOf( const ThingTemplate *thing )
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
	return GXRingMath::grown( reach, thing->getTemplateGeometryInfo().getBoundingCircleRadius() );
}

/// A thing not built yet: its own weapons, and the soldiers it will spawn (a Stinger Site), who stand on it.
inline Reach reachOf( const ThingTemplate *thing )
{
	Reach reach = ownReachOf( thing );
	if( TheThingFactory == nullptr )
		return reach;
	const ModuleInfo &modules = thing->getBehaviorModuleInfo();
	for( Int i = 0; i < modules.getCount(); ++i )
	{
		if( modules.getNthName( i ).compare( "SpawnBehavior" ) != 0 )
			continue;
		const SpawnBehaviorModuleData *spawn = (const SpawnBehaviorModuleData *)modules.getNthData( i );
		if( spawn == nullptr || spawn->m_spawnNumberData <= 0 )
			continue;
		for( size_t n = 0; n < spawn->m_spawnTemplateNameData.size(); ++n )
		{
			const ThingTemplate *soldier = TheThingFactory->findTemplate( spawn->m_spawnTemplateNameData[n], FALSE );
			if( soldier != nullptr && soldier != thing )
				GXRingMath::merge( reach, GXRingMath::grown( ownReachOf( soldier ), thing->getTemplateGeometryInfo().getBoundingCircleRadius() ) );
		}
	}
	return reach;
}

/// A thing in the game: its own weapons as they are now (upgrades and bonuses included), and those who shoot from it.
inline Reach reachOf( const Object *obj, Int depth = 0 )
{
	Reach reach = { 0.0f, 0.0f };
	for( Int slot = 0; slot < WEAPONSLOT_COUNT; ++slot )
	{
		const Weapon *weapon = obj->getWeaponInWeaponSlot( (WeaponSlotType)slot );
		if( weapon != nullptr )
			takeWeapon( reach, weapon->getAntiMask(), weapon->getAttackRange( obj ) );
	}
	const Real body = obj->getGeometryInfo().getBoundingCircleRadius();
	reach = GXRingMath::grown( reach, body );
	if( depth >= MAX_DEPTH )
		return reach;

	// Passengers who may fire. In a garrisoned building they shoot from its windows, so the building's size is added;
	// in a bunker or a carrier they count as standing at its middle.
	const ContainModuleInterface *contain = obj->getContain();
	const ContainedItemsList *riders = contain != nullptr && contain->getContainCount() > 0 ? contain->getContainedItemsList() : nullptr;
	if( riders != nullptr )
	{
		const Real carry = contain->isGarrisonable() ? body : 0.0f;
		for( ContainedItemsList::const_iterator it = riders->begin(); it != riders->end(); ++it )
		{
			const Object *rider = *it;
			if( rider == nullptr || rider == obj || rider->isEffectivelyDead() )
				continue;
			if( !contain->isPassengerAllowedToFire( rider->getID() ) )
				continue;
			GXRingMath::merge( reach, GXRingMath::grown( reachOf( rider, depth + 1 ), carry ) );
			GXRecorder::note( contain->isGarrisonable() ? "ring.garrison" : "ring.passenger", "%s holds %s, reach ground %.0f air %.0f",
					obj->getTemplate()->getName().str(), rider->getTemplate()->getName().str(), reach.ground, reach.air );
		}
	}

	// The soldiers a structure spawns, who stand on it: one of them speaks for all.
	if( obj->isKindOf( KINDOF_STRUCTURE ) )
	{
		SpawnBehaviorInterface *spawn = obj->getSpawnBehaviorInterface();
		Object *soldier = spawn != nullptr && spawn->getSlaveCount() > 0 ? spawn->getClosestSlave( obj->getPosition() ) : nullptr;
		if( soldier != nullptr && soldier != obj && !soldier->isEffectivelyDead() )
		{
			GXRingMath::merge( reach, GXRingMath::grown( reachOf( soldier, depth + 1 ), body ) );
			GXRecorder::note( "ring.spawn", "%s has %s, reach ground %.0f air %.0f", obj->getTemplate()->getName().str(),
					soldier->getTemplate()->getName().str(), reach.ground, reach.air );
		}
	}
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
	ring.air = FALSE;
	ring.look = "classic";
	ring.moving = FALSE;
	ring.brightness = 1.0f;
}

inline const GXRingMath::Settings &settings( void );

/// The local player's side, for its own ring look. Asked every time: the game keeps its player objects from one
/// match to the next and only gives them another side.
inline Int localSide( const Player *local )
{
	const PlayerTemplate *pt = local != nullptr ? local->getPlayerTemplate() : nullptr;
	if( pt == nullptr )
		return GXRingMath::SIDE_NONE;
	return GXRingMath::sideOf( pt->getBaseSide().isNotEmpty() ? pt->getBaseSide().str() : pt->getSide().str() );
}

/// The one or two rings of a reach: solid for ground, dashed for air. `moving`: the ring of something selected or
/// being placed, which may spin and breathe; the rings of a crowd are not.
inline void addReach( Frame &frame, const Coord3D &center, const Reach &reach, Bool mine, Real brightness, Real width, Bool moving )
{
	const Vector3 ground = ( mine ? Vector3( 0.25f, 1.0f, 0.35f ) : Vector3( 1.0f, 0.2f, 0.15f ) ) * brightness;
	const Vector3 air = ( mine ? Vector3( 0.35f, 0.7f, 1.0f ) : Vector3( 1.0f, 0.6f, 0.15f ) ) * brightness;

	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	// the name is the settings' own or a fixed word: it outlives the frame's rings
	const char *look = GXRingMath::lookFor( settings().look, mine, mine ? localSide( local ) : GXRingMath::SIDE_NONE, brightness < 1.0f );

	const GXRingMath::RingPair pair = GXRingMath::rings( reach );
	const Int first = frame.count;
	if( pair.ground )
		addRing( frame, center, reach.ground, ground, width, FALSE );
	const Int second = frame.count;
	if( pair.air )
		addRing( frame, center, reach.air, air, width, pair.ground );		// air alone is drawn solid
	for( Int r = first; r < frame.count; ++r )
	{
		frame.rings[r].air = pair.air && r >= second;
		frame.rings[r].look = look;
		frame.rings[r].moving = moving;
		frame.rings[r].brightness = brightness;
	}
	// one thing, whether it has a ground ring, an air ring or both
	if( moving && mine && frame.count > first && !GXRingMath::isClassic( look ) )
		++frame.movingThings;
}

inline Bool isLiveStructure( const Object *obj )
{
	if( obj == nullptr || obj->isEffectivelyDead() || !obj->isKindOf( KINDOF_STRUCTURE ) )
		return FALSE;
	return !obj->testStatus( OBJECT_STATUS_UNDER_CONSTRUCTION ) && !obj->testStatus( OBJECT_STATUS_SOLD );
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
	if( !isLiveStructure( obj ) )
		return;
	const Reach reach = reachOf( obj );
	if( !GXRingMath::armed( reach ) )
		return;
	const Coord3D *pos = obj->getPosition();
	if( want->nearOnly && !GXRingMath::nearEnough( pos->x - want->nearCenter.x, pos->y - want->nearCenter.y, GXRingMath::longest( reach ), want->nearReach ) )
		return;
	addReach( *want->frame, *pos, reach, TRUE, want->brightness, want->width, FALSE );		// a crowd stands still
}

/// Keys are asked of the system, because the game's own key table is not public.
#if defined(_WIN32)
extern int XX_ringKeys;		// PROBE, never merge: the step player's keys
inline Bool ctrlDown( void ) { return ( GetAsyncKeyState( VK_CONTROL ) & 0x8000 ) != 0 || ( XX_ringKeys & 2 ) != 0; }
inline Bool capsDown( void ) { return ( GetAsyncKeyState( VK_CAPITAL ) & 0x8000 ) != 0 || ( XX_ringKeys & 1 ) != 0; }
#else
inline Bool ctrlDown( void ) { return FALSE; }
inline Bool capsDown( void ) { return FALSE; }
#endif

/// Caps Lock held alone: with Ctrl it is the on/off switch instead.
inline Bool holdKeyDown( void )
{
	return capsDown() && !ctrlDown();
}

/// GXRings.ini in the user-data folder, read once. No file, or a file that cannot be read, means the usual.
inline const GXRingMath::Settings &settings( void )
{
	static Bool s_read = FALSE;
	static GXRingMath::Settings s_settings = { true, false, "classic" };
	if( s_read || TheGlobalData == nullptr )
		return s_settings;
	s_read = TRUE;
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXRings.ini" );
	FILE *file = fopen( path.str(), "rb" );
	if( file == nullptr )
		return s_settings;
	char text[1024];
	const size_t got = fread( text, 1, sizeof( text ) - 1, file );
	fclose( file );
	text[got] = 0;
	s_settings = GXRingMath::settingsIn( text );
	return s_settings;
}

/// Whether SELECT and PLACE rings show. Ctrl+Caps Lock flips it, once per press.
inline Bool ringsOn( void )
{
	static Bool s_started = FALSE;
	static GXRingMath::Toggle s_toggle = { true, false };
	if( !s_started )
	{
		s_started = TRUE;
		s_toggle.on = settings().on;
	}
	if( GXRingMath::press( s_toggle, capsDown() && ctrlDown() ) && TheInGameUI != nullptr )
		TheInGameUI->messageNoFormat( UnicodeString( s_toggle.on ? L"Range rings: ON" : L"Range rings: OFF (hold Caps Lock to see them)" ) );
	return s_toggle.on;
}

inline void collect( Frame &frame )
{
	frame.count = 0;
	frame.movingThings = 0;
	if( TheInGameUI == nullptr || ThePlayerList == nullptr || TheTerrainLogic == nullptr )
		return;
	const Player *local = ThePlayerList->getLocalPlayer();
	if( local == nullptr )
		return;

	// STRIKES: where an enemy power was just fired at (GameClient/GXStrikeWarn.h). A red ring that beats, and a dashed
	// one inside it. Shown whatever the rings switch says: this is a warning, with a switch of its own.
	const GXStrikeWarn::State &strikes = GXStrikeWarn::state();
	const UnsignedInt now = TheGameLogic != nullptr ? TheGameLogic->getFrame() : 0;
	for( Int s = 0; s < strikes.strikeCount; ++s )
	{
		const GXStrikeWarn::Strike &strike = strikes.strikes[s];
		if( strike.until <= now )
			continue;
		Coord3D at;
		at.x = strike.x;
		at.y = strike.y;
		at.z = 0.0f;
		const Real beat = 0.75f + 0.25f * (Real)sin( (Real)( now - strike.from ) * 0.2f );
		addRing( frame, at, strike.radius, Vector3( 1.0f, 0.12f, 0.08f ) * beat, 3.4f, FALSE );
		addRing( frame, at, strike.radius * 0.55f, Vector3( 1.0f, 0.45f, 0.1f ) * beat, 2.0f, TRUE );
		GXRecorder::note( "ring.strike", "%s r=%.0f", strike.name, strike.radius );
	}

	const Bool on = ringsOn();

	// PLACE
	const ThingTemplate *placing = on ? TheInGameUI->getPendingPlaceType() : nullptr;
	if( placing != nullptr && TheMouse != nullptr && TheTacticalView != nullptr )
	{
		const Reach reach = reachOf( placing );
		Coord3D at;
		if( GXRingMath::armed( reach ) && TheTacticalView->screenToTerrain( &TheMouse->getMouseStatus()->pos, &at ) )
		{
			addReach( frame, at, reach, TRUE, 1.0f, 2.2f, TRUE );

			OwnStructures want;
			want.frame = &frame;
			want.nearOnly = TRUE;
			want.nearCenter = at;
			want.nearReach = GXRingMath::longest( reach );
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
	GXRingMath::Kinds kinds;
	kinds.count = 0;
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

		if( onePerKind && !GXRingMath::firstOfKind( kinds, obj->getTemplate() ) )
			continue;

		addReach( frame, *obj->getPosition(), reachOf( obj ), mine, 1.0f, 2.2f, TRUE );
	}
}

/// The dash picture: lit for the first half of its height, dark for the rest, soft at the sides like the line's own
/// picture. The line is drawn additive, so the dark half shows nothing. Made once; null when it cannot be made.
// PROBE, never merge: where the first ring frame's time goes
struct ProbeClock
{
	std::chrono::steady_clock::time_point from;
	ProbeClock() : from( std::chrono::steady_clock::now() ) {}
	double ms( void ) const { return (double)std::chrono::duration_cast<std::chrono::nanoseconds>( std::chrono::steady_clock::now() - from ).count() / 1000000.0; }
};

inline TextureClass *&dashPictureSlot( void )
{
	static TextureClass *s_picture = nullptr;
	return s_picture;
}

inline TextureClass *dashPicture( void )
{
	static Bool s_tried = FALSE;
	TextureClass *&picture = dashPictureSlot();
	if( s_tried )
		return picture;
	s_tried = TRUE;
	ProbeClock probeDash;

	TextureClass *made = new TextureClass( DASH_PICTURE_WIDTH, DASH_PICTURE_HEIGHT, WW3D_FORMAT_A8R8G8B8, MIP_LEVELS_1 );
	SurfaceClass *surface = made->Get_Surface_Level( 0 );
	Int pitch = 0;
	unsigned char *bits = surface != nullptr ? (unsigned char *)surface->Lock( &pitch ) : nullptr;
	if( bits != nullptr )
	{
		static const unsigned int side[DASH_PICTURE_WIDTH] = { 0x30, 0x90, 0xFF, 0xFF, 0xFF, 0xFF, 0x90, 0x30 };
		for( Int y = 0; y < DASH_PICTURE_HEIGHT; ++y )
		{
			const Bool lit = GXRingMath::dashLit( ( (Real)y + 0.5f ) / (Real)DASH_PICTURE_HEIGHT );
			unsigned int *row = (unsigned int *)( bits + y * pitch );
			for( Int x = 0; x < DASH_PICTURE_WIDTH; ++x )
			{
				const unsigned int v = lit ? side[x] : 0;
				row[x] = 0xFF000000u | ( v << 16 ) | ( v << 8 ) | v;
			}
		}
		surface->Unlock();
		made->Get_Filter().Set_U_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
		made->Get_Filter().Set_V_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_REPEAT );
		made->Get_Filter().Set_Mip_Mapping( TextureFilterClass::FILTER_TYPE_NONE );
		picture = made;
	}
	else
	{
		REF_PTR_RELEASE( made );
	}
	REF_PTR_RELEASE( surface );
	fprintf( stderr, "[GXPROBE] ring.dash made ms=%.3f\n", probeDash.ms() );
	return picture;
}

/// The layers of the chosen look (GXRings.ini): those lines of the user's GXRingLooks.txt, read once, and the picture
/// of each layer, looked for the first time it is wanted.
struct LookFiles
{
	GXRingMath::Layers layers;
	TextureClass *picture[GXRingMath::MAX_LAYERS];
	Bool looked[GXRingMath::MAX_LAYERS];
	Bool read;
	Bool preloaded;					///< `preloadedSide` is set
	Int preloadedSide;			///< the side whose pictures preload() has loaded
};

inline LookFiles &lookFiles( void )
{
	static LookFiles s_files;		// all zero at the start
	if( s_files.read || TheGlobalData == nullptr )
		return s_files;
	s_files.read = TRUE;
	s_files.layers.count = 0;
	ProbeClock probeFile;
	AsciiString path = TheGlobalData->getPath_UserData();
	path.concat( "GXRingLooks.txt" );
	FILE *file = fopen( path.str(), "rb" );
	if( file == nullptr )
		return s_files;
	static char text[128 * 1024];
	const size_t got = fread( text, 1, sizeof( text ) - 1, file );
	fclose( file );
	text[got] = 0;
	// only the chosen look's lines are kept, so a file with many looks never crowds them out
	GXRingMath::layersIn( text, s_files.layers, settings().look );
	fprintf( stderr, "[GXPROBE] ring.file read+parse ms=%.3f bytes=%d\n", probeFile.ms(), (int)got );
	GXRecorder::note( "ring.looks.file", "look=%s layers=%d", settings().look, (int)s_files.layers.count );
	return s_files;
}

/// The picture of layer `index`, or null when the user has no such file.
inline TextureClass *lookPicture( Int index )
{
	LookFiles &files = lookFiles();
	if( index < 0 || index >= files.layers.count )
		return nullptr;
	if( files.looked[index] )
		return files.picture[index];
	files.looked[index] = TRUE;
	const GXRingMath::Layer &layer = files.layers.layers[index];
	for( Int other = 0; other < index; ++other )			// the same file twice: one picture, held twice
	{
		const GXRingMath::Layer &before = files.layers.layers[other];
		if( files.picture[other] != nullptr && strcmp( before.picture, layer.picture ) == 0 )
		{
			files.picture[index] = files.picture[other];
			files.picture[index]->Add_Ref();
			return files.picture[index];
		}
	}
	AsciiString path;
	path.format( USER_TGA_DIR_PATH, TheGlobalData != nullptr ? TheGlobalData->getPath_UserData().str() : "" );
	path.concat( layer.picture );
	if( TheFileSystem == nullptr || !TheFileSystem->doesFileExist( path.str() ) || WW3DAssetManager::Get_Instance() == nullptr )
	{
		GXRecorder::note( "ring.looks.nopicture", "%s", layer.picture );
		return nullptr;
	}
	ProbeClock probeGet;
	TextureClass *picture = WW3DAssetManager::Get_Instance()->Get_Texture( layer.picture, MIP_LEVELS_1 );
	const double probeGetMs = probeGet.ms();
	if( picture != nullptr )
	{
		// what TextureClass::Apply would do at this layer's first draw, a few lines later in the same frame
		const int was = picture->Is_Initialized() ? 1 : 0;
		ProbeClock probeInit;
		picture->Init();
		fprintf( stderr, "[GXPROBE] ring.picture %s get ms=%.3f init ms=%.3f loadedBefore=%d loadedAfter=%d %dx%d\n", layer.picture, probeGetMs,
				probeInit.ms(), was, picture->Is_Initialized() ? 1 : 0, (int)picture->Get_Width(), (int)picture->Get_Height() );
	}
	if( picture != nullptr )
	{
		// one picture may be a pattern in one layer and a mark in another: it repeats along the ring for both, and a
		// mark stays inside one repeat. A fill's picture runs from the centre to the edge and repeats round the ring
		picture->Get_Filter().Set_U_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
		picture->Get_Filter().Set_V_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_REPEAT );
	}
	files.picture[index] = picture;
	return picture;
}

/// Loads the pictures of the local player's rings before a ring is seen: called every frame the rings' drawing runs,
/// ring or no ring, so the work falls into the first frame of a match, and is done once for a side. Without this the
/// first ring of a match read the list file and loaded its 4 to 8 pictures from disk in its own frame (6 to 24 ms,
/// once; measured, the pictures are about three quarters of it). The game's Get_Texture reads the file at once
/// (W3DAssetManager asks for foreground loading), so lookPicture is the load; Init only makes sure of it, should a
/// texture come back not yet read (TextureClass::Apply would then read it at its first draw). Nothing happens for the
/// classic look, and nothing while the side is not known or has no ring of its own (an observer): lookPicture still
/// looks for a picture the first time a ring wants it. Another side later (the next match, a loaded save): its
/// pictures are loaded then.
inline void preload( void )
{
	if( GXRingMath::isClassic( settings().look ) || ThePlayerList == nullptr )
		return;
	const Int side = localSide( ThePlayerList->getLocalPlayer() );
	if( side == GXRingMath::SIDE_NONE )
		return;
	LookFiles &files = lookFiles();
	if( !files.read || ( files.preloaded && files.preloadedSide == side ) )
		return;
	files.preloaded = TRUE;
	files.preloadedSide = side;

	const std::chrono::steady_clock::time_point from = std::chrono::steady_clock::now();
	static Int s_picks[GXRingMath::MAX_LAYERS];
	const Int count = GXRingMath::layersToPreload( files.layers, side, s_picks, GXRingMath::MAX_LAYERS );
	Int loaded = 0;		// layers whose picture the user has
	for( Int i = 0; i < count; ++i )
	{
		TextureClass *picture = lookPicture( s_picks[i] );
		if( picture == nullptr )
			continue;
		++loaded;
		if( !picture->Is_Initialized() )
			picture->Init();			// not read yet after all: read it now, on this thread
	}
	const double ms = (double)std::chrono::duration_cast<std::chrono::microseconds>( std::chrono::steady_clock::now() - from ).count() / 1000.0;
	if( GXRecorder::on() )		// a line of its own: every time, and without the picture a first-time line asks for
	{
		fprintf( stderr, "[GXREC] f=%u ring.looks.preload look=%s side=%d layers=%d pictures=%d ms=%.2f\n",
				TheGameLogic != nullptr ? (unsigned)TheGameLogic->getFrame() : 0u, settings().look, (int)side, (int)count, (int)loaded, ms );
		fflush( stderr );
	}
}

/// Lets go of the pictures. Called when the buffer that draws the rings goes.
inline void shutdown( void )
{
	REF_PTR_RELEASE( dashPictureSlot() );
	LookFiles &files = lookFiles();
	files.preloaded = FALSE;
	for( Int i = 0; i < GXRingMath::MAX_LAYERS; ++i )
	{
		REF_PTR_RELEASE( files.picture[i] );
		files.looked[i] = FALSE;
	}
}

inline void pointAt( const Coord3D &center, Real radius, Real angle, Vector3 &out )
{
	const Real x = center.x + radius * (Real)cos( angle );
	const Real y = center.y + radius * (Real)sin( angle );
	out.Set( x, y, TheTerrainLogic->getGroundHeight( x, y ) + LIFT );
}

inline void pointOn( const Ring &ring, Real angle, Vector3 &out )
{
	pointAt( ring.center, ring.radius, angle, out );
}

/// Draws the filled area of a FILL layer: a round sheet from the ring's centre to the layer's outer edge, every point
/// of it lifted to the ground under it, so it follows a slope. The picture runs from the centre (its left) to the edge
/// (its right) and round the ring as a pattern does, spin included. `opacity` is how strong it is drawn, 0 to 1.
/// Drawn at once and without the caller's line: the world transform and the shader are put back as they were, and
/// the picture is taken off again. False when nothing was drawn.
inline Bool drawFill( RenderInfoClass &rinfo, const Ring &ring, const GXRingMath::Layer &layer, TextureClass *picture, Real opacity )
{
	(void)rinfo;		// the camera's view is already set for the lines
	if( picture == nullptr || TheTerrainLogic == nullptr )
		return FALSE;
	const Real size = GXRingMath::sizeOf( ring.radius );
	const Real radius = ring.radius + layer.offset * size;
	if( radius <= 1.0f )
		return FALSE;

	static GXRingMath::FillVert s_verts[GXRingMath::FILL_MAX_VERTS];
	static unsigned short s_indices[GXRingMath::FILL_BANDS * GXRingMath::FILL_MAX_STEPS * 6];
	const Int repeats = GXRingMath::repeatsOf( ring.radius, layer.length * size, layer.count );
	const Real spun = GXRingMath::spunTurns( layer.spin, WW3D::Get_Sync_Time(), ring.moving != FALSE );
	const Int vertCount = GXRingMath::fillVerts( radius, layer.turn, repeats, spun, s_verts );
	const Int indexCount = GXRingMath::fillIndices( GXRingMath::fillSteps( radius ), s_indices );
	if( vertCount <= 0 || indexCount <= 0 )
		return FALSE;

	// white, seen through by `opacity`: the picture's own colours, as on the lines
	const unsigned int alpha = opacity >= 1.0f ? 255u : opacity <= 0.0f ? 0u : (unsigned int)( opacity * 255.0f + 0.5f );
	const unsigned int diffuse = ( alpha << 24 ) | 0x00FFFFFFu;

	Matrix4x4 worldBefore;
	DX8Wrapper::Get_Transform( D3DTS_WORLD, worldBefore );
	ShaderClass shaderBefore;
	DX8Wrapper::Get_Shader( shaderBefore );

	VertexMaterialClass *material = VertexMaterialClass::Get_Preset( VertexMaterialClass::PRELIT_DIFFUSE );
	DX8Wrapper::Set_Material( material );
	REF_PTR_RELEASE( material );
	DX8Wrapper::Set_Texture( 0, picture );
	DX8Wrapper::Set_Texture( 1, nullptr );
	// see-through by the picture and `opacity`; over the ground whatever its depth, as the look's lines; both faces
	DX8Wrapper::Set_Shader( ShaderClass( SHADE_CNST( ShaderClass::PASS_ALWAYS, ShaderClass::DEPTH_WRITE_DISABLE,
			ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA,
			ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE,
			ShaderClass::TEXTURING_ENABLE, ShaderClass::ALPHATEST_DISABLE, ShaderClass::CULL_MODE_DISABLE,
			ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE ) ) );
	DX8Wrapper::Set_Transform( D3DTS_WORLD, Matrix3D( true ) );
	DX8Wrapper::Apply_Render_State_Changes();
	// the terrain's passes may leave their own ways of finding the picture's place (GXAimRings.h does the same)
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXCOORDINDEX, 0 );
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );

	Bool drawn = FALSE;
	{
		DynamicVBAccessClass vbAccess( BUFFER_TYPE_DYNAMIC_DX8, DX8_FVF_XYZNDUV2, (unsigned short)vertCount );
		DynamicIBAccessClass ibAccess( BUFFER_TYPE_DYNAMIC_DX8, (unsigned short)indexCount );
		Bool filled = FALSE;
		{
			DynamicVBAccessClass::WriteLockClass vbLock( &vbAccess );
			DynamicIBAccessClass::WriteLockClass ibLock( &ibAccess );
			VertexFormatXYZNDUV2 *vb = vbLock.Get_Formatted_Vertex_Array();
			unsigned short *ib = ibLock.Get_Index_Array();
			if( vb != nullptr && ib != nullptr )
			{
				for( Int i = 0; i < vertCount; ++i, ++vb )
				{
					const GXRingMath::FillVert &v = s_verts[i];
					vb->x = ring.center.x + v.x;
					vb->y = ring.center.y + v.y;
					vb->z = TheTerrainLogic->getGroundHeight( vb->x, vb->y ) + LIFT;
					vb->nx = 0.0f;
					vb->ny = 0.0f;
					vb->nz = 1.0f;
					vb->diffuse = diffuse;
					vb->u1 = v.u;
					vb->v1 = v.v;
					vb->u2 = 0.0f;
					vb->v2 = 0.0f;
				}
				for( Int i = 0; i < indexCount; ++i )
					ib[i] = s_indices[i];
				filled = TRUE;
			}
		}
		if( filled )
		{
			DX8Wrapper::Set_Index_Buffer( ibAccess, 0 );
			DX8Wrapper::Set_Vertex_Buffer( vbAccess );
			DX8Wrapper::Draw_Triangles( 0, (unsigned short)( indexCount / 3 ), 0, (unsigned short)vertCount );
			drawn = TRUE;
		}
	}

	// as it was: the caller's line sets its own material, picture and buffers every time it is drawn
	DX8Wrapper::Set_Texture( 0, nullptr );
	DX8Wrapper::Set_Shader( shaderBefore );
	DX8Wrapper::Set_Transform( D3DTS_WORLD, worldBefore );
	return drawn;
}

/// Draws a ring in its look: every layer of that look for this side whose picture the user has, in the order of
/// their lines. A ring that stands still leaves out its filled area and its live layers, and nothing of it spins or
/// breathes. False when nothing was drawn (no layer for the side, no picture), and the caller draws the classic ring.
/// The line's shader, texture, opacity and sorting are the caller's to put back. `fills` counts the filled areas of
/// this frame: beyond MAX_FILLS a ring goes without its own. `movingThings`: how many things have moving rings in
/// this frame; above GXRingMath::MAX_FILLED_THINGS no moving ring has its filled area (the Radar's beam is one), the
/// rest of it stays as it is.
inline Bool drawLook( SegmentedLineClass *line, RenderInfoClass &rinfo, const Ring &ring, Int side, Vector3 *points, float *along, Int &fills, Int movingThings )
{
	const bool fillsOk = GXRingMath::fillsAllowed( movingThings );
	const LookFiles &files = lookFiles();
	const Real fullTurn = 6.2831853f;
	const Real size = GXRingMath::sizeOf( ring.radius );
	const UnsignedInt now = WW3D::Get_Sync_Time();
	const bool moving = ring.moving != FALSE;
	Bool lineReady = FALSE;
	Int layersDrawn = 0;

	for( Int i = 0; i < files.layers.count; ++i )
	{
		const GXRingMath::Layer &layer = files.layers.layers[i];
		if( !GXRingMath::layerOf( layer, side, ring.look, ring.air ) )
			continue;
		if( !GXRingMath::layerShown( layer, moving, fillsOk ) )
		{
			if( moving && !fillsOk && layer.kind == GXRingMath::KIND_FILL )
				GXRecorder::note( "ring.fill.many", "look=%s things=%d", ring.look, (int)movingThings );
			continue;
		}
		TextureClass *picture = lookPicture( i );
		if( picture == nullptr )
			continue;
		struct ProbeLayer		// PROBE: a layer whose drawing took long
		{
			ProbeClock clock;
			Int index;
			const char *name;
			~ProbeLayer() { const double ms = clock.ms(); if( ms > 0.3 ) fprintf( stderr, "[GXPROBE] ring.layer %d %s draw ms=%.3f\n", (int)index, name, ms ); }
		} probeLayer = { ProbeClock(), i, layer.picture };
		const Real opacity = ring.brightness * GXRingMath::strengthOf( layer.breathe, now, moving );
		const Real spun = GXRingMath::spunTurns( layer.spin, now, moving );		// the part of a whole turn; 0 on a still ring

		if( layer.kind == GXRingMath::KIND_FILL )
		{
			// in its own place in the order: a fill written first lies under the lines
			if( fills >= MAX_FILLS )
			{
				GXRecorder::note( "ring.fill.capped", "look=%s fills=%d r=%.0f", ring.look, (int)fills, ring.radius );
				continue;
			}
			if( drawFill( rinfo, ring, layer, picture, opacity ) )
			{
				++fills;
				++layersDrawn;
			}
			continue;
		}

		const Real radius = ring.radius + layer.offset * size;
		if( radius <= 1.0f )
			continue;
		if( !lineReady )
		{
			ShaderClass blend = ShaderClass::_PresetAlphaShader;
			blend.Set_Depth_Compare( ShaderClass::PASS_ALWAYS );
			line->Set_Shader( blend );
			line->Set_Color( Vector3( 1.0f, 1.0f, 1.0f ) );
			// drawn at once, in the order of the layers: left to the sorter, which layer lies on which would change
			// with the camera
			line->Set_Disable_Sorting( TRUE );
			lineReady = TRUE;
		}
		line->Set_Opacity( opacity );
		line->Set_Texture( picture );
		line->Set_Width( layer.width * size );
		const Real start = layer.turn * fullTurn / 360.0f;

		if( layer.kind == GXRingMath::KIND_PATTERN )
		{
			const Int repeats = GXRingMath::repeatsOf( ring.radius, layer.length * size, layer.count );
			const Int steps = GXRingMath::solidSteps( radius );
			for( Int p = 0; p <= steps; ++p )
			{
				const Real part = (Real)p / (Real)steps;
				pointAt( ring.center, radius, start + fullTurn * part, points[p] );
				along[p] = (Real)repeats * ( part - spun );
			}
			line->Set_Points( steps + 1, points );
			line->Set_Point_V_Coords( steps + 1, along );
			line->Render( rinfo );
			line->Clear_Point_V_Coords();
			++layersDrawn;
			continue;
		}

		// KIND_MARKS: they go round the ring with the layer's spin, the same way a pattern does
		const Real covers = GXRingMath::markTurn( radius, layer.length * size );
		for( Int m = 0; m < layer.count; ++m )
		{
			const Real middle = start + fullTurn * ( spun + (Real)m / (Real)layer.count );
			for( Int p = 0; p < GXRingMath::MAX_MARK_POINTS; ++p )
			{
				const Real part = (Real)p / (Real)( GXRingMath::MAX_MARK_POINTS - 1 );
				pointAt( ring.center, radius, middle + covers * ( part - 0.5f ), points[p] );
				along[p] = 0.02f + 0.96f * part;
			}
			line->Set_Points( GXRingMath::MAX_MARK_POINTS, points );
			line->Set_Point_V_Coords( GXRingMath::MAX_MARK_POINTS, along );
			line->Render( rinfo );
			line->Clear_Point_V_Coords();
		}
		++layersDrawn;
	}
	// one line for the first moving ring of a match and one for the first that stands still
	if( layersDrawn > 0 )
		GXRecorder::note( moving ? "ring.look" : "ring.look.still", "look=%s side=%d moving=%d layers=%d air=%d r=%.0f",
				ring.look, (int)side, moving ? 1 : 0, (int)layersDrawn, (int)ring.air, ring.radius );
	return layersDrawn > 0;
}

/// Draws this frame's rings with `line`, whose shader and texture the caller has set. The line's texture and tiling
/// are put back before returning.
inline void draw( SegmentedLineClass *line, RenderInfoClass &rinfo )
{
	GXRecorder::Timed timed( GXRecorder::SLOT_RINGS );
	static Frame s_frame;
	ProbeClock probeAll;
	struct ProbeEnd
	{
		const ProbeClock &clock;
		~ProbeEnd() { const double ms = clock.ms(); if( ms > 1.0 ) fprintf( stderr, "[GXPROBE] ring.draw whole ms=%.3f f=%u\n", ms, TheGameLogic != nullptr ? (unsigned)TheGameLogic->getFrame() : 0u ); }
	} probeEnd = { probeAll };
	static const bool s_probeNoPreload = getenv( "XX_RINGNOPRELOAD" ) != nullptr;		// PROBE: the old way, for before / after with one build
	if( !s_probeNoPreload )
	{
		ProbeClock probePre;
		preload();		// the look's pictures, in the first frame of a match and not in the first ring's
		const double ms = probePre.ms();
		if( ms > 0.3 )
			fprintf( stderr, "[GXPROBE] ring.preload ms=%.3f f=%u\n", ms, TheGameLogic != nullptr ? (unsigned)TheGameLogic->getFrame() : 0u );
	}
	collect( s_frame );
	if( s_frame.count == 0 || line == nullptr )
		return;

	const Real fullTurn = 6.2831853f;
	Vector3 points[GXRingMath::MAX_POINTS];
	float along[GXRingMath::MAX_POINTS];

	TextureClass *plain = line->Get_Texture();		// a reference of our own, let go below
	TextureClass *dashes = settings().dashesInPieces ? nullptr : dashPicture();
	const ShaderClass plainShader = line->Get_Shader();
	const Int side = ThePlayerList != nullptr ? localSide( ThePlayerList->getLocalPlayer() ) : GXRingMath::SIDE_NONE;
	Int fills = 0;		// filled areas drawn in this frame

	for( Int r = 0; r < s_frame.count; ++r )
	{
		const Ring &ring = s_frame.rings[r];
		if( !GXRingMath::isClassic( ring.look ) )
		{
			// nothing drawn (a name no layer carries, no layer for this side, no picture): the classic ring below
			const Bool drawn = drawLook( line, rinfo, ring, side, points, along, fills, s_frame.movingThings );
			if( drawn )
			{
				line->Set_Shader( plainShader );
				line->Set_Texture( plain );
				line->Set_Opacity( 1.0f );
				line->Set_Disable_Sorting( FALSE );
				continue;
			}
		}
		line->Set_Color( ring.color );
		line->Set_Width( ring.width );

		if( !ring.dashed )
		{
			const Int steps = GXRingMath::solidSteps( ring.radius );
			for( Int i = 0; i <= steps; ++i )
				pointOn( ring, fullTurn * (Real)i / (Real)steps, points[i] );
			line->Set_Points( steps + 1, points );
			line->Render( rinfo );
			continue;
		}

		const Int count = GXRingMath::dashCount( ring.radius );
		const Int steps = GXRingMath::dashedSteps( count );
		GXRecorder::note( dashes != nullptr ? "ring.dashed.line" : "ring.dashed.pieces", "r=%.0f dashes=%d rings=%d", ring.radius, (int)count, (int)s_frame.count );
		if( dashes != nullptr )
		{
			// the whole ring as one line; the dash picture repeats along it once per dash
			for( Int i = 0; i <= steps; ++i )
			{
				pointOn( ring, fullTurn * (Real)i / (Real)steps, points[i] );
				along[i] = GXRingMath::dashV( i );
			}
			line->Set_Texture( dashes );
			line->Set_Points( steps + 1, points );
			line->Set_Point_V_Coords( steps + 1, along );
			line->Render( rinfo );
			line->Clear_Point_V_Coords();
			line->Set_Texture( plain );
		}
		else
		{
			// every dash its own short line
			for( Int d = 0; d < count; ++d )
			{
				for( Int i = 0; i <= GXRingMath::LIT_STEPS; ++i )
					pointOn( ring, fullTurn * (Real)( d * GXRingMath::STEPS_PER_DASH + i ) / (Real)steps, points[i] );
				line->Set_Points( GXRingMath::LIT_STEPS + 1, points );
				line->Render( rinfo );
			}
		}
	}

	REF_PTR_RELEASE( plain );
}

}	// namespace gxrings