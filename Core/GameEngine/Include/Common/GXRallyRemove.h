// GXRallyRemove.h
// GeneralsX @feature A rally point can be taken away again. Retail can only move one: once a factory has a rally point, every
// new unit walks to it for the rest of the match. Give the rally point order on the building's own flag (within FLAG_REACH of it):
// the rally point is gone, and new units stop at the door as they did before one was set. With several buildings selected,
// each one whose flag is under the click loses its own; the others get the new point as always.
// The order is the retail MSG_SET_RALLY_POINT with a third number, REMOVE; no new message type. A mission or an offline skirmish
// only: in a network match the click moves the point as it did, and an order with the number is treated as an ordinary one.
// `RallyRemove = 1` in GXHud.ini: 0 = off, the click moves the point as it did.
// The click is in CommandXlat.cpp, the order in GameLogicDispatch.cpp.

#pragma once

namespace GXRallyRemove
{

constexpr int REMOVE = -0x4758524D;		///< the order's third number
constexpr float FLAG_REACH = 14.0f;					///< how close to the flag a click counts as "on it", in map units (a tank is about 20 long)

/// Does this rally point order take the point away? `dx`, `dy`: from the click to the building's rally point.
constexpr bool clickRemoves( bool switchOn, bool networkMatch, bool own, float dx, float dy )
{
	return switchOn && !networkMatch && own && dx * dx + dy * dy <= FLAG_REACH * FLAG_REACH;
}

/// Is this order a removal? `numbers` is how many arguments the order carries.
constexpr bool orderRemoves( int numbers, int third, bool networkMatch )
{
	return !networkMatch && numbers >= 3 && third == REMOVE;
}

}  // namespace GXRallyRemove
