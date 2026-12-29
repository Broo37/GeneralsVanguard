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

// Toxin and anthrax fields as 3D ground fog (GXHud.ini ToxinFog = 1 fast / 2 fine, 0 = off, the default). Native renderer only: on
// Classic nothing changes. DRAWING ONLY. The old flat puddles stay under the fog.
#pragma once

class ParticleSystem;
class RenderInfoClass;

/// Once per drawn frame, before the particle systems are walked. False = switched off (or Classic): skip the other calls.
bool W3DRemasterGasFog_FrameBegin();
/// Every particle system, on the screen or not.
void W3DRemasterGasFog_System(ParticleSystem* sys);
/// Once the particles are drawn: the fog over them. A no-op unless FrameBegin ran since the last call.
void W3DRemasterGasFog_Draw(RenderInfoClass& rinfo);
/// The device's interface goes with its other D3DPOOL_DEFAULT things (a reset, a new device); asked for again afterwards.
void W3DRemasterGasFog_Release();
