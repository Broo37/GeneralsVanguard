// GeneralsX @feature Health bars on damaged units: a unit or building that is damaged shows its health bar without
// being selected or pointed at. The rules only, no engine: tests/gx/health_bars_test.cpp.
//
//   GXHud.ini  HealthBars = 0   only selected units and the one under the mouse, as before
//              HealthBars = 1   also your own damaged units and buildings (without the line)
//              HealthBars = 2   also damaged enemies and allies you can see
//
// Display only: nothing here writes game state.

#pragma once

namespace GXHealthBarsRule
{

enum Mode
{
	OFF = 0,
	MINE = 1,
	EVERYONE = 2
};

inline int mode( int setting )
{
	return setting <= OFF ? OFF : setting >= EVERYONE ? EVERYONE : MINE;
}

/// Does a unit that is neither selected nor under the mouse show its bar?
inline bool shows( int mode, bool mine, bool selectable, float health, float maxHealth )
{
	if( mode == OFF || !selectable || maxHealth <= 0.0f || health <= 0.0f || health >= maxHealth )
		return false;
	return mine || mode == EVERYONE;
}

/// The least size of a bar while the switch is on, for a screen `displayHeight` pixels high: 40 x 6 at 1600.
inline int leastWidth( int displayHeight ) { return displayHeight >= 800 ? displayHeight / 40 : 20; }
inline int leastHeight( int displayHeight ) { const int h = displayHeight / 266; return h < 4 ? 4 : h; }

}

extern int gxHealthBarsMode();		// InGameUI.cpp: the setting, read once a match
