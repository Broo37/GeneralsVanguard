// GXGunRule.h
// GeneralsX @feature The gun in a soldier's hands: which one it is and how it moves in the picture. Own code and own models
// (GXGunModels.h); the wish for them came from woshibide's first-person build of GeneralsX.
// Pure (no engine types): ci/gxgunrule_test.cpp compiles it alone.

#pragma once

#include <cmath>

namespace GXGunRule
{

enum Kind { NONE, CARBINE, AK, MACHINEGUN, MINIGUN, SNIPER, LAUNCHER, SPRAYER, LASER, SHOTGUN, PISTOL, BOTTLE, KIND_COUNT };

enum Harm { HARM_OTHER, HARM_FLAME, HARM_POISON, HARM_MISSILE, HARM_BEAM, HARM_NOTHING };

/// A mod can name its weapons as it likes: the names decide where they speak, the numbers where they do not.
struct Facts
{
	const char *soldier;		///< the names of the soldier, its weapon and what that shoots ("" = nothing)
	const char *weapon;
	const char *projectile;
	bool laser;
	Harm harm;
	float range;
	int clip;
};

inline char lowered( char c ) { return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c; }

/// Is one of the words (small letters, a space between them) in the name?
inline bool has( const char *name, const char *words )
{
	while (*words != 0)
	{
		int length = 0;
		while (words[length] != 0 && words[length] != ' ')
			++length;
		for (const char *from = name; *from != 0; ++from)
		{
			int i = 0;
			while (i < length && from[i] != 0 && lowered( from[i] ) == words[i])
				++i;
			if (i == length)
				return true;
		}
		words += length;
		if (*words == ' ')
			++words;
	}
	return false;
}

inline Kind kindOf( const Facts &f )
{
	if (f.weapon[0] == 0 || f.range <= 20.0f || f.harm == HARM_NOTHING)
		return NONE;			// a hammer, a mine hook, a bomb round the belly, a spotter
	if (has( f.weapon, "pistol handgun deserteagle" ))
		return PISTOL;
	if (has( f.weapon, "molotov dynamite mobrockp grenadier" ))
		return BOTTLE;
	if (f.laser || (f.harm == HARM_BEAM && !has( f.projectile, "missile rocket" )))
		return LASER;
	if (f.harm == HARM_FLAME || f.harm == HARM_POISON || has( f.projectile, "flame stream" ))
		return SPRAYER;
	if (has( f.weapon, "minigun gattling gatling" ))
		return MINIGUN;
	if (has( f.weapon, "shotgun buckshot" ) || has( f.projectile, "shotgun" ))
		return SHOTGUN;
	if (has( f.weapon, "cannon mortar rocket missile bazooka launcher" ) || (f.harm == HARM_MISSILE && f.projectile[0] != 0)
		|| has( f.projectile, "missile rocket bazooka grenade shell recoilless" ))
		return LAUNCHER;
	if (has( f.weapon, "sniper sharpshooter" ) || f.range >= 225.0f)
		return SNIPER;
	if (has( f.weapon, "rpdmachine lightmachine heavymachine" ) || f.clip >= 50)
		return MACHINEGUN;
	return has( f.soldier, "gla china" ) || has( f.weapon, "gla china rebel redguard ak47 conscript" ) ? AK : CARBINE;
}

inline bool showsFire( Kind k ) { return k != NONE && k != SPRAYER && k != BOTTLE; }

/// The lens of the right button, in radians.
inline float closerLens( Kind k ) { return k == SNIPER ? 0.262f : 0.611f; }		// 15 and 35 degrees

/// What happens this picture.
struct Now
{
	float seconds;
	float pace;						///< 0 stands .. 1 runs
	float turnLeft, turnUp;	///< of the picture since the last one, radians
	bool aiming;
	float down;						///< how far the hands go down: DIP for a reload, 1 for the next bottle, 0 when it is ready
	bool shot;						///< one went off since the last picture
	bool moves, kicks;		///< the settings
};

struct Hold
{
	float aim = 0.0f;			///< 0 at the hip, 1 in front of the eye
	float low = 1.0f;			///< 1 = out of the picture: it comes up at the start
	float kick = 0.0f;
	float swingLeft = 0.0f, swingUp = 0.0f;
	float walk = 0.0f, pace = 0.0f;
	float spin = 0.0f, spinning = 0.0f;
	float fire = 0.0f;
	float sinceShot = 10.0f;
};

inline float eased( float seconds, float rate ) { return 1.0f - std::exp( -seconds * rate ); }
inline float within( float v, float limit ) { return v < -limit ? -limit : v > limit ? limit : v; }

constexpr float DIP = 0.15f;							///< short clips are the rule: the gun stays in the picture
constexpr float SWING_LIMIT = 1.0f;
constexpr float FIRE_SECONDS = 0.05f;
constexpr float FULL_SPIN = 34.0f;			///< radians a second
constexpr float ROUND = 6.2831853f;

inline void step( Hold &h, const Now &n )
{
	const float s = n.seconds;
	h.aim += ((n.aiming && n.down < 0.9f ? 1.0f : 0.0f) - h.aim) * eased( s, 12.0f );
	h.low += (n.down - h.low) * eased( s, n.down > 0.0f ? 7.0f : 9.0f );
	h.sinceShot = n.shot ? 0.0f : h.sinceShot + s;
	h.kick *= std::exp( -s * 13.0f );
	h.fire = h.fire > s ? h.fire - s : 0.0f;
	if (n.shot && n.kicks)
	{
		h.kick = h.kick + 1.0f > 1.6f ? 1.6f : h.kick + 1.0f;
		h.fire = FIRE_SECONDS;
	}
	h.spinning += ((h.sinceShot < 0.4f ? 1.0f : 0.0f) - h.spinning) * eased( s, h.sinceShot < 0.4f ? 16.0f : 2.5f );
	h.spin = std::fmod( h.spin + h.spinning * FULL_SPIN * s, ROUND );
	if (n.moves)
	{
		const float back = std::exp( -s * 9.0f );
		h.swingLeft = within( h.swingLeft * back + n.turnLeft * 6.0f, SWING_LIMIT );
		h.swingUp = within( h.swingUp * back + n.turnUp * 6.0f, SWING_LIMIT );
		h.pace += (n.pace - h.pace) * eased( s, 8.0f );
		h.walk = std::fmod( h.walk + (4.0f + 7.0f * h.pace) * s, ROUND );
	}
	else
		h.swingLeft = h.swingUp = h.pace = 0.0f;
}

/// Where the gun is now: from the eye, ahead, left and up (cm), and turned (radians).
struct Place { float ahead, left, up, yaw, nose, roll; };

inline Place placeOf( const Hold &h, const float hip[3], const float aim[3], float kickSize, float size )
{
	const float a = h.aim * h.aim * (3.0f - 2.0f * h.aim), loose = 1.0f - 0.85f * a, closer = size > 0.1f ? 1.0f / size : 1.0f;
	Place p;
	p.ahead = hip[0] * closer * (1.0f - a) + aim[0] * a;
	p.left = hip[1] * closer * (1.0f - a) + aim[1] * a;
	p.up = hip[2] * closer * (1.0f - a) + aim[2] * a;
	p.yaw = 0.045f * (1.0f - a);
	p.nose = 0.0f;
	p.roll = 0.0f;

	p.ahead -= h.kick * kickSize * 1.5f;
	p.nose += h.kick * kickSize * 0.022f * (1.0f - 0.7f * a);
	const float low = h.low * (1.0f - 0.55f * a);
	p.up -= low * 20.0f;
	p.nose -= low * 0.35f;
	p.roll += low * 0.45f;
	// it stays behind when the head turns
	p.left -= h.swingLeft * 1.6f * loose;
	p.up -= h.swingUp * 1.2f * loose;
	p.yaw -= h.swingLeft * 0.05f * loose;
	p.nose -= h.swingUp * 0.04f * loose;
	// a step to the left, a step to the right, lowest in the middle of each
	p.left += std::sin( h.walk ) * 0.7f * h.pace * loose;
	p.up -= (0.5f + 0.5f * std::cos( 2.0f * h.walk )) * 0.6f * h.pace * loose;
	p.roll += std::sin( h.walk ) * 0.02f * h.pace * loose;
	return p;
}

}  // namespace GXGunRule
