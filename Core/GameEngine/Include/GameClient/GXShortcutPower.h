// Copyright 2026 GeneralsX contributors
// SPDX-License-Identifier: GPL-3.0-or-later
//
// GeneralsX: which object a special power shortcut button fires from.
//
// Player::findMostReadyShortcutSpecialPowerOfType matches the SpecialPowerType (Enum), and several powers may share one.
// An object with only another power of that type could then be picked: its button showed no countdown, and the order was
// refused, because the simulation looks the module up by template (Object::getSpecialPowerModule). These match the
// template too. They only read the simulation, and the order still carries the source object's id.

#pragma once

#include "Lib/BaseType.h"

class Object;
class Player;
class SpecialPowerTemplate;

/// The player's object that has exactly this power and is ready first (a disabled one only as a last resort), or null.
Object *gxFindShortcutPowerSource( const Player *player, const SpecialPowerTemplate *power );

/// How many of the player's objects have exactly this power ready now. A shared and synced power counts once.
Int gxCountReadyShortcutPowers( const Player *player, const SpecialPowerTemplate *power );
