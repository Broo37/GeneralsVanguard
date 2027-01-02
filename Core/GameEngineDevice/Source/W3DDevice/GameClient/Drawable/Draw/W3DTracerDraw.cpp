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

// FILE: W3DTracerDraw.cpp ////////////////////////////////////////////////////////////////////////
// Author: Colin Day, December 2001
// Desc:   Tracer drawing
///////////////////////////////////////////////////////////////////////////////////////////////////

// INCLUDES ///////////////////////////////////////////////////////////////////////////////////////
#include <stdlib.h>

#include "Common/Thing.h"
#include "Common/ThingTemplate.h"
#include "Common/Xfer.h"
#include "GameClient/Drawable.h"
#include "GameClient/GameClient.h"
#include "GameLogic/GameLogic.h"
#include "W3DDevice/GameClient/W3DDisplay.h"
#include "W3DDevice/GameClient/Module/W3DTracerDraw.h"
#include "WW3D2/line3d.h"
#include "W3DDevice/GameClient/W3DScene.h"
#include "W3DDevice/GameClient/Module/W3DRemasterGlowTracersMath.h"
#include "GameClient/GXBattlefieldLooks.h"
#include "WW3D2/camera.h"
#include "WW3D2/dx8fvf.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/rinfo.h"
#include "WW3D2/shader.h"
#include "WW3D2/vertmaterial.h"
#include "WW3D2/ww3d.h"

/// GeneralsX: battlefield looks: GXHud.ini GlowTracers.
static bool RemasterGlowTracers_On()
{
	static Int s_on = -1;
	static const GXForgetSwitch s_again( &s_on );
	if (s_on < 0)
	{
		s_on = gxLooksSetting("GlowTracers", 1) != 0 ? 1 : 0;
		gxLooksLog("GlowTracers: %s", s_on ? "on" : "off");
	}
	return s_on == 1;
}

//-------------------------------------------------------------------------------------------------
// 0 Hour Remastered (RemasterGlowTracers): the soft streak of light over a tracer. One small camera-facing strip (20
// corners, 24 triangles, one draw), added to the picture after the solid things, never written to the depth buffer.
// It carries the tracer's own transform; its two ends are places along the tracer's flight line (object x).
// Drawing only: nothing here is read by the game's logic, and no random numbers are used.
//-------------------------------------------------------------------------------------------------
class W3DRemasterTracerGlow : public RenderObjClass
{
	// no W3DMPO_CODE here: that needs a pool entry in the game's memory table (MemoryInit.cpp); the plain operator new is fine

public:

	W3DRemasterTracerGlow() : m_tailX(0.0f), m_noseX(0.0f), m_hotHalf(0.0f), m_glowHalf(0.0f), m_fade(0.0f)
	{
		m_hot.r = m_hot.g = m_hot.b = 1.0f;
		m_glow = m_hot;
	}

	W3DRemasterTracerGlow(const W3DRemasterTracerGlow& src) : RenderObjClass(src), m_tailX(src.m_tailX), m_noseX(src.m_noseX),
		m_hotHalf(src.m_hotHalf), m_glowHalf(src.m_glowHalf), m_fade(src.m_fade), m_hot(src.m_hot), m_glow(src.m_glow)
	{
	}

	virtual RenderObjClass *Clone() const override { return NEW_REF(W3DRemasterTracerGlow, (*this)); }
	virtual int Get_Num_Polys() const override { return RemasterGlowTracers::INDEX_COUNT / 3; }

	virtual void Get_Obj_Space_Bounding_Sphere(SphereClass& sphere) const override
	{
		const Real reach = m_glowHalf * (1.0f + RemasterGlowTracers::NOSE_CAP);
		sphere.Center.Set(0.5f * (m_tailX + m_noseX), 0.0f, 0.0f);
		sphere.Radius = 0.5f * (m_noseX - m_tailX) + reach;
	}

	virtual void Get_Obj_Space_Bounding_Box(AABoxClass& box) const override
	{
		const Real reach = m_glowHalf * (1.0f + RemasterGlowTracers::NOSE_CAP);
		box.Center.Set(0.5f * (m_tailX + m_noseX), 0.0f, 0.0f);
		box.Extent.Set(0.5f * (m_noseX - m_tailX) + reach, reach, reach);
	}

	void setStreak(Real tailX, Real noseX, Real hotHalf, Real glowHalf, const RemasterGlowTracers::Color& hot,
		const RemasterGlowTracers::Color& glow, Real fade)
	{
		m_tailX = tailX;
		m_noseX = noseX;
		m_hotHalf = hotHalf;
		m_glowHalf = glowHalf;
		m_hot = hot;
		m_glow = glow;
		m_fade = fade;
		Invalidate_Cached_Bounding_Volumes();
	}

	virtual void Render(RenderInfoClass& rinfo) override;

protected:

	Real m_tailX, m_noseX;				///< the streak's two ends along the tracer's flight line
	Real m_hotHalf, m_glowHalf;		///< half widths of the white-hot middle and of the whole streak
	Real m_fade;									///< the tracer's own opacity
	RemasterGlowTracers::Color m_hot, m_glow;
};

void W3DRemasterTracerGlow::Render(RenderInfoClass& rinfo)
{
	if (Is_Not_Hidden_At_All() == false)
		return;

	// like a see-through classic tracer: wait for the pass that draws after the solid things
	if (WW3D::Are_Static_Sort_Lists_Enabled())
	{
		WW3D::Add_To_Static_Sort_List(this, 1);
		return;
	}

	Vector3 tail, nose;
	Matrix3D::Transform_Vector(Transform, Vector3(m_tailX, 0.0f, 0.0f), &tail);
	Matrix3D::Transform_Vector(Transform, Vector3(m_noseX, 0.0f, 0.0f), &nose);
	const Vector3 eye = rinfo.Camera.Get_Position();
	const float tailF[3] = { tail.X, tail.Y, tail.Z };
	const float noseF[3] = { nose.X, nose.Y, nose.Z };
	const float eyeF[3] = { eye.X, eye.Y, eye.Z };

	RemasterGlowTracers::Vertex corners[RemasterGlowTracers::VERTEX_COUNT];
	if (!RemasterGlowTracers::buildStreak(tailF, noseF, eyeF, m_hotHalf, m_glowHalf, m_hot, m_glow, m_fade, corners))
		return;

	// plain colour, added to the picture, depth tested but not written, both faces (the strip always faces the camera)
	ShaderClass shader = ShaderClass::_PresetAdditiveSolidShader;
	shader.Set_Cull_Mode(ShaderClass::CULL_MODE_DISABLE);
	DX8Wrapper::Set_Shader(shader);
	DX8Wrapper::Set_Texture(0, nullptr);
	VertexMaterialClass *vm = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);
	DX8Wrapper::Set_Material(vm);
	REF_PTR_RELEASE(vm);

	// the corners are world places already
	DX8Wrapper::Set_Transform(D3DTS_WORLD, Matrix3D(true));

	DynamicVBAccessClass vb(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, RemasterGlowTracers::VERTEX_COUNT);
	{
		DynamicVBAccessClass::WriteLockClass lock(&vb);
		VertexFormatXYZNDUV2 *v = lock.Get_Formatted_Vertex_Array();
		if (!v)
			return;
		for (Int i = 0; i < RemasterGlowTracers::VERTEX_COUNT; ++i, ++v)
		{
			v->x = corners[i].x;
			v->y = corners[i].y;
			v->z = corners[i].z;
			v->nx = 0.0f;
			v->ny = 0.0f;
			v->nz = 1.0f;
			v->diffuse = corners[i].argb;
			v->u1 = v->v1 = v->u2 = v->v2 = 0.0f;
		}
	}

	DynamicIBAccessClass ib(BUFFER_TYPE_DYNAMIC_DX8, RemasterGlowTracers::INDEX_COUNT);
	{
		DynamicIBAccessClass::WriteLockClass lock(&ib);
		unsigned short *mem = lock.Get_Index_Array();
		if (!mem)
			return;
		RemasterGlowTracers::streakIndices(mem);
	}

	DX8Wrapper::Set_Vertex_Buffer(vb);
	DX8Wrapper::Set_Index_Buffer(ib, 0);
	DX8Wrapper::Draw_Triangles(0, RemasterGlowTracers::INDEX_COUNT / 3, 0, RemasterGlowTracers::VERTEX_COUNT);
}

// The classic box's colour with the switch on: pushed towards white-hot. Off: the colour from the game's data.
static RGBColor remasterTracerCoreColor(const RGBColor& color, Bool glowOn)
{
	if (!glowOn)
		return color;
	const RemasterGlowTracers::Color in = { color.red, color.green, color.blue };
	const RemasterGlowTracers::Color hot = RemasterGlowTracers::hotColor(in);
	RGBColor out;
	out.red = hot.r;
	out.green = hot.g;
	out.blue = hot.b;
	return out;
}


///////////////////////////////////////////////////////////////////////////////////////////////////
// PUBLIC FUNCTIONS ///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////////////

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
W3DTracerDraw::W3DTracerDraw( Thing *thing, const ModuleData* moduleData ) : DrawModule( thing, moduleData )
{

	// set opacity
	m_opacity = 1.0f;
	m_length = 20.0f;
	m_width = 0.5f;
	m_color.red = 0.9f;
	m_color.green = 0.8f;
	m_color.blue = 0.7f;
	m_speedInDistPerFrame = 1.0f;
	// GeneralsX: Sentinel, so the first doDrawModule() call steps.
	m_lastLogicFrameUpdated = 0xffffffff;
	m_theTracer = nullptr;
	m_glow = nullptr;
	m_travelled = 0.0f;
	m_glowOn = RemasterGlowTracers_On();

}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DTracerDraw::setTracerParms(Real speed, Real length, Real width, const RGBColor& color, Real initialOpacity)
{
	m_speedInDistPerFrame = speed;
	m_length = length;
	m_width = width;
	m_color = color;
	m_opacity = initialOpacity;
	if (m_theTracer)
	{
		Vector3 start( 0.0f, 0.0f, 0.0f );
		Vector3 stop( m_length, 0.0f, 0.0f );
		m_theTracer->Reset(start, stop, m_width);
		const RGBColor core = remasterTracerCoreColor(m_color, m_glowOn);
		m_theTracer->Re_Color(core.red, core.green, core.blue);
		m_theTracer->Set_Opacity( m_opacity );
		// these calls nuke the internal transform, so re-set it here
		m_theTracer->Set_Transform( *getDrawable()->getTransformMatrix() );
		if (m_glow)
			m_glow->Set_Transform( *getDrawable()->getTransformMatrix() );
	}
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
W3DTracerDraw::~W3DTracerDraw()
{
	// remove tracer from the scene and delete
	if( m_theTracer )
	{
		W3DDisplay::m_3DScene->Remove_Render_Object( m_theTracer );
		REF_PTR_RELEASE( m_theTracer );
	}
	if( m_glow )
	{
		W3DDisplay::m_3DScene->Remove_Render_Object( m_glow );
		REF_PTR_RELEASE( m_glow );
	}
}

//-------------------------------------------------------------------------------------------------
void W3DTracerDraw::reactToTransformChange( const Matrix3D *oldMtx,
																							 const Coord3D *oldPos,
																							 Real oldAngle )
{
	if( m_theTracer )
		m_theTracer->Set_Transform( *getDrawable()->getTransformMatrix() );
	if( m_glow )
		m_glow->Set_Transform( *getDrawable()->getTransformMatrix() );
}

//-------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------
void W3DTracerDraw::doDrawModule(const Matrix3D* transformMtx)
{

	// create tracer
	if( m_theTracer == nullptr )
	{

		Vector3 start( 0.0f, 0.0f, 0.0f );
		Vector3 stop( m_length, 0.0f, 0.0f );

		const RGBColor core = remasterTracerCoreColor(m_color, m_glowOn);
		// create tracer render object for us to manipulate
		// poolify
		m_theTracer = NEW Line3DClass( start,
																	 stop,
																	 m_width,  // width
																	 core.red,  // red
																	 core.green,  // green
																	 core.blue,  // blue
																	 m_opacity );  // transparency
		W3DDisplay::m_3DScene->Add_Render_Object( m_theTracer );

		// set the transform for the tracer to that of the drawable
		m_theTracer->Set_Transform( *transformMtx );

	}

	// GeneralsX: Class-C gate - see m_lastLogicFrameUpdated in the header.
	const UnsignedInt gxNow = TheGameLogic->getFrame();
	const Bool gxAdvanced = (gxNow != m_lastLogicFrameUpdated);
	m_lastLogicFrameUpdated = gxNow;

	UnsignedInt expDate = getDrawable()->getExpirationDate();
	// GeneralsX: expDate and getFrame() are UnsignedInt, so on the expiry
	// frame this subtraction is exactly 0 and the division below produced -inf opacity. Reachable
	// while paused, because GameClient's drawable walk is skipped under freezeTime but TheDisplay
	// keeps drawing.
	if (expDate != 0 && expDate > gxNow)
	{
		if (gxAdvanced)
		{
			Real decay = m_opacity / (expDate - gxNow);
			m_opacity -= decay;
		}
		m_theTracer->Set_Opacity( m_opacity );
	}

	// set the position for the tracer
	if (m_speedInDistPerFrame != 0.0f && gxAdvanced)
	{
		Matrix3D pos = m_theTracer->Get_Transform();
		pos.Translate( Vector3( m_speedInDistPerFrame, 0.0f, 0.0 ) );
		m_theTracer->Set_Transform( pos );
		m_travelled += m_speedInDistPerFrame;
	}

	// GeneralsX: battlefield looks: the streak copies the tracer's place and opacity after the code above, and changes neither.
	if (m_glowOn)
	{
		if (m_glow == nullptr)
		{
			m_glow = NEW_REF( W3DRemasterTracerGlow, () );
			W3DDisplay::m_3DScene->Add_Render_Object( m_glow );
		}
		const RemasterGlowTracers::Color in = { m_color.red, m_color.green, m_color.blue };
		const Real streak = RemasterGlowTracers::streakLength(m_length, m_travelled);
		static_cast<W3DRemasterTracerGlow *>(m_glow)->setStreak(m_length - streak, m_length,
			RemasterGlowTracers::hotHalfWidth(m_width), RemasterGlowTracers::glowHalfWidth(m_width),
			RemasterGlowTracers::hotColor(in), RemasterGlowTracers::glowColor(in), m_opacity);
		m_glow->Set_Transform( m_theTracer->Get_Transform() );
	}

}

// ------------------------------------------------------------------------------------------------
/** CRC */
// ------------------------------------------------------------------------------------------------
void W3DTracerDraw::crc( Xfer *xfer )
{

	// extend base class
	DrawModule::crc( xfer );

}

// ------------------------------------------------------------------------------------------------
/** Xfer method
	* Version Info:
	* 1: Initial version */
// ------------------------------------------------------------------------------------------------
void W3DTracerDraw::xfer( Xfer *xfer )
{

	// version
	XferVersion currentVersion = 1;
	XferVersion version = currentVersion;
	xfer->xferVersion( &version, currentVersion );

	// extend base class
	DrawModule::xfer( xfer );

	// no data to save here, nobody will ever notice

}

// ------------------------------------------------------------------------------------------------
/** Load post process */
// ------------------------------------------------------------------------------------------------
void W3DTracerDraw::loadPostProcess()
{

	// extend base class
	DrawModule::loadPostProcess();

}
