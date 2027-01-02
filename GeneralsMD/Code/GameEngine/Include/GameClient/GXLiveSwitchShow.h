// GXLiveSwitchShow.h
// GeneralsX @feature Options > Battle looks (GXLiveSwitch.h): what the page asks of GXLiveSwitch.inl (InGameUI.cpp).

#pragma once

#include <string>
#include <utility>
#include <vector>

#include "Lib/BaseType.h"

extern Bool gxLiveSwitchesOn();										///< GXHud.ini LiveSwitches: does Options have the button?
extern void gxLiveSwitchRead( Int *picked );			///< GXLiveSwitch::COUNT picks, as the file has them now
extern void gxLiveSwitchSave( const Int *picked );	///< writes what changed; it counts from the next picture on

/// Sets these lines of GXHud.ini, the rest of the file stays as it is. FALSE: it could not be read or written.
extern Bool gxHudReplaceLines( const std::vector< std::pair< std::string, Int > > &lines );
