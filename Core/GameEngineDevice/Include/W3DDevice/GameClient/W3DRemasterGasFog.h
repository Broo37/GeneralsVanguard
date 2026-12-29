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
// Classic nothing changes. DRAWING ONLY. A field's old flat puddles give way to its fog.
#pragma once

class ParticleSystem;
class RenderInfoClass;

/// A new picture begins (W3DParticleSystemManager::queueParticleRender): the next plain pass may draw the fog, once.
void W3DRemasterGasFog_NewFrame();
/// After the ground, the units and the water, before anything see-through: muzzle flashes, blasts and smoke lie over the fog.
void W3DRemasterGasFog_Draw(RenderInfoClass& rinfo);
/// Was the fog drawn in this picture? False = every puddle as always.
bool W3DRemasterGasFog_Drawn();
/// How much of this system is still drawn (0..1): 1 for everything that is not a field's puddles.
float W3DRemasterGasFog_Puddles(ParticleSystem* sys);
/// The device's interface goes with its other D3DPOOL_DEFAULT things (a reset, a new device); asked for again afterwards.
void W3DRemasterGasFog_Release();
