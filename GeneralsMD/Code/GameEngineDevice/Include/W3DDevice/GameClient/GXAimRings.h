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

// Draws the moving circles of GameClient/GXAimCircle.h flat on the ground: the one being aimed, the ones just clicked,
// and a faint one round every spot the selected units are guarding. All of them in one go, with one small picture made here.
//
// Display only: nothing here writes game state. Included by W3dWaypointBuffer.cpp alone, which calls draw() after the
// range rings and shutdown() when it goes.

#pragma once

#include "Common/Player.h"
#include "Common/PlayerList.h"

#include "GameClient/Drawable.h"
#include "GameClient/GXAimCircle.h"
#include "GameClient/InGameUI.h"

#include "GameLogic/AIGuard.h"
#include "GameLogic/AIStateMachine.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/Module/AIUpdate.h"
#include "GameLogic/Object.h"
#include "GameLogic/TerrainLogic.h"

#include "WW3D2/camera.h"
#include "WW3D2/dx8fvf.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/rinfo.h"
#include "WW3D2/shader.h"
#include "WW3D2/surfaceclass.h"
#include "WW3D2/texture.h"
#include "WW3D2/vertmaterial.h"

namespace gxaim
{

enum
{
	MAX_HELD = 6,							///< guarded spots shown at one time
	MAX_LOOKED = 200,					///< selected units asked
	EDGE_WIDTH = 32,
	EDGE_HEIGHT = 4,
	BATCH_QUADS = 4096				///< 16384 corners, well inside an unsigned short
};

const Real LIFT = 0.6f;						///< as the range rings
const Real SAME_SPOT = 30.0f;			///< guarded spots closer than this are one, with the widest reach

/// The spots the local player's selected units are guarding.
inline Int heldSpots( GXAimCircle::Circle *held )
{
	const Player *local = ThePlayerList != nullptr ? ThePlayerList->getLocalPlayer() : nullptr;
	const DrawableList *selected = TheInGameUI->getAllSelectedDrawables();
	if( local == nullptr || selected == nullptr )
		return 0;
	Int count = 0, looked = 0;
	for( DrawableListCIt it = selected->begin(); it != selected->end() && looked < MAX_LOOKED; ++it, ++looked )
	{
		const Object *obj = ( *it ) != nullptr ? ( *it )->getObject() : nullptr;
		if( obj == nullptr || obj->isEffectivelyDead() || obj->getControllingPlayer() != local )
			continue;
		const AIUpdateInterface *ai = obj->getAIUpdateInterface();
		if( ai == nullptr || ai->getAIStateType() != AI_GUARD )
			continue;
		const Coord3D *spot = nullptr;
		if( ai->getGuardTargetType() == GUARDTARGET_LOCATION )
			spot = ai->getGuardLocation();
		else if( ai->getGuardTargetType() == GUARDTARGET_OBJECT )
		{
			const Object *guarded = TheGameLogic->findObjectByID( ai->getGuardObject() );
			spot = guarded != nullptr ? guarded->getPosition() : nullptr;
		}
		if( spot == nullptr )
			continue;
		const Real radius = AIGuardMachine::getStdGuardRange( obj );
		if( radius <= 1.0f )
			continue;
		Int i = 0;
		for( ; i < count; ++i )
			if( fabsf( held[i].x - spot->x ) < SAME_SPOT && fabsf( held[i].y - spot->y ) < SAME_SPOT )
				break;
		if( i < count )
		{
			if( radius > held[i].radius )
				held[i].radius = radius;
			continue;
		}
		if( count >= MAX_HELD )
			break;
		GXAimCircle::Circle &c = held[count++];
		c.kind = RADIUSCURSOR_GUARD_AREA;
		c.x = spot->x;
		c.y = spot->y;
		c.radius = radius;
		c.colour = GXAimCircle::GOLD;
		c.emblem = GXAimCircle::EMBLEM_SHIELD;
	}
	return count;
}

inline TextureClass *&edgePictureSlot( void )
{
	static TextureClass *s_picture = nullptr;
	return s_picture;
}

/// White, seen through at both sides: the soft edge of every line. Null when it cannot be made.
inline TextureClass *edgePicture( void )
{
	TextureClass *&picture = edgePictureSlot();
	static Bool s_failed = FALSE;
	if( picture != nullptr || s_failed )
		return picture;
	TextureClass *made = new TextureClass( EDGE_WIDTH, EDGE_HEIGHT, WW3D_FORMAT_A8R8G8B8, MIP_LEVELS_1 );
	SurfaceClass *surface = made->Get_Surface_Level( 0 );
	Int pitch = 0;
	unsigned char *bits = surface != nullptr ? (unsigned char *)surface->Lock( &pitch ) : nullptr;
	if( bits != nullptr )
	{
		for( Int y = 0; y < EDGE_HEIGHT; ++y )
		{
			unsigned int *row = (unsigned int *)( bits + y * pitch );
			for( Int x = 0; x < EDGE_WIDTH; ++x )
			{
				const unsigned int a = (unsigned int)( 255.0f * GXAimCircle::softEdge( ( (Real)x + 0.5f ) / (Real)EDGE_WIDTH ) + 0.5f );
				row[x] = a << 24 | 0xFFFFFFu;
			}
		}
		surface->Unlock();
		made->Get_Filter().Set_U_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
		made->Get_Filter().Set_V_Addr_Mode( TextureFilterClass::TEXTURE_ADDRESS_CLAMP );
		made->Get_Filter().Set_Mip_Mapping( TextureFilterClass::FILTER_TYPE_NONE );
		picture = made;
	}
	else
	{
		s_failed = TRUE;
		REF_PTR_RELEASE( made );
	}
	REF_PTR_RELEASE( surface );
	return picture;
}

inline void shutdown( void )
{
	REF_PTR_RELEASE( edgePictureSlot() );
}

inline void drawBatch( const GXAimCircle::Vert *verts, Int quads )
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
			const GXAimCircle::Vert &v = verts[i];
			vb->x = v.x;
			vb->y = v.y;
			vb->z = TheTerrainLogic->getGroundHeight( v.x, v.y ) + LIFT;
			vb->nx = 0.0f;
			vb->ny = 0.0f;
			vb->nz = 1.0f;
			vb->diffuse = v.colour;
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

inline void draw( RenderInfoClass &rinfo )
{
	GXAimCircle::State &aim = GXAimCircle::state();
	if( !aim.enabled || TheInGameUI == nullptr || TheGameLogic == nullptr || TheTerrainLogic == nullptr )
		return;
	if( !TheGameLogic->getDrawIconUI() )		// a script has switched such things off
		return;

	static GXAimCircle::Verts s_verts;
	s_verts.clear();
	const Vector3 right = rinfo.Camera.Get_Transform().Get_X_Vector();
	const Real angle = (Real)atan2( right.Y, right.X );

	GXAimCircle::Circle held[MAX_HELD];
	const Int heldCount = heldSpots( held );
	for( Int i = 0; i < heldCount; ++i )
		GXAimCircle::Builder( s_verts, held[i], angle ).build( GXAimCircle::heldMotion() );
	GXAimCircle::buildState( s_verts, aim, angle, timeGetTime() );
	if( s_verts.empty() )
		return;

	TextureClass *picture = edgePicture();
	if( picture == nullptr )
		return;

	VertexMaterialClass *material = VertexMaterialClass::Get_Preset( VertexMaterialClass::PRELIT_DIFFUSE );
	DX8Wrapper::Set_Material( material );
	REF_PTR_RELEASE( material );
	DX8Wrapper::Set_Texture( 0, picture );
	DX8Wrapper::Set_Texture( 1, nullptr );
	// see-through by the picture and the colour; over the ground whatever its depth, under all that is drawn after it
	DX8Wrapper::Set_Shader( ShaderClass( SHADE_CNST( ShaderClass::PASS_ALWAYS, ShaderClass::DEPTH_WRITE_DISABLE,
			ShaderClass::COLOR_WRITE_ENABLE, ShaderClass::SRCBLEND_SRC_ALPHA, ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA,
			ShaderClass::FOG_DISABLE, ShaderClass::GRADIENT_MODULATE, ShaderClass::SECONDARY_GRADIENT_DISABLE,
			ShaderClass::TEXTURING_ENABLE, ShaderClass::ALPHATEST_DISABLE, ShaderClass::CULL_MODE_DISABLE,
			ShaderClass::DETAILCOLOR_DISABLE, ShaderClass::DETAILALPHA_DISABLE ) ) );
	DX8Wrapper::Set_Transform( D3DTS_WORLD, Matrix3D( true ) );
	DX8Wrapper::Apply_Render_State_Changes();
	// the terrain's passes may leave their own ways of finding the picture's place
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXCOORDINDEX, 0 );
	DX8Wrapper::Set_DX8_Texture_Stage_State( 0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE );

	const Int total = (Int)( s_verts.size() / 4 );
	for( Int first = 0; first < total; first += BATCH_QUADS )
		drawBatch( &s_verts[(size_t)first * 4], total - first < BATCH_QUADS ? total - first : (Int)BATCH_QUADS );

	DX8Wrapper::Set_Texture( 0, nullptr );
}

}	// namespace gxaim
