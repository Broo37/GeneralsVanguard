/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 0 Hour Remastered contributors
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

// GeneralsX: from Zero Hour Remastered's W3DParticleSys.cpp (see GameClient/GXBattlefieldLooks.h), in a file of its own.
#include "W3DDevice/GameClient/W3DRemasterGroundParticles.h"
#include "W3DDevice/GameClient/W3DRemasterGroundParticlesMath.h"

#include "Common/GlobalData.h"
#include "GameLogic/GameLogic.h"
#include "GameLogic/TerrainLogic.h"
#include "W3DDevice/GameClient/HeightMap.h"
#include "WW3D2/dx8fvf.h"
#include "WW3D2/dx8indexbuffer.h"
#include "WW3D2/dx8vertexbuffer.h"
#include "WW3D2/dx8wrapper.h"
#include "WW3D2/shader.h"
#include "WW3D2/texture.h"
#include "WW3D2/vertmaterial.h"
#include "GameClient/GXBattlefieldLooks.h"

Bool W3DRemasterGroundParticles_On()
{
	static Int s_on = -1;
	static const GXForgetSwitch s_again( &s_on );
	if (s_on < 0)
		s_on = gxLooksSetting("GroundDust", 1) != 0 ? 1 : 0;
	return s_on == 1;
}

// 0 Hour Remastered (RemasterGroundParticles): draws a batch of ground-aligned particles as small grids laid on the drawn
// ground, in place of the point group's flat squares. Same texture, blending, colours, places, sizes and turns as the classic
// draw; only the height of the squares' inner points differs. Reads the drawn height map and the water's height; changes
// nothing in the game. Returns false (nothing drawn) when it cannot run, so the caller falls back to the classic draw.
Bool W3DRemaster_DrawGroundParticles(TextureClass *texture, ParticleSystemInfo::ParticleShaderType shaderType,
	const Vector3 *pos, const Vector4 *rgba, const Real *sizes, const uint8 *angles, UnsignedInt count, Bool quiet)
{
	if (TheTerrainRenderObject == nullptr || count == 0)
		return false;

	ShaderClass shader;
	switch (shaderType)
	{
		case ParticleSystemInfo::ADDITIVE: shader = ShaderClass::_PresetAdditiveSpriteShader; break;
		case ParticleSystemInfo::ALPHA: shader = ShaderClass::_PresetAlphaSpriteShader; break;
		case ParticleSystemInfo::ALPHA_TEST: shader = ShaderClass::_PresetATestSpriteShader; break;
		case ParticleSystemInfo::MULTIPLY: shader = ShaderClass::_PresetMultiplicativeSpriteShader; break;
		default: return false;
	}
	// as PointGroupClass::Render sets them
	shader.Set_Cull_Mode(ShaderClass::CULL_MODE_DISABLE);
	shader.Set_Primary_Gradient(ShaderClass::GRADIENT_MODULATE);
	shader.Set_Texturing(texture ? ShaderClass::TEXTURING_ENABLE : ShaderClass::TEXTURING_DISABLE);

	static UnsignedInt s_followed = 0, s_flat = 0, s_saidFollowed = 0, s_nextSay = 0;
	static Int s_every = 0;
	static Bool s_said = false;
	if (!s_said && !quiet)	// (smoke shadows draw quietly: not counted as the game's ground particles)
	{
		s_said = true;
		s_every = 30 * LOGICFRAMES_PER_SECOND;
		gxLooksLog("GroundDust: on (ground-aligned particles are laid on the ground in squares of at most %.0f units, up to %d per side; further than %.0f units from the ground they stay flat)",
			RemasterGroundParticles::CELL, RemasterGroundParticles::MAX_CELLS, RemasterGroundParticles::MAX_OFFSET);
	}

	struct Ground
	{
		Real operator()(Real x, Real y) const { return TheTerrainRenderObject->getHeightMapHeight(x, y, nullptr); }
	};
	const Ground ground;

	const UnsignedInt MAX_VERTS = 2048;	// per draw, as the point group
	static RemasterGroundParticles::Vertex s_grid[RemasterGroundParticles::MAX_VERTICES];
	Vector3 lastPos(0.0f, 0.0f, 0.0f);

	VertexMaterialClass *vm = VertexMaterialClass::Get_Preset(VertexMaterialClass::PRELIT_DIFFUSE);

	UnsignedInt next = 0;
	while (next < count)
	{
		// how many particles fit this draw
		UnsignedInt last = next, verts = 0, inds = 0;
		while (last < count)
		{
			// the worst case for this particle (a flat one needs less; the buffers are simply not filled then)
			const Int n = RemasterGroundParticles::cellsFor(sizes[last]);
			const UnsignedInt v = (UnsignedInt)((n + 1) * (n + 1));
			if (verts + v > MAX_VERTS)
				break;
			verts += v;
			inds += (UnsignedInt)(n * n * 6);
			++last;
		}
		if (last == next)
			break;	// cannot happen (one particle needs at most 169 points)

		DynamicVBAccessClass vb(BUFFER_TYPE_DYNAMIC_DX8, dynamic_fvf_type, (unsigned short)verts);
		DynamicIBAccessClass ib(BUFFER_TYPE_DYNAMIC_DX8, (unsigned short)inds);
		UnsignedInt usedVerts = 0, usedInds = 0;
		{
			DynamicVBAccessClass::WriteLockClass vlock(&vb);
			DynamicIBAccessClass::WriteLockClass ilock(&ib);
			VertexFormatXYZNDUV2 *v = vlock.Get_Formatted_Vertex_Array();
			unsigned short *mem = ilock.Get_Index_Array();
			if (!v || !mem)
			{
				REF_PTR_RELEASE(vm);
				return next != 0;	// nothing drawn yet: the caller draws the classic squares
			}
			for (UnsignedInt p = next; p < last; ++p)
			{
				const Vector3& at = pos[p];
				const Real size = sizes[p];
				// the water under the particle's middle and corners (the highest found): the grid never sinks below it
				Bool hasFloor = false;
				Real floorZ = 0.0f;
				if (TheTerrainLogic != nullptr)
				{
					static const Real probe[5][2] = { { 0.0f, 0.0f }, { 1.0f, 1.0f }, { 1.0f, -1.0f }, { -1.0f, -1.0f }, { -1.0f, 1.0f } };
					for (Int k = 0; k < 5; ++k)
					{
						Real waterZ = 0.0f;
						if (TheTerrainLogic->isUnderwater(at.X + probe[k][0] * size, at.Y + probe[k][1] * size, &waterZ))
						{
							if (!hasFloor || waterZ > floorZ)
								floorZ = waterZ;
							hasFloor = true;
						}
					}
				}
				const Int n = RemasterGroundParticles::build(at.X, at.Y, at.Z, size, angles[p], ground, hasFloor, floorZ, s_grid);
				const Int made = (n + 1) * (n + 1);
				const unsigned int color = DX8Wrapper::Convert_Color_Clamp(rgba[p]);
				for (Int i = 0; i < made; ++i, ++v)
				{
					v->x = s_grid[i].x;
					v->y = s_grid[i].y;
					v->z = s_grid[i].z;
					v->nx = 0.0f;
					v->ny = 0.0f;
					v->nz = 1.0f;
					v->diffuse = color;
					v->u1 = s_grid[i].u;
					v->v1 = s_grid[i].v;
					v->u2 = v->v2 = 0.0f;
				}
				usedInds += (UnsignedInt)RemasterGroundParticles::indices(n, (unsigned short)usedVerts, mem + usedInds);
				usedVerts += (UnsignedInt)made;
				if (quiet)
					;
				else if (RemasterGroundParticles::follows(at.Z, ground(at.X, at.Y)))
					++s_followed;
				else
					++s_flat;
				lastPos = at;
			}
		}

		DX8Wrapper::Set_Material(vm);
		DX8Wrapper::Set_Shader(shader);
		DX8Wrapper::Set_Texture(0, texture);
		DX8Wrapper::Set_Transform(D3DTS_WORLD, Matrix3D(true));	// the points are world places already
		DX8Wrapper::Set_Vertex_Buffer(vb);
		DX8Wrapper::Set_Index_Buffer(ib, 0);
		DX8Wrapper::Draw_Triangles(0, usedInds / 3, 0, usedVerts);
		next = last;
	}
	REF_PTR_RELEASE(vm);

	// a count for the log, at most every 30 seconds of game time
	if (TheGameLogic != nullptr && !quiet)
	{
		const UnsignedInt frame = TheGameLogic->getFrame();
		if (s_followed != s_saidFollowed && (frame >= s_nextSay || frame + 2 * s_every < s_nextSay))
		{
			gxLooksLog("GroundDust: f=%u particle draws laid on the ground %u (+%u), kept flat %u, last at %d,%d size %d",
				frame, s_followed, s_followed - s_saidFollowed, s_flat, (Int)lastPos.X, (Int)lastPos.Y, (Int)sizes[count - 1]);
			s_saidFollowed = s_followed;
			s_nextSay = frame + s_every;
		}
	}
	return true;
}
