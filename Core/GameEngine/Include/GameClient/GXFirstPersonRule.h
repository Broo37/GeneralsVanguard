// GXFirstPersonRule.h
// GeneralsX @feature The First Person page of the Options screen: its settings, their lines in GXHud.ini and what each needs.
// Pure (no engine types): ci/gxgunrule_test.cpp compiles it alone. The page is GXFirstPersonPanel.inl (OptionsMenu.cpp), the
// values are read and written in GXPhotoMode.inl (InGameUI.cpp).

#pragma once

namespace GXFirstPersonRule
{

/// In the order of the page: the switch for all of it, the left column, the right column, the line of the tanks under both.
enum Setting
{
	ON,
	PLAY, PLAY_AT_ONCE, ALWAYS_RUN, GUN, GUN_MOVES, GUN_KICKS, SCOPE, GUN_SIZE,
	CROSS, HEALTH, HELP, TURNED, CLOSER_STAYS, MOUSE_SPEED, VIEW_WIDTH,
	DRIVE, DRIVE_BEHIND, DRIVE_LOOK,
	COUNT
};
constexpr int RIGHT_COLUMN = CROSS;
constexpr int TANK_LINE = DRIVE;

struct Row
{
	const char *key;				///< in GXHud.ini
	const wchar_t *label;
	const wchar_t *tip;
	int normal, lowest, highest;	///< 0..1 is a box to tick, anything else a slider
	Setting needs;					///< greyed out while that one is off (ON needs nothing)
};

constexpr Row ROWS[COUNT] =
{
	{ "UnitEyes", L"First person", L"Ctrl+E looks out of the eyes of the unit you selected. Off: the key does nothing.", 1, 0, 1, ON },

	{ "PlaySoldier", L"Play the soldier yourself", L"E in a soldier's eyes: walk, jump and shoot with it. Missions, challenges and skirmish.", 1, 0, 1, ON },
	{ "PlaySoldierAtOnce", L"Play at once", L"Ctrl+E on your own soldier starts to play it, without the E.", 0, 0, 1, PLAY },
	{ "SoldierAlwaysRuns", L"Always run", L"The soldier runs, and walks while you hold Shift.", 0, 0, 1, PLAY },
	{ "SoldierGun", L"Gun in the hands", L"The soldier's gun and hands in the picture.", 1, 0, 1, ON },
	{ "SoldierGunMoves", L"Gun moves along", L"The gun swings a little when you walk and turn.", 1, 0, 1, GUN },
	{ "SoldierGunKicks", L"Kick and fire", L"The gun jumps back at every shot, with fire at its end.", 1, 0, 1, GUN },
	{ "SniperScope", L"Sniper scope", L"The right button looks through the scope of a sniper rifle.", 1, 0, 1, GUN },
	{ "SoldierGunSize", L"Size of the gun", L"How much of the picture the gun fills.", 100, 60, 140, GUN },

	{ "SoldierCross", L"Cross in the middle", L"Red: an enemy you can hit. Orange: too far. Green: a friend.", 1, 0, 1, PLAY },
	{ "SoldierHealth", L"Health and shots", L"The soldier's health and the shots left, at the bottom left.", 1, 0, 1, PLAY },
	{ "FirstPersonHelp", L"Help with the keys", L"The keys at the bottom when you begin. H shows them any time.", 1, 0, 1, ON },
	{ "MouseUpsideDown", L"Mouse up looks down", L"Up and down of the mouse are swapped.", 0, 0, 1, ON },
	{ "CloserStays", L"Look closer stays on", L"One click of the right button looks closer, the next one goes back. Off: hold it.", 0, 0, 1, ON },
	{ "FirstPersonMouse", L"Mouse speed", L"How fast the mouse turns your head.", 100, 20, 300, ON },
	{ "FirstPersonWidth", L"Width of the view", L"How many degrees you see from left to right.", 75, 60, 110, ON },

	{ "DriveTanks", L"Drive tanks", L"E in the eyes of a tank or a car: drive it, turn its turret and shoot. Missions, challenges and skirmish.", 1, 0, 1, ON },
	{ "DriveTanksBehind", L"Start behind it", L"You begin behind the tank, not in the commander's seat. The wheel changes it any time.", 0, 0, 1, DRIVE },
	{ "DriveTanksLook", L"Mouse steers", L"W drives where you look, the tank turns there by itself. Off: A and D turn it.", 0, 0, 1, DRIVE },
};

constexpr bool isBox( int s ) { return ROWS[s].lowest == 0 && ROWS[s].highest == 1; }

constexpr int inRange( int s, int value )
{
	return value < ROWS[s].lowest ? ROWS[s].lowest : value > ROWS[s].highest ? ROWS[s].highest : value;
}

/// Does the setting do anything now? Not while one it needs is off.
inline bool counts( int s, const int values[COUNT] )
{
	while (s != ON)
	{
		s = ROWS[s].needs;
		if (values[s] == 0)
			return false;
	}
	return true;
}

}  // namespace GXFirstPersonRule
