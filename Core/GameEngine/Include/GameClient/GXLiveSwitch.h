// GXLiveSwitch.h
// GeneralsX @feature Options > Battle looks: switches of GXHud.ini that the player changes in the game and that count at
// once. Only things that are drawn: no rule of the match, so a replay or a network match is never touched.
// Pure (no engine types): tests/gx/live_switch_test.cpp compiles it alone. The page is GXLiveSwitchPanel.inl
// (OptionsMenu.cpp), the values are read and written in GXLiveSwitch.inl (InGameUI.cpp).
//
//   LiveSwitches = 1    in GXHud.ini, also without the line; 0: Options has no such button.
//
// A new row: one line in ROWS, and a GXForgetSwitch (GXBattlefieldLooks.h) beside the place that keeps its value.
// Names, texts and choices are those of the launcher.

#pragma once

namespace GXLiveSwitch
{

/// In the order of the page, part by part (PARTS below).
enum Setting
{
	NEW_FIRE, BIG_BLASTS, BIG_NUKES, SMALL_NUKES, FIRE_TRUCKS, BATTLE_SCARS, CRATERS, SHOCK_RINGS, TRACERS, SHAKE,
	TANK_DEATHS, WRECKS, RAGDOLLS, WIND, SAND, SMOKE_SHADOWS, GROUND_DUST, ROTOR_DUST, WAKES,
	FOG_EDGE, TOXIN_FOG, SNOW, RAIN,
	AIM_CIRCLES, BUILDER_LINES, AIR_LINES, AIR_MARK, ORDER_LINES,
	FACTORY_PICTURES, CAPTURE_BAR, NEWS_FEED,
	SUBTITLES, SUBTITLES_EVA, SUBTITLE_BOX,
	TIP_CARD, TIP_GIRL, TIP_SIZE,
	COUNT
};

/// A run of rows under each other.
struct Part
{
	Setting first;
	int column;							///< 0 to 2
	int line;								///< how many lines below the top of the page its first row is
	const wchar_t *head;		///< the line above that row; nullptr = it stands beside a part that has one
};
constexpr int PART_COUNT = 7;
constexpr int SCREEN_LINE = 11;		///< the head over the three parts at the bottom
constexpr Part PARTS[PART_COUNT] =
{
	{ NEW_FIRE, 0, 0, L"BLASTS" },
	{ TANK_DEATHS, 1, 0, L"WRECKS AND WIND" },
	{ FOG_EDGE, 2, 0, L"FOG AND WEATHER" },
	{ AIM_CIRCLES, 2, 5, L"LINES ON THE GROUND" },
	{ FACTORY_PICTURES, 0, SCREEN_LINE, L"ON THE SCREEN" },
	{ SUBTITLES, 1, SCREEN_LINE, nullptr },
	{ TIP_CARD, 2, SCREEN_LINE, nullptr },
};

constexpr int MOST_CHOICES = 4;

struct Choice
{
	int value;							///< in GXHud.ini
	const wchar_t *name;
};

struct Row
{
	const char *key;				///< in GXHud.ini
	const wchar_t *label;
	const wchar_t *tip;
	int normal;							///< the value without the line
	Setting needs;					///< greyed out while that one is off; itself = it needs nothing
	int choices;						///< 0 = a box to tick, else how many of `choice` there are
	Choice choice[MOST_CHOICES];
};

constexpr Row ROWS[COUNT] =
{
	{ "NewFire", L"New fire", L"Flames and fireballs roll and burn out instead of being one flat picture.", 1, NEW_FIRE, 0, {} },
	{ "BigBlasts", L"Big 3D explosions", L"Fuel air bombs and the MOAB are one rolling cloud of fire, dust and smoke. Works with the Native renderer only.", 0, BIG_BLASTS, 0, {} },
	{ "BigNukes", L"Big 3D nukes", L"The Nuclear Missile raises a rolling 3D mushroom on a stem. Works with the Native renderer only.", 0, BIG_NUKES, 0, {} },
	{ "SmallNukes", L"Small 3D nukes", L"Nuke Cannon shells, nuclear trucks, tanks and reactors raise a small 3D mushroom. Works with the Native renderer only. Some speed when many go off at once.", 0, SMALL_NUKES, 0, {} },
	{ "FireTrucks", L"Fire blasts in 3D", L"The GLA bomb truck, oil derricks and some buildings go up in a rolling 3D fire cloud. Works with the Native renderer only.", 0, FIRE_TRUCKS, 0, {} },
	{ "BattleScars", L"Battle scars", L"Burn marks stay on the ground for 15 minutes.", 1, BATTLE_SCARS, 0, {} },
	{ "Craters", L"Craters", L"Big blasts leave a dent in the ground. For the eye only: units drive over it as before.", 1, CRATERS, 0, {} },
	{ "ShockwaveRings", L"Shockwave rings", L"A ring of dust runs out from big blasts.", 1, SHOCK_RINGS, 0, {} },
	{ "GlowTracers", L"Glowing bullets", L"Tracer bullets are streaks of light.", 1, TRACERS, 0, {} },
	{ "CameraShakeStrength", L"Camera shake", L"How much the screen shakes from a blast near where you look.", 100, SHAKE, 4,
		{ { 0, L"None" }, { 50, L"Less" }, { 100, L"Normal" }, { 200, L"Strong" } } },
	{ "TankDeaths", L"Turrets fly off", L"A tank that blows up throws its turret. Costs some speed.", 1, TANK_DEATHS, 0, {} },
	{ "BurningWrecks", L"Burning wrecks", L"Wrecks burn and glow before they go dark.", 1, WRECKS, 0, {} },
	{ "Ragdolls", L"Limp bodies", L"Shot and blasted infantry fall limp instead of all falling the same way.", 1, RAGDOLLS, 0, {} },

	{ "Wind", L"Wind", L"Trees sway in gusts and smoke drifts, all one way on a map. Costs some speed.", 1, WIND, 0, {} },
	{ "BlowingSand", L"Blowing sand and snow", L"Streaks over the ground on desert and snow maps. Needs Wind.", 1, WIND, 0, {} },
	{ "SmokeShadows", L"Smoke shadows", L"Smoke darkens the ground under it.", 1, SMOKE_SHADOWS, 0, {} },
	{ "GroundDust", L"Dust follows the ground", L"Dust rings lie on hills instead of cutting through them.", 1, GROUND_DUST, 0, {} },
	{ "HelicopterDust", L"Helicopter dust", L"Low helicopters blow dust, or spray over water.", 1, ROTOR_DUST, 0, {} },
	{ "WaterWakes", L"Boat wakes", L"Boats leave wakes, and things that fall in the water splash.", 1, WAKES, 0, {} },
	{ "SmoothFog", L"Round fog edge", L"The edge of the fog of war is a soft curve instead of square steps.", 2, FOG_EDGE, 4,
		{ { 0, L"Off" }, { 1, L"A little" }, { 2, L"Medium" }, { 3, L"Soft" } } },
	{ "ToxinFog", L"3D toxin fog", L"Toxin and anthrax on the ground are rolling clouds. Works with the Native renderer only. Costs some speed.", 0, TOXIN_FOG, 3,
		{ { 0, L"Off" }, { 1, L"Fast" }, { 2, L"Fine" } } },
	{ "BetterSnow", L"Better snow", L"Deeper, softer snowfall on maps where it snows. Costs the most speed.", 1, SNOW, 0, {} },
	{ "Rain", L"Rain", L"Rain on maps without snow. Some maps: picked by the map's name, always the same ones.", 0, RAIN, 3,
		{ { 0, L"Off" }, { 1, L"Some maps" }, { 2, L"Every map" } } },

	{ "AimCircles", L"Aim circles", L"The circle under the mouse moves and closes in while you aim Guard, a power or an area weapon.", 1, AIM_CIRCLES, 0, {} },
	{ "BuilderLines", L"Builder lines", L"Dashes in your colour run from each of your builders to the site it is on its way to.", 1, BUILDER_LINES, 0, {} },
	{ "AirLines", L"Aircraft lines", L"A thin line straight down from an aircraft, with a mark on the ground. Selected: yours that are selected and the one under the mouse.", 1, AIR_LINES, 3,
		{ { 0, L"Off" }, { 1, L"Selected" }, { 2, L"All" } } },
	{ "AirLineLook", L"Aircraft mark", L"The shape on the ground under an aircraft. Needs Aircraft lines.", 3, AIR_LINES, 4,
		{ { 3, L"Arrow" }, { 1, L"Scope" }, { 2, L"Brackets" }, { 0, L"Ring" } } },
	{ "OrderLines", L"Order lines", L"Dashes along the ground from your selected units to where they go. Green move, orange attack-move, red attack, gold guard.", 1, ORDER_LINES, 0, {} },

	{ "FactoryPictures", L"Pictures over factories", L"Over a factory: what it is making now.", 1, FACTORY_PICTURES, 0, {} },
	{ "CaptureBar", L"Capture bar", L"A building that is being captured shows the time left.", 1, CAPTURE_BAR, 0, {} },
	{ "NewsFeed", L"News feed", L"Every line the game tells you becomes a row with a colour. Off: the plain white lines.", 1, NEWS_FEED, 0, {} },

	{ "Subtitles", L"Mission subtitles", L"What the voices in a mission say, at the bottom of the screen.", 0, SUBTITLES, 0, {} },
	{ "SubtitlesEva", L"EVA's words too", L"Her everyday calls as well: unit lost, low power. Needs Mission subtitles.", 0, SUBTITLES, 0, {} },
	{ "SubtitleBox", L"Subtitle box", L"Captions and spoken lines sit on a dark plate with a tag that says who speaks. Off: the bare words.", 1, SUBTITLE_BOX, 0, {} },

	{ "TooltipCard", L"Tooltip cards", L"The tooltip of a unit or a building is a card with bars. Off: lines of text.", 1, TIP_CARD, 0, {} },
	{ "TooltipGirl", L"Her comment on the card", L"Your faction girl says one line about the unit. Needs Tooltip cards.", 1, TIP_CARD, 0, {} },
	{ "TooltipCardSize", L"Card size", L"How big the tooltip card is. Needs Tooltip cards.", 2, TIP_CARD, 4,
		{ { 0, L"Large" }, { 1, L"Tight" }, { 2, L"Compact" }, { 3, L"Small" } } },
};

constexpr bool isBox( int s ) { return ROWS[s].choices == 0; }

/// How many picks the row has: off and on, or its choices.
constexpr int picks( int s ) { return isBox( s ) ? 2 : ROWS[s].choices; }

/// The pick a number of GXHud.ini stands for. A box: any number but 0 is on. Else the choice nearest to it.
inline int pickOf( int s, int value )
{
	if (isBox( s ))
		return value != 0 ? 1 : 0;
	int best = 0;
	long long least = -1;
	for (int i = 0; i < ROWS[s].choices; ++i)
	{
		const long long off = (long long)value - ROWS[s].choice[i].value;
		const long long away = off < 0 ? -off : off;
		if (least < 0 || away < least)
		{
			least = away;
			best = i;
		}
	}
	return best;
}

/// The number that is written for a pick.
constexpr int valueOf( int s, int pick )
{
	return isBox( s ) ? (pick != 0 ? 1 : 0) : ROWS[s].choice[pick < 0 ? 0 : pick >= ROWS[s].choices ? ROWS[s].choices - 1 : pick].value;
}

/// A click on a row with choices: the next one, after the last the first.
constexpr int nextPick( int s, int pick ) { return (pick + 1) % picks( s ); }

/// Does the row do anything now? Not while the one it needs is off.
inline bool counts( int s, const int picked[COUNT] )
{
	return ROWS[s].needs == s || picked[ROWS[s].needs] != 0;
}

}  // namespace GXLiveSwitch
