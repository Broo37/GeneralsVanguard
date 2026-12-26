// GeneralsX: battlefield looks (GameClient/GXBattlefieldLooks.h): ground-aligned particles laid on the drawn ground, from Zero Hour
// Remastered. Also used for the smoke shadows and the blowing sand. Drawing only.
#pragma once

#include "Lib/BaseType.h"
#include "GameClient/ParticleSys.h"

class TextureClass;
class Vector3;
class Vector4;

/// GXHud.ini GroundDust.
Bool W3DRemasterGroundParticles_On();

/// Draws the particles as small grids that follow the ground. FALSE = nothing drawn (draw the classic squares).
Bool W3DRemaster_DrawGroundParticles(TextureClass *texture, ParticleSystemInfo::ParticleShaderType shaderType,
	const Vector3 *pos, const Vector4 *rgba, const Real *sizes, const uint8 *angles, UnsignedInt count, Bool quiet = false);

// W3DRemasterWindDrift.cpp: smoke and dust are drawn a little downwind; blowing sand near the camera.
bool W3DRemasterWindDrift_FrameBegin();
bool W3DRemasterWindDrift_SystemDrifts(int shader, int priority, bool billboard, bool groundAligned, bool plainParticles);
void W3DRemasterWindDrift_Offset(float x, float y, float ageSeconds, float* ox, float* oy);
int W3DRemasterWindDrift_FillSand(const float cam[3], const float fwd[3], Vector3* pos, Vector4* rgba, float* sizes, unsigned char* angles, int maxCount, TextureClass** texture);
void W3DRemasterWindDrift_ReleaseResources();

// W3DRemasterSmokeShadow.cpp: soft smoke shadows on the ground.
int W3DRemasterSmokeShadow_Fill(const float boxCenter[3], const float boxExtent[3], Vector3* pos, Vector4* rgba, float* sizes,
	unsigned char* angles, int maxCount, TextureClass** texture);
