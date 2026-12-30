// GXSceneSkip.h
// GeneralsX @feature Space skips a scene a mission plays with its own units and camera. The scene is not cut: it runs to its
// end at up to twenty times the speed, so the map's scripts do all they do, and the controls come back where the scene gives
// them back. Client only: more ticks a second, never another tick. The idea is Zero Hour Reforged's (GPL-3.0, olcayseygan);
// this is own code on our fast forward (FramePacer). The code is in GXSceneSkip.inl (InGameUI.cpp).
// `SceneSkip = 0` in GXHud.ini switches it off.

#pragma once

namespace GXSceneSkipRule
{

struct Now
{
	bool inMatch;				///< a match runs, not the menu's battle, not a map loading
	bool alone;					///< no other people and no replay: nobody else's clock is moved
	bool paused;				///< or a menu is open
	bool inputOff;			///< the map took the controls away
	bool letterbox;			///< the black bars are up
	bool movie;					///< a film plays full screen: Esc ends that one
};

/// Both the controls gone and the bars up: a map that only locks the controls for a moment is not a scene.
constexpr bool canSkip( const Now &n )
{
	return n.inMatch && n.alone && !n.paused && n.inputOff && n.letterbox && !n.movie;
}

}  // namespace GXSceneSkipRule

class GameMessageTranslator;

extern Bool gxSceneSkipOn();																///< a scene is being skipped now
extern void gxSceneSkipUpdate();														///< once per client update: ends the skip with its scene
extern void gxSceneSkipReset();															///< the match is over
extern void gxSceneSkipDraw();															///< the words in the corner, over the black bars (W3DDisplay::draw)
extern void gxSceneSkipFree();
extern GameMessageTranslator *gxNewSceneSkipTranslator();
