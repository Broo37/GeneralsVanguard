// GXRepeatBuildShow.h
// GeneralsX @feature Repeat production (Common/GXRepeatBuild.h): the interface's side. The click that switches it, and the
// green mark on the build button of a unit its factory keeps making.

#pragma once

#include "Lib/BaseType.h"

class GameWindow;
class Object;
class ThingTemplate;

/// Is this click on a unit's build button the repeat switch (Alt alone, the setting on, no network match)?
Bool gxRepeatBuildClick();

/// Send the switch for `unit` to the factory the logic has selected, and say what it is now. `repeatsNow`: what the
/// factory does at this moment.
void gxRepeatBuildSend( const ThingTemplate *unit, Bool repeatsNow, Bool say );

/// Does `factory` keep making `unit`?
Bool gxRepeatBuildOf( Object *factory, const ThingTemplate *unit );

/// Is `button` a build button of the command bar whose unit the shown factory keeps making?
Bool gxRepeatBuildMarks( GameWindow *button );

/// The mark, over a button's picture at x, y, w, h (W3DPushButton.cpp; the build tabs draw the same one).
void gxDrawRepeatMark( Int x, Int y, Int w, Int h );
