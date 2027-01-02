// GXBuildTabsHooks.h
// GeneralsX: what the build tabs (GXBuildTabs.inl, in InGameUI.cpp) tell the files that place a building and show a tooltip.
// Zero Hour only: Generals has no such HUD.

#pragma once

#include "Lib/BaseType.h"

class CommandButton;
class Object;

/// The name and the badges the bar's own buttons carry, on a picture that is no window (W3DPushButton.cpp).
void gxDrawCommandName( const CommandButton *button, Bool enabled, Int x, Int y, Int w, Int h );

#if RTS_ZEROHOUR
Bool gxTabPlacing();																		///< the building on the cursor came from a tab, not from a selected builder
Object *gxTabBuilder( const Coord3D *spot, Bool queued );	///< the builder that goes to `spot`; null = none (or not from a tab)
void gxTabOrderTo( const Object *builder );							///< the next orders are this one's
void gxTabOrderBack();																	///< and again the selected ones'
Bool gxTabsCoverMouse();																///< the mouse is on the tabs: the buttons behind them show no tooltip
Bool gxCopyBuildingKey();																///< the cheer key on a building: another of it is on the cursor (GXCopyBuilding.inl)
Bool gxCheerOffline();																	///< the cheer works against the computer too (GXHud.ini, CheerOffline)
#else
inline Bool gxTabPlacing() { return FALSE; }
inline Object *gxTabBuilder( const Coord3D *, Bool ) { return nullptr; }
inline void gxTabOrderTo( const Object * ) {}
inline void gxTabOrderBack() {}
inline Bool gxTabsCoverMouse() { return FALSE; }
inline Bool gxCopyBuildingKey() { return FALSE; }
inline Bool gxCheerOffline() { return FALSE; }
#endif
