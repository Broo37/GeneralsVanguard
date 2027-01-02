// GeneralsX: one rally point for all factories (Common/GXRallyAll.h has the rules), the engine side: GXRallyAll.cpp.

#pragma once

#include "Lib/BaseType.h"

class GameMessage;
class Object;

/// The player gives the selected building this rally point. TRUE: Shift is held and every factory was sent it, the
/// selected one too. FALSE: nothing was sent, go on as before.
extern Bool gxRallyAllSend( const Coord3D *pos );

/// Would a click on this thing send every factory's new units into it? Sends nothing.
extern Bool gxRallyAllInto( const Object *container );

/// Logic: this building's order found a path or not. TRUE: the order is one of a lot, so no line and no sound for it.
extern Bool gxRallyAllResult( const Object *obj, const Coord3D *pos, Bool pathFound );

/// Logic: this MSG_SET_RALLY_POINT is done. After the last one of a lot the player is told.
extern void gxRallyAllRan( const GameMessage *msg );
