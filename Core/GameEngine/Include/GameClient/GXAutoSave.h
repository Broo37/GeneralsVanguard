// GXAutoSave.h
// GeneralsX @feature The game saves itself while a mission or an offline skirmish runs, so a lost or crashed match goes on from
// some minutes back. Three slots of its own (AutoSave1.sav to AutoSave3.sav), the oldest is written over: the player's own saves,
// which are numbers, are never touched. They stand in the ordinary Load list. It is the game's own save, taken between two frames
// where the save menu takes one; nothing in the match changes. The code is in GXAutoSave.inl (InGameUI.cpp).
// `AutoSaveMinutes = 5` in GXHud.ini: minutes of play between two saves, 0 = off.

#pragma once

namespace GXAutoSaveRule
{

constexpr int SLOTS = 3;
constexpr int DEFAULT_MINUTES = 5;
constexpr int MOST_MINUTES = 60;

/// What a number in the file means: nothing or less is off, more than an hour is an hour.
constexpr int minutes( int written )
{
	return written <= 0 ? 0 : written > MOST_MINUTES ? MOST_MINUTES : written;
}

struct Now
{
	bool inMatch;				///< a match runs, not the menu's battle, not a map loading
	bool alone;					///< no other people and no replay
	bool paused;				///< or a menu is open: no time goes by, and the player may be saving
	bool inputOff;			///< the map took the controls away
	bool letterbox;			///< a scene plays
	bool movie;					///< a film plays full screen
	bool ending;				///< won or lost, the banner is up: going back to this moment helps nobody
};

constexpr bool canSave( const Now &n )
{
	return n.inMatch && n.alone && !n.paused && !n.inputOff && !n.letterbox && !n.movie && !n.ending;
}

/// Is it time? Counted in ticks of the match, so a pause does not count. A clock that went back belongs to another match.
constexpr bool due( unsigned frame, unsigned last, int everyMinutes, int ticksPerSecond )
{
	return everyMinutes > 0 && frame >= last && frame - last >= (unsigned)everyMinutes * 60u * (unsigned)ticksPerSecond;
}

/// The slot to write: an empty one first, else the oldest. A slot's time is 0 when there is no such file.
inline int pickSlot( const long long (&times)[SLOTS] )
{
	int pick = 0;
	for (int i = 1; i < SLOTS; ++i)
		if (times[i] < times[pick])
			pick = i;
	return pick;
}

}  // namespace GXAutoSaveRule

extern void gxAutoSaveUpdate();		///< once per client update, between two frames
extern void gxAutoSaveReset();		///< the match is over, or another one was loaded
