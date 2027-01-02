// GXNeutralMend.h
// GeneralsX @feature Neutral buildings repair themselves (GameLogic/GXNeutralMendRule.h), whoever holds them. Simulation, alike at
// 30 and 60 steps a second. GXHud.ini "NeutralMend = 0": they stay damaged, as before. Nothing of it is in a save.

#pragma once

extern void gxMendUpdate();		///< GameLogic::update, once a frame; it works once a second
extern void gxMendReset();
