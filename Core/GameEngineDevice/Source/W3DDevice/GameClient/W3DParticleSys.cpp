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

// W3DParticleSys.cpp
// W3D Particle System implementation
// Author: Michael S. Booth, November 2001

#include "Common/GlobalData.h"
#include "Common/STLTypedefs.h"
#include "GameClient/Color.h"
#include "W3DDevice/GameClient/W3DParticleSys.h"
#include "W3DDevice/GameClient/W3DAssetManager.h"
#include "W3DDevice/GameClient/W3DDisplay.h"
#include "W3DDevice/GameClient/HeightMap.h"
#include "W3DDevice/GameClient/W3DSmudge.h"
#include "W3DDevice/GameClient/W3DSnow.h"
#include "W3DDevice/GameClient/W3DRemasterGroundParticles.h"	// GeneralsX: battlefield looks
#include "GameClient/RemasterNewFire.h"
#include "WW3D2/camera.h"

#include <unordered_map>
#include "GameClient/GXLookGovernor.h"


//------------------------------------------------------------------------------ Performance Timers
//#include "Common/PerfMetrics.h"
//#include "Common/PerfTimer.h"

//-------------------------------------------------------------------------------------------------


// GeneralsX: battlefield looks (new fire): each fire particle's flipbook moment, next to the manager's own per-particle arrays
// (made the first time the switch is found on; never used while it is off).
static ShareBufferClass<uint8>* s_newFireFrames = nullptr;
// The flamethrower (FlameJet): how each point is stretched, and what a point laid on the ground lies on.
enum { FLAME_POINTS = 512 };	// W3DParticleSystemManager::MAX_POINTS_PER_GROUP, checked in doParticles
static Vector3 s_flameAxes[FLAME_POINTS];
static Vector4 s_flamePlanes[FLAME_POINTS];
static Bool s_flameLaid = false;	// the batch being drawn uses the planes

W3DParticleSystemManager::W3DParticleSystemManager()
{
	m_batchParticleAlignment = ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD;
	m_batchShaderType = ParticleSystemInfo::INVALID_SHADER;

	m_pointGroup = nullptr;
	m_streakLine = nullptr;
	m_posBuffer = nullptr;
	m_RGBABuffer = nullptr;
	m_sizeBuffer = nullptr;
	m_angleBuffer = nullptr;
	m_readyToRender = false;

	m_onScreenParticleCount = 0;

	m_pointGroup = NEW PointGroupClass();
	//m_streakLine = nullptr;
	m_streakLine = NEW StreakLineClass();

	m_posBuffer = NEW_REF( ShareBufferClass<Vector3>, (MAX_POINTS_PER_GROUP, "W3DParticleSystemManager::m_posBuffer") );
	m_RGBABuffer = NEW_REF( ShareBufferClass<Vector4>, (MAX_POINTS_PER_GROUP, "W3DParticleSystemManager::m_RGBABuffer") );
	m_sizeBuffer = NEW_REF( ShareBufferClass<float>, (MAX_POINTS_PER_GROUP, "W3DParticleSystemManager::m_sizeBuffer") );
	m_angleBuffer = NEW_REF( ShareBufferClass<uint8>, (MAX_POINTS_PER_GROUP, "W3DParticleSystemManager::m_angleBuffer") );
}

W3DParticleSystemManager::~W3DParticleSystemManager()
{
	delete m_pointGroup;

//	W3DDisplay::m_3DScene->Remove_Render_Object( m_streakLine );

	if (m_streakLine)
	{
		REF_PTR_RELEASE(m_streakLine);
	}

	REF_PTR_RELEASE(m_posBuffer);
	REF_PTR_RELEASE(m_RGBABuffer);
	REF_PTR_RELEASE(m_sizeBuffer);
	REF_PTR_RELEASE(m_angleBuffer);
	REF_PTR_RELEASE(s_newFireFrames);
	W3DRemasterWindDrift_ReleaseResources();
}

/**
 * Hack because DoParticles is called from Flush(), which is called
 * multiple times per frame.  We only want to render once.
 * @todo Clean up the flag/Flush hack.
 */
void W3DParticleSystemManager::queueParticleRender()
{
	m_readyToRender = true;
}

/**
 * Nasty hack to render particles last. Called directly by WW3D::Flush()
 */
void DoParticles( RenderInfoClass &rinfo )
{
	if (TheParticleSystemManager)
		TheParticleSystemManager->doParticles(rinfo);
}

void W3DParticleSystemManager::doParticles(RenderInfoClass &rinfo)
{

	if (m_readyToRender == false)
		return;

	// external mechanism must tell us when it's OK to render again...
	m_readyToRender = false;

	//reset each frame
	/// @todo lorenzen sez: this should be debug only:
	m_onScreenParticleCount = 0;

 	const FrustumClass & frustum = rinfo.Camera.Get_Frustum();
	AABoxClass bbox;

	//Get a bounding box around our visible universe.  Bounded by terrain and the sky
	//so much tighter fitting volume than what's actually visible.  This will cull
	//particles falling under the ground.

 	TheTerrainRenderObject->getMaximumVisibleBox(frustum, &bbox, TRUE);

	//@todo lorenzen sez: put these in registers for sure
	Real bcX = bbox.Center.X;
	Real bcY = bbox.Center.Y;
	Real bcZ = bbox.Center.Z;
	Real beX = bbox.Extent.X;
	Real beY = bbox.Extent.Y;
	Real beZ = bbox.Extent.Z;

	unsigned int personalities[MAX_POINTS_PER_GROUP];


	m_fieldParticleCount = 0;

	const Bool drawSmudge = TheSmudgeManager && TheSmudgeManager->getHardwareSupport() && gxGovHeatEffects(TheGlobalData->m_useHeatEffects);	// GeneralsX: S14 look governor (GameClient/GXLookGovernor.h): heat step

	if (drawSmudge)
	{
		TheSmudgeManager->resetDraw();
	}

	// Number of particles/points being rendered.
	UnsignedInt pointCount = 0;

	// GeneralsX: battlefield looks. The smoke's soft shadows go on the ground before any particle is drawn, with the shared
	// buffers while they are still empty. Switched off = one test each.
	const Bool newFire = RemasterNewFire_On();
	if (newFire && s_newFireFrames == nullptr)
		s_newFireFrames = NEW_REF( ShareBufferClass<uint8>, (MAX_POINTS_PER_GROUP, "W3DParticleSystemManager::s_newFireFrames") );
	static_assert((Int)FLAME_POINTS == (Int)MAX_POINTS_PER_GROUP, "a full batch must fit the flamethrower's arrays");
	if (newFire)
	{
		const Matrix3D& cameraTm = rinfo.Camera.Get_Transform();
		const Vector3 cameraRight = cameraTm.Get_X_Vector(), cameraUp = cameraTm.Get_Y_Vector(), cameraEye = cameraTm.Get_Translation();
		RemasterNewFire_FlameBegin(&cameraRight.X, &cameraUp.X, &cameraEye.X, FALSE);	// (this renderer has no soft particles)
	}
	const Bool windDrift = W3DRemasterWindDrift_FrameBegin();
	{
		TextureClass *spotTexture = nullptr;
		const float boxC[3] = { bcX, bcY, bcZ }, boxE[3] = { beX, beY, beZ };
		const Int spots = W3DRemasterSmokeShadow_Fill(boxC, boxE, m_posBuffer->Get_Array(), m_RGBABuffer->Get_Array(), m_sizeBuffer->Get_Array(),
			m_angleBuffer->Get_Array(), MAX_POINTS_PER_GROUP, &spotTexture);
		if (spots > 0 && spotTexture != nullptr)
			W3DRemaster_DrawGroundParticles(spotTexture, ParticleSystemInfo::ALPHA, m_posBuffer->Get_Array(), m_RGBABuffer->Get_Array(),
				m_sizeBuffer->Get_Array(), m_angleBuffer->Get_Array(), (UnsignedInt)spots, true);
	}

	// GeneralsX: Look each particle texture up once per frame, not once per
	// on-screen system. Get_Texture by name allocates, lowercases and walks a hash whose key is four
	// characters of the file name, and a Toxin Tractor fight puts thousands of trail and puddle systems on
	// screen; that lookup was up to 11% of the main thread. The key is the name's text, not its buffer:
	// systems restored from a save each own a copy of the name (ParticleSystem::xfer), so a pointer key
	// would miss for every one of them. The refs held here are released when the pass ends, as the
	// per-system ones were.
	typedef std::unordered_map<AsciiString, RefCountPtr<TextureClass>, rts::hash<AsciiString>, rts::equal_to<AsciiString> > FrameTextureMap;
	FrameTextureMap frameTextures;

	// GeneralsX: Walk only the systems that can hold a particle (in the same order as the
	// full list), not every live system: see ParticleSystemManager::getRenderableSystems.
	const std::vector<ParticleSystem *> &particleSysList = TheParticleSystemManager->getRenderableSystems();
	for( std::vector<ParticleSystem *>::const_iterator it = particleSysList.begin(); it != particleSysList.end(); ++it)
	{
		ParticleSystem *sys = (*it);
		if (!sys) {
			continue;
		}

		// only look at particle/point style systems
		if (sys->isUsingDrawables())
			continue;

		// GeneralsX: battlefield looks (flamethrower): a stream system's shot is noted, also off screen; its jet is drawn after this loop
		Int flameRole = 0;
		Bool flameJet = false;
		if (newFire && sys->isUsingParticles())
		{
			if (RemasterNewFire_KindOf(sys) >= REMASTER_FLAME_KIND_FIRST)
			{
				flameRole = RemasterNewFire_FlameRole(sys);
				flameJet = RemasterNewFire_FlameNote(sys, flameRole);
			}
			else
				flameJet = RemasterNewFire_FlameCovers(sys);
		}

		// TheSuperHackers @performance Mauller 16/08/2026 Skip processing particle system if no particles are in view.
		UnsignedInt particleCount = 0;
		for (Particle* vp = sys->getFirstParticle(); vp; vp = vp->m_systemNext)
		{
			const Coord3D* pos = vp->getPosition();
			const Real psize = vp->getSize();

			//Test if particle is at the screen or terrain edges.
			if (WWMath::Fabs(pos->x - bcX) > (beX + psize) ||
				WWMath::Fabs(pos->y - bcY) > (beY + psize) ||
				WWMath::Fabs(pos->z - bcZ) > (beZ + psize))
			{
				vp->setIsCulled(true);
				continue;
			}

			vp->setIsCulled(false);
			particleCount++;
		}

		// Particle system has no particles on screen
		if (particleCount == 0)
			continue;

		if (flameJet)	// drawn as the jet
		{
			m_onScreenParticleCount += particleCount;
			continue;
		}

		// Handle smudge type particles
		if (sys->isUsingSmudge())
		{
			if (!drawSmudge)
				continue;

			for (Particle *p = sys->getFirstParticle(); p; p = p->m_systemNext)
			{
				if (p->isCulled())
					continue;

				if (Smudge *smudge = TheSmudgeManager->findSmudge(p))
				{
					// The particle is in view. Draw the smudge!
					smudge->m_draw = true;
				}
			}
			continue;
		}

		// TheSuperHackers @performance Ronin/Mauller 09/08/2026 Implement batched rendering for similar particles.
		// Particles with the same properties will now be batched onto a single texture surface before being drawn.
		// If a different particle type appears before the batch is filled, the previous batch will be drawn first.
		const AsciiString &typeName = sys->getParticleTypeName();
		FrameTextureMap::iterator known = frameTextures.find(typeName);
		if (known == frameTextures.end())
		{
			RefCountPtr<TextureClass> looked;
			looked.Assign_No_Add_Ref(W3DDisplay::m_assetManager->Get_Texture(typeName.str()));
			known = frameTextures.insert(std::make_pair(typeName, looked)).first;
		}
		RefCountPtr<TextureClass> texture = known->second;

		// GeneralsX: A VOLUME_PARTICLE system with VolParticleDepth <= 1 skips the volume
		// branch below, so it must batch like plain particles; otherwise its points stayed in the buffer with no
		// batch texture and were flushed untextured under the next system's stale shader. Retail never sets it.
		const Bool canBatch = sys->isUsingParticles() ||
			(sys->isUsingVolumeParticles() && sys->getVolumeParticleDepth() <= DEFAULT_VOLUME_PARTICLE_DEPTH);

		// GeneralsX: battlefield looks (new fire): a fire or fireball system is drawn with our flipbook picture instead of its
		// own; only the picture and the colours change, the particles are the game's.
		Int fireKind = 0;
		if (newFire && canBatch)
		{
			fireKind = RemasterNewFire_KindOf(sys);
			TextureClass *fireTexture = fireKind ? RemasterNewFire_Texture(fireKind) : nullptr;
			if (fireTexture != nullptr)
			{
				fireTexture->Add_Ref();
				texture.Assign_No_Add_Ref(fireTexture);
			}
			else
				fireKind = 0;
		}
		const Bool drifts = windDrift && W3DRemasterWindDrift_SystemDrifts((int)sys->getShaderType(), (int)sys->getPriority(),
			sys->getParticleAlignment() == ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD, sys->isFieldParticle() != FALSE, sys->isUsingParticles() != FALSE);

		const Bool batchDone = finishedBatch(*sys, texture);
		if (!canBatch || batchDone)
		{
			flushParticleBatch(rinfo, pointCount);
		}

		// setup a new particle batch texture if prior batch was flushed.
		if (canBatch && m_batchTexture == nullptr)
		{
			initializeBatch(*sys, texture);
		}

		UnsignedInt startCount = pointCount;

		// build W3D particle buffer
		Vector3 *posArray = m_posBuffer->Get_Array();
		Real *sizeArray = m_sizeBuffer->Get_Array();
		Vector4 *RGBAArray = m_RGBABuffer->Get_Array();
		uint8 *angleArray = m_angleBuffer->Get_Array();
		const Coord3D *pos;
		const RGBColor *color;
		Real psize;



		//set-up all the per-particle
		for (Particle *p = sys->getFirstParticle(); p; p = p->m_systemNext)
		{
			if (p->isCulled())
				continue;

			pos = p->getPosition();
			psize = p->getSize();

			m_fieldParticleCount += ( sys->getPriority() == AREA_EFFECT && sys->isFieldParticle() );

			//@todo lorenzen sez: use pointer arithmetic for these arrays
			personalities[pointCount] = p->getPersonality();

			posArray[pointCount].X = pos->x;
			posArray[pointCount].Y = pos->y;
			posArray[pointCount].Z = pos->z;

			if (drifts)	// GeneralsX: battlefield looks (wind): drawn downwind by its age; the particle itself stays where it is
			{
				const UnsignedInt left = p->getLifetimeLeft();
				const Real age = (p->m_lifetime > left ? (Real)(p->m_lifetime - left) : 0.0f) * (1.0f / (Real)LOGICFRAMES_PER_SECOND);
				Real ox = 0.0f, oy = 0.0f;
				W3DRemasterWindDrift_Offset(pos->x, pos->y, age, &ox, &oy);
				posArray[pointCount].X += ox;
				posArray[pointCount].Y += oy;
			}

			sizeArray[pointCount] = psize;

			color = p->getColor();
			RGBAArray[pointCount].X = color->red;
			RGBAArray[pointCount].Y = color->green;
			RGBAArray[pointCount].Z = color->blue;
			RGBAArray[pointCount].W = p->getAlpha();

			angleArray[pointCount] = (uint8)(p->getAngle() * 255.0f / (2.0f * PI));

			if (flameRole && fireKind >= REMASTER_FLAME_KIND_FIRST)	// the flamethrower's hit, drops, glow and fire wall
			{
				if (!RemasterNewFire_FlameParticle(fireKind, flameRole, p, &posArray[pointCount].X, &sizeArray[pointCount], &RGBAArray[pointCount].X,
					&s_newFireFrames->Get_Array()[pointCount], &angleArray[pointCount], &s_flameAxes[pointCount].X))
					continue;
			}
			else if (fireKind)
				RemasterNewFire_Particle(fireKind, color, p->m_lifetime, p->getLifetimeLeft(), p->getPersonality(),
					&RGBAArray[pointCount].X, &s_newFireFrames->Get_Array()[pointCount], &angleArray[pointCount]);

			if (++pointCount == MAX_POINTS_PER_GROUP)
			{
				if (!canBatch)
				{
					break;
				}

				// TheSuperHackers @info The Buffer is full mid-system so draw what we have and carry on with the SAME system.
				// This prevents particles being dropped. Bank the stats first as the flush resets count to 0.
				m_onScreenParticleCount += (pointCount - startCount);
				flushParticleBatch(rinfo, pointCount);
				initializeBatch(*sys, texture);
				startCount = 0;
			}
		}

		if (pointCount == startCount)
		{
			continue;	//this system has no particles to render
		}

		const UnsignedInt volumeParticleDepth = sys->getVolumeParticleDepth();

		// Handle drawing streak type particles.
		if ( sys->isUsingStreak() && (pointCount >= 2) )
		{
			m_streakLine->Reset_Line();

			m_streakLine->Set_Texture( texture.Peek() );
			switch( sys->getShaderType() )
			{
				case ParticleSystemInfo::ADDITIVE:
					m_streakLine->Set_Shader( ShaderClass::_PresetAdditiveSpriteShader );
					break;
				case ParticleSystemInfo::ALPHA:
					m_streakLine->Set_Shader( ShaderClass::_PresetAlphaSpriteShader );
					break;
				case ParticleSystemInfo::ALPHA_TEST:
					m_streakLine->Set_Shader( ShaderClass::_PresetATestSpriteShader );
					break;
				case ParticleSystemInfo::MULTIPLY:
					m_streakLine->Set_Shader( ShaderClass::_PresetMultiplicativeSpriteShader );
					break;
			}

			//UPDATE THE STREAK'S ARRAYS
			m_streakLine->Set_LocsWidthsColors(
				pointCount,
				m_posBuffer->Get_Array(),
				m_sizeBuffer->Get_Array(),
				m_RGBABuffer->Get_Array(),
				&personalities[0]
				);

			//WWASSERT( m_streakLine->Get_Num_Points() == pointCount );

			// This is the happy place for this!
			RGBAArray[0].X = 0;//eliminates the scissor edge on the trailing edge of the streak
			RGBAArray[0].Y = 0;
			RGBAArray[0].Z = 0;
			RGBAArray[0].W = 0;


			//RENDER STREAK!
			m_streakLine->Render( rinfo );
			m_onScreenParticleCount += (pointCount - startCount);
			pointCount = startCount;
		}
		// Handle lone streak type particles by drawing them as regular particles.
		else if (sys->isUsingStreak() && (pointCount == 1))
		{
			m_onScreenParticleCount += (pointCount - startCount);
			initializeBatch(*sys, texture);
			flushParticleBatch(rinfo, pointCount);
			startCount = 0;
		}
		// Handle volumetric type particle systems.
		else if( sys->isUsingVolumeParticles() && volumeParticleDepth > DEFAULT_VOLUME_PARTICLE_DEPTH )
		{
			m_pointGroup->Set_Texture( texture.Peek() );
			m_pointGroup->Set_Flag( PointGroupClass::TRANSFORM, true );	// transform to screen space

			switch( sys->getShaderType() )
			{
				case ParticleSystemInfo::ADDITIVE:
					m_pointGroup->Set_Shader( ShaderClass::_PresetAdditiveSpriteShader );
					break;
				case ParticleSystemInfo::ALPHA:
					m_pointGroup->Set_Shader( ShaderClass::_PresetAlphaSpriteShader );
					break;
				case ParticleSystemInfo::ALPHA_TEST:
					m_pointGroup->Set_Shader( ShaderClass::_PresetATestSpriteShader );
					break;
				case ParticleSystemInfo::MULTIPLY:
					m_pointGroup->Set_Shader( ShaderClass::_PresetMultiplicativeSpriteShader );
					break;
			}

			/// @todo Use both QUADS and TRIS for particles
			m_pointGroup->Set_Point_Mode( PointGroupClass::QUADS );
			m_pointGroup->Set_Arrays( m_posBuffer, m_RGBABuffer, nullptr, m_sizeBuffer, m_angleBuffer, nullptr, pointCount );
			m_pointGroup->Set_Billboard(sys->getParticleAlignment() == ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD);

			/// @todo Support animated texture particles
			/// @todo lorenzen sez: unimplemented code wastes cpu cycles
			m_pointGroup->Set_Point_Frame( 0 );

			m_pointGroup->RenderVolumeParticle( rinfo, volumeParticleDepth);
			m_onScreenParticleCount += (pointCount - startCount);
			pointCount = startCount;
		}


		/// @todo lorenzen sez: this should be debug only:
		//add particle count to total
		m_onScreenParticleCount += (pointCount - startCount);

	/*
		// draw the wind vector for this particle system on the screen
		UnsignedInt width = TheDisplay->getWidth();
		UnsignedInt height = TheDisplay->getHeight();
		Coord3D worldStart, worldEnd;
		ICoord2D pixelStart, pixelEnd;
		sys->getPosition( &worldStart );
		worldEnd.x = Cos( sys->getWindAngle() ) * 50.0f + worldStart.x;
		worldEnd.y = Sin( sys->getWindAngle() ) * 50.0f + worldStart.y;
		worldEnd.z = worldStart.z;
		TheTacticalView->worldToScreen( &worldStart, &pixelStart );
		TheTacticalView->worldToScreen( &worldEnd, &pixelEnd );
		Color colorStart = GameMakeColor( 255, 255, 255, 255 );
		Color colorEnd = GameMakeColor( 255, 128, 128, 255 );
		TheDisplay->drawLine( pixelStart.x, pixelStart.y, pixelEnd.x, pixelEnd.y, 1.0f, colorStart, colorEnd );
	*/


	}

	// TheSuperHackers @info Flush the last batch if one is pending.
	flushParticleBatch(rinfo, pointCount);

	// GeneralsX: battlefield looks (flamethrower): the jets, all tanks together, one batch per picture
	if (newFire)
	{
		// the ground lit by the fire walls: on the ground, so units stand in front of it
		Int glows = 0;
		TextureClass *glowTexture = RemasterNewFire_FlameGround(MAX_POINTS_PER_GROUP, &m_posBuffer->Get_Array()->X, m_sizeBuffer->Get_Array(),
			&m_RGBABuffer->Get_Array()->X, m_angleBuffer->Get_Array(), &glows);
		if (glows > 0 && glowTexture != nullptr)
		{
			glowTexture->Add_Ref();
			m_batchTexture.Assign_No_Add_Ref(glowTexture);
			m_batchShaderType = ParticleSystemInfo::ADDITIVE;
			m_batchParticleAlignment = ParticleSystemInfo::PARTICLE_ALIGNMENT_XYPLANAR;
			pointCount = (UnsignedInt)glows;
			flushParticleBatch(rinfo, pointCount);
		}

		const Real boxC[3] = { bcX, bcY, bcZ }, boxE[3] = { beX, beY, beZ };
		const Int kinds = REMASTER_FLAME_KIND_END - REMASTER_FLAME_KIND_FIRST;
		for (Int pass = 0; pass < 2 * kinds; ++pass)	// first what is laid on the ground around soldiers
		{
			const Int kind = REMASTER_FLAME_KIND_FIRST + pass % kinds;
			const Bool laid = pass < kinds;
			for (Int first = 0; ; first += MAX_POINTS_PER_GROUP)
			{
				const Int n = RemasterNewFire_FlameJets(kind, laid, first, MAX_POINTS_PER_GROUP, boxC, boxE, &m_posBuffer->Get_Array()->X,
					m_sizeBuffer->Get_Array(), &m_RGBABuffer->Get_Array()->X, s_newFireFrames->Get_Array(), m_angleBuffer->Get_Array(),
					&s_flameAxes->X, &s_flamePlanes->X);
				if (n > 0)
				{
					TextureClass *jetTexture = RemasterNewFire_Texture(kind);
					jetTexture->Add_Ref();
					m_batchTexture.Assign_No_Add_Ref(jetTexture);
					m_batchShaderType = ParticleSystemInfo::ADDITIVE;
					m_batchParticleAlignment = ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD;
					pointCount = (UnsignedInt)n;
					s_flameLaid = laid;
					flushParticleBatch(rinfo, pointCount);
					s_flameLaid = false;
				}
				if (n < MAX_POINTS_PER_GROUP)
					break;
			}
		}
	}

	// GeneralsX: battlefield looks (blowing sand): wisps lying just over the ground near the camera, sliding downwind. Not part
	// of the game's particle lists; drawn with the shared buffers after every batch was flushed.
	if (windDrift)
	{
		TextureClass *sandTexture = nullptr;
		const Matrix3D& camTm = rinfo.Camera.Get_Transform();
		const Vector3 camAt = camTm.Get_Translation();
		const Vector3 camFwd = -camTm.Get_Z_Vector();
		const float cam3[3] = { camAt.X, camAt.Y, camAt.Z }, fwd3[3] = { camFwd.X, camFwd.Y, camFwd.Z };
		const Int n = W3DRemasterWindDrift_FillSand(cam3, fwd3, m_posBuffer->Get_Array(), m_RGBABuffer->Get_Array(), m_sizeBuffer->Get_Array(),
			m_angleBuffer->Get_Array(), MAX_POINTS_PER_GROUP, &sandTexture);
		if (n > 0 && sandTexture != nullptr)
			W3DRemaster_DrawGroundParticles(sandTexture, ParticleSystemInfo::ALPHA, m_posBuffer->Get_Array(), m_RGBABuffer->Get_Array(),
				m_sizeBuffer->Get_Array(), m_angleBuffer->Get_Array(), (UnsignedInt)n, true);
	}

		/// @todo lorenzen sez: this should be debug only:
	TheParticleSystemManager->setOnScreenParticleCount(m_onScreenParticleCount);

	//Draw any particles belonging to weather effects
	if (TheSnowManager)
		((W3DSnowManager *)TheSnowManager)->render(rinfo);

	//Now process screen smudges which are particles that distort the background behind them.
	if(TheSmudgeManager)
	{
		((W3DSmudgeManager *)TheSmudgeManager)->render(rinfo);
	}
}

Bool W3DParticleSystemManager::finishedBatch(const ParticleSystem& system, const RefCountPtr<TextureClass>& texture)
{
	return texture.Peek() != m_batchTexture.Peek() ||
		system.getShaderType() != m_batchShaderType ||
		system.getParticleAlignment() != m_batchParticleAlignment;
}

void W3DParticleSystemManager::initializeBatch(const ParticleSystem& system, const RefCountPtr<TextureClass>& texture)
{
	m_batchTexture = texture;
	m_batchShaderType = system.getShaderType();
	m_batchParticleAlignment = system.getParticleAlignment();
}

void W3DParticleSystemManager::flushParticleBatch(RenderInfoClass& rinfo, UnsignedInt& pointCount)
{
	// GeneralsX: battlefield looks: a batch of flat, ground-aligned particles is laid on the ground (not a fire batch: the grid
	// shows the whole picture, which for a flipbook is all 16 moments at once)
	const Int fireKind = s_newFireFrames != nullptr ? RemasterNewFire_KindOfTexture(m_batchTexture.Peek()) : 0;
	if (pointCount > 0 && !fireKind && m_batchTexture != nullptr && m_batchParticleAlignment != ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD
		&& W3DRemasterGroundParticles_On() && W3DRemaster_DrawGroundParticles(m_batchTexture.Peek(), m_batchShaderType, m_posBuffer->Get_Array(),
			m_RGBABuffer->Get_Array(), m_sizeBuffer->Get_Array(), m_angleBuffer->Get_Array(), pointCount))
	{
		pointCount = 0;
	}

	if (pointCount > 0)
	{
		m_pointGroup->Set_Texture(m_batchTexture.Peek());

		switch (m_batchShaderType)
		{
		case ParticleSystemInfo::ADDITIVE:
			m_pointGroup->Set_Shader(ShaderClass::_PresetAdditiveSpriteShader);
			break;
		case ParticleSystemInfo::ALPHA:
			m_pointGroup->Set_Shader(ShaderClass::_PresetAlphaSpriteShader);
			break;
		case ParticleSystemInfo::ALPHA_TEST:
			m_pointGroup->Set_Shader(ShaderClass::_PresetATestSpriteShader);
			break;
		case ParticleSystemInfo::MULTIPLY:
			m_pointGroup->Set_Shader(ShaderClass::_PresetMultiplicativeSpriteShader);
			break;
		}

		if (fireKind)
		{
			// "glow plus cover": the picture's colour adds light, its alpha covers what is behind; a flipbook moment per particle
			ShaderClass fireShader = ShaderClass::_PresetAlphaSpriteShader;
			fireShader.Set_Src_Blend_Func(ShaderClass::SRCBLEND_ONE);
			m_pointGroup->Set_Shader(fireShader);
			const Bool flame = fireKind >= REMASTER_FLAME_KIND_FIRST;
			m_pointGroup->Set_Frame_Row_Column_Count_Log2(flame ? 3 : 2);
			m_pointGroup->Set_Point_Axes(flame ? s_flameAxes : nullptr);
			m_pointGroup->Set_Point_Planes(s_flameLaid ? s_flamePlanes : nullptr);
			RemasterNewFire_NoteDrawn(fireKind, pointCount);
		}

		m_pointGroup->Set_Flag(PointGroupClass::TRANSFORM, true);
		m_pointGroup->Set_Point_Mode(PointGroupClass::QUADS);
		m_pointGroup->Set_Arrays(m_posBuffer, m_RGBABuffer, nullptr, m_sizeBuffer, m_angleBuffer, fireKind ? s_newFireFrames : nullptr, pointCount);
		m_pointGroup->Set_Billboard(m_batchParticleAlignment == ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD);
		m_pointGroup->Set_Point_Frame(0);
		m_pointGroup->Render(rinfo);
		if (fireKind)
		{
			m_pointGroup->Set_Frame_Row_Column_Count_Log2(0);
			m_pointGroup->Set_Point_Axes(nullptr);
			m_pointGroup->Set_Point_Planes(nullptr);
		}

		pointCount = 0;
	}

	m_batchTexture.Clear();
	m_batchParticleAlignment = ParticleSystemInfo::PARTICLE_ALIGNMENT_BILLBOARD;
	m_batchShaderType = ParticleSystemInfo::INVALID_SHADER;
}
