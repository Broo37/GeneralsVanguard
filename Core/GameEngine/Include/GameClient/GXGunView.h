// GXGunView.h
// GeneralsX @feature The gun in a soldier's hands: what the interface (GXPhotoMode.inl) tells the picture (W3DSoldierGun.cpp).

#pragma once

#include "Common/GameType.h"
#include "GameClient/GXGunRule.h"

struct GXGunView
{
	ObjectID unit;
	GXGunRule::Kind gun;
	Bool aiming;							///< the right button
	Bool scope;								///< ... through a scope
	Real down;								///< the hands go down for a reload (GXGunRule::Now)
	Bool loaded;							///< a rocket is in the tube
	Bool toxic;								///< the tank of the sprayer is green
	Bool moves, kicks;
	Bool still;								///< the battle stands
	Real size;
	UnsignedInt shotFrame;		///< of the soldier's last shot
	UnsignedInt frame;
	Real x, y;								///< its feet, for the pace of the walk
	UnsignedByte sleeve[3], hands[3];
};
