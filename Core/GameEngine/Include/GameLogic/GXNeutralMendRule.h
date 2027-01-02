// GXNeutralMendRule.h
// GeneralsX: a damaged neutral building (GXNeutralRule.h) repairs itself once the shooting stopped. Garrisoned houses that mend
// are an idea of Zero Hour Reforged (olcayseygan, GPL-3.0), written anew.
//
// Here are the rules (pure, tests/gx/neutral_mend_test.cpp); GXNeutralMend.inl (in GameLogic.cpp) asks the game.

#pragma once

namespace GXNeutralMendRule
{
	const int QUIET_SECONDS = 10;					///< this long without a hit first
	const float PER_SECOND = 0.01f;				///< of its full health

	/// `hit`: it was hit at all, last in the frame `hitAt`. `perSecond`: simulation frames a second.
	inline bool quiet( unsigned now, bool hit, unsigned hitAt, unsigned perSecond )
	{
		return !hit || now - hitAt >= (unsigned)QUIET_SECONDS * perSecond;
	}

	/// What it gets back in one second, 0 = nothing to do: whole, or destroyed.
	inline float amount( float health, float most )
	{
		return health <= 0.0f || health >= most ? 0.0f : most * PER_SECOND;
	}
}
