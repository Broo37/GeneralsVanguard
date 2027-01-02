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

// The fuel air bomb and the MOAB as one rolling cloud of fire, dust and smoke (GXHud.ini BigBlasts = 1; 0 = off, the default), and
// the nuclear missile as a mushroom (BigNukes = 1; 0 = off, the default).
// Native renderer only, drawn by the toxin fog's pass (W3DRemasterGasFog.cpp, GxFogPass.h). DRAWING ONLY: told which effect lists were
// shown, looks at the particle systems while they are drawn; no random numbers, nothing the simulation reads.
#pragma once

class ParticleSystem;
struct GxFogCloud;

/// Is it switched on? Read once a run; the first call starts listening to the effect lists.
bool W3DRemasterBigBlast_On();
/// Every picture: moves the blasts on and writes their clouds (at most room) to out. alive = there is one, drawn or not.
unsigned int W3DRemasterBigBlast_Clouds(GxFogCloud* out, unsigned int room, bool& alive);
/// Were they drawn in this picture? False = the classic particles as always.
void W3DRemasterBigBlast_Drawn(bool drawn);
/// How much of this system to draw, 0..1: 0 = the cloud is drawn instead.
float W3DRemasterBigBlast_Shows(ParticleSystem* sys);
