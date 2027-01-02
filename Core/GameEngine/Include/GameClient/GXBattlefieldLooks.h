// GeneralsX: battlefield looks, ported from Zero Hour Remastered (https://github.com/DoMiNaToRuk2/ZeroHourRemastered-Engine, v1.0.4, 4e8db2b, GPL-3.0, by DoMiNaToR and the 0 Hour
// Remastered contributors): the W3DRemaster*.cpp files and RemasterBattleScars.h. This header is what those files get from
// this engine in place of their own Options.ini fields and log.
//
// One switch per effect in GXHud.ini, each read once per run and again after Options > Battle looks (GXForgetSwitch below):
//   BattleScars=1     lasting scorch marks         BurningWrecks=1  wrecks that char and smoulder
//   Craters=1         craters from big blasts      ShockwaveRings=1 dust ring from big blasts
//   TankDeaths=1      turrets and pieces fly off   HelicopterDust=1 dust under low helicopters
//   WaterWakes=1      wakes and splashes           Rain=0           0 off, 1 some maps (picked by name), 2 every map without snow
//   BetterSnow=1      softer snowflakes            BusierEnemyAI=0  the skirmish AI builds on instead of idling
//   NewFire=1         new flames and fireballs     GlowTracers=1    glowing bullet streaks
//   SmoothFog=2       soft fog edge: 0 off .. 3    GroundDust=1     dust rings follow the ground
//   Wind=1            trees sway, smoke drifts     WindStrength=50  0 .. 100
//   BlowingSand=1     sand or snow on the ground   SmokeShadows=1   soft shadows under smoke
//   CameraShake=1     smooth shake from blasts     CameraShakeStrength=100  0 (none) .. 200
//   Ragdolls=1        killed infantry fall limp    FairEyes=0       enemy units only pick targets their side sees
//   BigBlasts=0       fuel air bombs and MOABs are one 3D cloud (Native renderer only)
//   BigNukes=0        a nuclear missile raises a 3D mushroom (Native renderer only)
//   SmallNukes=0      Nuke Cannon shells and other smaller nukes raise a small one (Native renderer only)
//   FireTrucks=0      a bomb truck, oil derricks and some buildings go up as a rolling 3D fire cloud (Native renderer only)
//   BetterSound=0     fights are heard when zoomed out, more battle sounds at once (GameClient/GXBattleSound.h)
//   ShiftBuild=1      Shift builds more, solo games (Common/GXShiftBuild.h)
// Rain is off unless set: mission copies' names do not tell a desert from a green map. All of them only draw, except BusierEnemyAI (AISkirmishPlayer.cpp) and FairEyes (Common/GXFairEyes.h), which change the simulation.
#pragma once

#include "Lib/BaseType.h"
#include "Common/AsciiString.h"

/// The value of key in GXHud.ini, else fallback. Defined in InGameUI.cpp.
Int gxLooksSetting(const char *key, Int fallback);

/// One "[GXLOOKS] ..." line on stderr (the flight recorder's log).
void gxLooksLog(const char *fmt, ...);

/// Testing aid: the word after name on the command line ("" when it is not there).
AsciiString gxLooksTestArg(const char *name);

/// A kept value of GXHud.ini that the player may change while the game runs (GXLiveSwitch.h). Put one beside the value:
/// it must be one where -1 means "not read yet", and it is set back to that.
struct GXForgetSwitch
{
	Int *value;
	GXForgetSwitch *next;
	explicit GXForgetSwitch( Int *kept );		///< GXLiveSwitch.inl
	static void all();											///< the lines changed: everybody reads again
};
