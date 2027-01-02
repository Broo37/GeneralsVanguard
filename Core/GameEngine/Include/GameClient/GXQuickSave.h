// GXQuickSave.h
// GeneralsX @feature One key saves the match, one key goes back to that save, without the menu. Ctrl+S writes QuickSave.sav, a
// slot of its own next to the automatic saves: the player's numbered saves are never touched, and it stands in the ordinary Load
// list too. Ctrl+L asks once ("press again") and then loads it. A mission or an offline skirmish only, the same moments the
// automatic save may save (GXAutoSave.h); a LAN or online match never. The code is in GXQuickSave.inl (InGameUI.cpp), the keys
// in MetaEvent.cpp (GXQuickSaveKey / GXQuickLoadKey in CommandButtonHotKeys.ini).
// `QuickSave = 1` in GXHud.ini: 0 = off, the two keys are nobody's again.

#pragma once

namespace GXQuickSaveRule
{

constexpr unsigned CONFIRM_MS = 4000;		///< how long "press again" waits

/// Is this press the second one? The clock is the computer's, in milliseconds, and may wrap.
constexpr bool confirmed( bool asked, unsigned nowMs, unsigned askedMs )
{
	return asked && nowMs - askedMs <= CONFIRM_MS;
}

struct LoadNow
{
	bool inMatch;				///< a match runs, not the menu's battle, not a map loading
	bool alone;					///< no other people and no replay
	bool menu;					///< the Esc menu is open: it has its own Load
	bool movie;					///< a film plays full screen
};

/// Going back is allowed in more moments than saving: while paused, in a scene, and after the match is lost.
constexpr bool canLoad( const LoadNow &n )
{
	return n.inMatch && n.alone && !n.menu && !n.movie;
}

}  // namespace GXQuickSaveRule

extern bool gxQuickSaveOn();								///< the switch, read once per match
extern const char *gxQuickSaveKey();				///< the save key was pressed; what it did, for the key trace
extern const char *gxQuickLoadKey();				///< the load key was pressed
extern const char *gxQuickSaveKeyText();		///< "Ctrl+S", empty = no key (MetaEvent.cpp)
extern const char *gxQuickLoadKeyText();		///< "Ctrl+L"
extern void gxQuickSaveUpdate();						///< once per client update, between two frames: a save that was asked for
extern void gxQuickLoadUpdate();						///< once per engine update, before anything else: a load that was asked for
extern void gxQuickSaveReset();							///< the match is over, or another one was loaded
