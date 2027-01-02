// GXOrderQueue.h
// GeneralsX @feature Orders one after another: an order given with Shift held waits until the units are done with the one before
// (GXHud.ini "OrderQueue = 0" switches it off). Shift + click: go there, then attack that, then guard here.
//
// The order is the ordinary message with TAG as one more argument (the client puts it on, MessageStream.cpp). The simulation takes a
// tagged order off the road, keeps it, and gives it out itself when its units are free (GXOrderQueue.inl, GameLogicDispatch.cpp).
// So a replay plays the same, whatever the switch says there. Never tagged in a network match. Not in a save.
//
// Pure (no engine types): tests/gx/order_queue_test.cpp compiles it alone.
#pragma once

namespace GXOrderQueue
{

enum : int { TAG = 0x47585351 };		///< "GXSQ", the last argument of an order that waits
enum { MOST_PER_UNIT = 12 };				///< orders waiting for one unit

enum Kind
{
	KIND_NONE,			///< not an order that can wait
	KIND_MOVE,			///< over as soon as it is there
	KIND_FIGHT,			///< over when the target is gone
	KIND_GUARD,			///< never over: it holds only as the last one
	KIND_WORK				///< enter, dock, repair
};

inline bool halfFree( int units, int freeOnes )
{
	return units > 0 && freeOnes * 2 >= units;
}

/// How a group stands towards its next order. A group goes on together: all of it is free, or, on a mere walk, most of it is and
/// the rest had its time to catch up (one that is stuck must not hold the others for ever).
inline bool goesOn( int units, int freeOnes, bool restOnlyWalks, unsigned framesSinceHalf, unsigned patience )
{
	if( units <= 0 )
		return false;
	if( freeOnes >= units )
		return true;
	return restOnlyWalks && halfFree( units, freeOnes ) && framesSinceHalf >= patience;
}

/// The list is full for this unit?
inline bool full( int waiting )
{
	return waiting >= MOST_PER_UNIT;
}

}	// namespace GXOrderQueue
