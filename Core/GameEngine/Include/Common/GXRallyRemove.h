// GXRallyRemove.h
// GeneralsX @feature A rally point can be taken away again. Retail can only move one: once a factory has a rally point, every
// new unit walks to it for the rest of the match. Hold Ctrl and give the order click (the button that sets a rally point) on the
// selected building itself: its rally point is gone, and new units stop at the door as they did before one was set. With several
// buildings selected, all of them lose theirs.
// The order is the retail MSG_SET_RALLY_POINT with a third number, REMOVE; no new message type. A mission or an offline skirmish
// only: in a network match the click does what it did, and an order with the number is treated as an ordinary one.
// `RallyRemove = 1` in GXHud.ini: 0 = off, the click does what it did (nothing).
// The click is in CommandXlat.cpp, the order in GameLogicDispatch.cpp.

#pragma once

namespace GXRallyRemove
{

constexpr int REMOVE = -0x4758524D;		///< the order's third number

/// Does this click take the rally point away? `onItself`: the order click is on a building that is selected and the player's own.
constexpr bool clickRemoves( bool switchOn, bool networkMatch, bool ctrl, bool alt, bool shift, bool onItself, bool hasRallyPoint )
{
	return switchOn && !networkMatch && ctrl && !alt && !shift && onItself && hasRallyPoint;
}

/// Is this order a removal? `numbers` is how many arguments the order carries.
constexpr bool orderRemoves( int numbers, int third, bool networkMatch )
{
	return !networkMatch && numbers >= 3 && third == REMOVE;
}

}  // namespace GXRallyRemove
