// GXRallyInside.h
// GeneralsX @feature A rally point on a bunker, a building soldiers can garrison, a tunnel or a parked transport: what the
// factory trains walks there and gets in. Who does not fit, or finds it full, waits beside it. Idea from Zero Hour Reforged
// (GPL-3.0, Olcay Seygan, CHANGELOG "Rally points into a garrison"), written anew.
//
// Nothing new is saved or sent: the order is the retail MSG_SET_RALLY_POINT with the exact position of the thing that was
// clicked, and a rally point that lies exactly on such a thing means "get in". A click on the ground never does: inside a
// building it cannot fall, and for a vehicle the two positions must be the same. So a transport takes them as long as it
// stays where it was; once it drove off, its old spot is an ordinary rally point.
//
// The click: with the alternate mouse (orders on the right button) on the thing itself while the factory is selected; with the
// classic mouse through the Rally Point button, since a plain left click there selects the thing.
// Own, allied and neutral things only, a human player's factories only, and not in a network match.
// `RallyInside = 1` in GXHud.ini: 0 = off, a rally point is a spot on the ground as before.
// The rules are here; the engine part is at the end of AIUpdate.cpp's WAYPOINT ENTER block, which does the boarding.

#pragma once

namespace GXRallyInside
{

constexpr float ON_BUILDING = 5.0f;		///< from a building's middle; no ground can be clicked there
constexpr float ON_VEHICLE = 0.1f;			///< a vehicle that only happens to park on a rally point is not meant
constexpr float ARRIVED = 150.0f;				///< beyond the thing's own radius: still "at" it, in a crowd

/// Does a rally point `dx`, `dy` away from the middle of a thing mean the thing?
constexpr bool means( bool building, float dx, float dy )
{
	const float reach = building ? ON_BUILDING : ON_VEHICLE;
	return dx * dx + dy * dy <= reach * reach;
}

/// Did a unit that ended its walk `dx`, `dy` away from the thing walk to it?
constexpr bool arrived( float radius, float dx, float dy )
{
	return dx * dx + dy * dy <= ( radius + ARRIVED ) * ( radius + ARRIVED );
}

}  // namespace GXRallyInside

class Object;
class Player;
struct Coord3D;

/// Is the switch on, in a match on this machine only?
Bool gxRallyInsideOn();
/// Can units of `owner` be sent into this thing by a rally point?
Bool gxIsRallyContainer( const Object *container, const Player *owner );
/// The thing a rally point of `owner` at `pos` means, or nullptr when it is a spot on the ground.
Object *gxRallyContainerAt( const Coord3D *pos, const Player *owner );
/// Tells the player that the new units get into it. Once for an order, also when it went to every factory.
void gxRallyInsideTell( const Object *container );
/// Where the flag of a rally point at `pos` stands: on the roof of the thing it means, else `pos` itself.
const Coord3D *gxRallyFlagSpot( const Coord3D *pos, const Player *owner );
