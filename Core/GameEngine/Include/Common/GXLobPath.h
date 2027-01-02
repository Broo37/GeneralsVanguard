// GXLobPath.h
// GeneralsX: the path of a lobbed projectile in a 60-tick build. It is the 30-tick path with the middle of each stretch added,
// so a very fast projectile does not show a lob that the 30-tick game steps over.
// Only arithmetic here, nothing of the engine: tests/gx/lob_path_test.cpp. Used by DumbProjectileBehavior::calcFlightPath.

#pragma once

namespace GXLobPath
{

/// How many 30-tick points stand behind `fineCount` 60-tick points.
inline int gxLobCoarseCount( int fineCount )
{
	return fineCount > 0 ? ( fineCount + 1 ) / 2 : 0;
}

/// Writes `fineCount` points, one per 60-tick step after `start`, from `coarseCount` points, one per 30-tick step after `start`.
/// Fine point 2k+1 is coarse point k, fine point 2k the middle of the stretch that ends there. The last fine point is always the
/// last coarse point, and fine points beyond the coarse ones stay there. `Point` is anything with x, y and z.
template <class Point>
inline void gxLobFinePoints( const Point &start, const Point *coarse, int coarseCount, Point *fine, int fineCount )
{
	if( coarseCount <= 0 )
		return;

	for( int i = 0; i < fineCount; ++i )
	{
		const int k = i / 2;
		if( i == fineCount - 1 || k >= coarseCount )
		{
			fine[i] = coarse[coarseCount - 1];
		}
		else if( i % 2 == 1 )
		{
			fine[i] = coarse[k];
		}
		else
		{
			const Point &from = k > 0 ? coarse[k - 1] : start;
			fine[i].x = ( from.x + coarse[k].x ) * 0.5f;
			fine[i].y = ( from.y + coarse[k].y ) * 0.5f;
			fine[i].z = ( from.z + coarse[k].z ) * 0.5f;
		}
	}
}

/// The whole path when coarse point 0 is the start itself, as BezierSegment::getSegmentPoints gives it: fine point 2k is coarse
/// point k. `coarse` holds gxLobCoarseCount( fineCount ) points. With an even `fineCount` the last two points are both the
/// target: the 30-tick game also stays there for one (longer) tick.
template <class Point>
inline void gxLobFinePath( const Point *coarse, Point *fine, int fineCount )
{
	if( fineCount <= 0 )
		return;

	fine[0] = coarse[0];
	gxLobFinePoints( coarse[0], coarse + 1, gxLobCoarseCount( fineCount ) - 1, fine + 1, fineCount - 1 );
}

}  // namespace GXLobPath
