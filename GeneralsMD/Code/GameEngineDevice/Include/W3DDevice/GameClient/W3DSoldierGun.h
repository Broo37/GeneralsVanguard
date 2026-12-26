// W3DSoldierGun.h
// GeneralsX @feature Draws the gun in the hands of the soldier the player looks out of (GameClient/GXGunRule.h says which gun
// and how it moves, GXGunModels.h holds the models).

#pragma once

class CameraClass;

/// After the world and everything on it, before the interface. Draws nothing when no gun is wanted.
void W3DSoldierGun_Draw(CameraClass &world);
