// GeneralsX: better battle sound (GXHud.ini BetterSound, off without the line; read once per run). Heard only, never simulated.
//
// The game's microphone stands 50 over the ground in the middle of the screen, however high the camera is. From high up the
// screen shows more ground: fights at its edges are faint, those just outside silent.
// With the switch on:
//   - a battle sound counts as near as it would be if the picture were not zoomed out (RemasterZoomedOutAudio's idea, Zero Hour
//     Remastered 6eb47fe4, GPL-3.0, by DoMiNaToR and the 0 Hour Remastered contributors). Theirs moves only sounds that already
//     play; here the "too far away, do not start it" test counts the same way,
//   - sounds that never end by themselves (engines, fires, wind) stay as they were: nearer too, a whole base would hum at once,
//     7 dB louder than before (measured). For the same reason the volume is left alone; theirs takes back half of what zooming
//     out turns down,
//   - twice as many battle sounds may play at once (their d2a0cf52), and half as many again of one kind,
//   - OpenAL Soft's output limiter turns loud moments down smoothly, where the fuller mix would crackle.
// This header knows nothing of the engine: tests/gx/battle_sound_test.cpp.
#pragma once

namespace GXBattleSoundRule
{
	const float CLASSIC_HEIGHT = 300.0f;	///< the camera height over the ground up to which sounds reach as they always did
	const float MOST_NEARER = 3.0f;			///< never more than this many times nearer

	/// How many times nearer a battle sound counts, with the camera this high over the ground it looks at. 1 = as always.
	inline float nearer( float cameraHeight )
	{
		if( !( cameraHeight > CLASSIC_HEIGHT ) )	// also a height that is not a number
			return 1.0f;
		const float times = cameraHeight / CLASSIC_HEIGHT;
		return times > MOST_NEARER ? MOST_NEARER : times;
	}

	/// How many battle sounds may play at once, from the mod's own number.
	inline int voices( int classic )
	{
		if( classic <= 0 )
			return classic;		// none asked for
		const int more = classic * 2;
		if( more < 48 )
			return 48;
		return more > 96 ? ( classic > 96 ? classic : 96 ) : more;
	}

	/// How many of one kind may play at once, from the sound's own Limit. 0 = no limit, 1 = only one on purpose.
	inline int ofOneKind( int limit )
	{
		return limit < 2 ? limit : limit + limit / 2;
	}

	/// Where the sound card hears it: on the same line from the microphone, that many times nearer.
	inline float heardAt( float microphone, float sound, float times )
	{
		return times > 1.0f ? microphone + ( sound - microphone ) / times : sound;
	}
}

/// Is the switch on? Defined in GameAudio.cpp, like the next one.
bool gxBetterSound();

/// How many times nearer a battle sound counts in this frame: 1 with the switch off, and for one that never ends by itself.
float gxSoundNearer( bool endless );
