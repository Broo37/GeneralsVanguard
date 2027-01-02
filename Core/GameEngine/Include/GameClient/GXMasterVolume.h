// GeneralsX: one master volume over music, sounds, voices and movies (Options.ini MasterVolume, 0..100; 100 without the line =
// the sound as it always was). It is the gain of the OpenAL listener, so the game's own volumes keep their values. Heard only.
#pragma once

namespace GXMasterVolumeRule
{

enum { FULL = 100 };

/// What Options.ini says, kept inside 0..100.
inline float percent( float asked )
{
	if( !( asked >= 0.0f ) )		// also "not a number"
		return 0.0f;
	return asked > (float)FULL ? (float)FULL : asked;
}

/// The factor on everything that plays: exactly 1 at 100.
inline float gain( float asked )
{
	return percent( asked ) / (float)FULL;
}

/// The Audio box of the Options screen with one row more: the last row stays where it is, the first one goes up a little (the
/// box has that much room under its title) and the others share the space evenly. `row` 0 = Master ... 3 = Voice.
inline int rowTop( int firstBefore, int last, int row )
{
	const int first = firstBefore - ( last - firstBefore ) / 29;
	return first + ( last - first ) * row / 3;
}

}  // namespace GXMasterVolumeRule
