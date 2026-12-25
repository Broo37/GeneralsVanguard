/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// The moving circle under the mouse while a guard spot, a power or an area weapon is aimed: when it shows, how it moves
// and the pieces it is made of. W3DDevice/GameClient/GXAimRings.h lays the pieces on the ground and draws them.
//
//   AIM      the circle closes in, its ring breathes, the ticks turn slowly, four brackets sway, four arrows go in and out
//   CLICK    the brackets snap in, the ring flashes thick and everything fades
//   HELD     a still, faint ring with the four arrows: the spot that selected units are guarding
//
// The look and its timing follow the ground markers of Zero Hour Reforged (olcayseygan, GPL-3.0). The code is our own
// and none of its pictures are used.
//
// Display only. Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <math.h>
#include <vector>

namespace GXAimCircle
{

typedef unsigned int Colour;		///< 0xAARRGGBB

enum Emblem
{
	EMBLEM_CROSS,							///< a small cross in the middle
	EMBLEM_SHIELD,						///< guarding
	EMBLEM_PICTURE						///< the game's own picture stands in the middle, nothing is drawn for it
};

enum
{
	MAX_SHOTS = 8,
	SAME_AIM_MS = 250,				///< switched off and on again this soon it is the same aiming: the game does that all the time
	LATE_CLICK_MS = 300				///< the order may be sent just after the circle was switched off
};

const Colour GOLD = 0xFFFFC43Cu;
const float PI2 = 6.2831853f;
const float CLOSE_IN = 0.3f;		///< seconds
const float SNAP = 0.22f;
const float FLASH = 0.5f;
const float FADE_AT = 0.7f;
const float FADE = 0.5f;
const float SHOT_LIFE = FADE_AT + FADE;
const float PICTURE_SIZE = 0.42f;		///< the game's picture, of the circle

struct Circle
{
	int kind;
	float x, y, radius;
	Colour colour;
	Emblem emblem;
};

struct Shot
{
	Circle circle;
	unsigned aimedMs, clickMs;
};

struct State
{
	bool enabled;							///< the setting
	bool aiming;							///< a circle is on the mouse
	bool placed;							///< and it has been given a spot
	Circle aim;
	unsigned sinceMs, offMs;
	Shot shots[MAX_SHOTS];
	int shotCount;
};

/// The one state, written by the game's interface and read by the drawing.
inline State &state( void )
{
	static State s_state = {};
	return s_state;
}

inline float clamp01( float v ) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

inline float easeOut( float v )
{
	const float left = 1.0f - clamp01( v );
	return 1.0f - left * left * left;
}

inline float secondsSince( unsigned now, unsigned then )
{
	const int ms = (int)( now - then );		// right across the clock's wrap
	return ms > 0 ? (float)ms * 0.001f : 0.0f;
}

/// A colour bright enough to read on the ground: the same hue, its strongest part lifted to `least`.
inline Colour bright( Colour c, int least = 235 )
{
	int part[3] = { (int)( c >> 16 & 255 ), (int)( c >> 8 & 255 ), (int)( c & 255 ) };
	const int top = part[0] > part[1] ? ( part[0] > part[2] ? part[0] : part[2] ) : ( part[1] > part[2] ? part[1] : part[2] );
	if( top == 0 )
		return 0xFFFFFFFFu;
	if( top < least )
		for( int &p : part )
			p = p * least / top;
	return 0xFF000000u | (unsigned)part[0] << 16 | (unsigned)part[1] << 8 | (unsigned)part[2];
}

/// The generic target pictures are a bare ring or a blot: nothing worth keeping in the middle.
inline bool plainPicture( const char *name )
{
	static const char generic[] = "extarget";
	for( int i = 0; generic[i] != 0; ++i )
	{
		const char c = name[i] >= 'A' && name[i] <= 'Z' ? (char)( name[i] - 'A' + 'a' ) : name[i];
		if( c != generic[i] )
			return false;
	}
	return true;
}

inline void start( State &s, int kind, float radius, Colour colour, Emblem emblem, unsigned now )
{
	const bool same = s.aim.kind == kind && fabsf( s.aim.radius - radius ) < 0.5f
			&& ( s.aiming || ( s.offMs != 0 && now - s.offMs <= SAME_AIM_MS ) );
	if( !same )
	{
		s.sinceMs = now;
		s.placed = false;
	}
	s.aiming = true;
	s.aim.kind = kind;
	s.aim.radius = radius;
	s.aim.colour = colour;
	s.aim.emblem = emblem;
}

inline void moveTo( State &s, float x, float y )
{
	s.aim.x = x;
	s.aim.y = y;
	s.placed = true;
}

inline void stop( State &s, unsigned now )
{
	if( !s.aiming )
		return;
	s.aiming = false;
	s.offMs = now != 0 ? now : 1;
}

inline void expire( State &s, unsigned now )
{
	int kept = 0;
	for( int i = 0; i < s.shotCount; ++i )
		if( secondsSince( now, s.shots[i].clickMs ) < SHOT_LIFE )
			s.shots[kept++] = s.shots[i];
	s.shotCount = kept;
}

inline void addShot( State &s, const Circle &circle, unsigned aimedMs, unsigned now )
{
	if( !s.enabled || circle.radius <= 0.0f )
		return;
	expire( s, now );
	if( s.shotCount >= MAX_SHOTS )
	{
		for( int i = 1; i < s.shotCount; ++i )
			s.shots[i - 1] = s.shots[i];
		--s.shotCount;
	}
	const Shot shot = { circle, aimedMs, now };
	s.shots[s.shotCount++] = shot;
}

/// The order was given where the circle stands. Nothing happens when no circle was being aimed. The aiming ends here:
/// the next circle, even of the same kind, closes in afresh.
inline void land( State &s, unsigned now )
{
	if( !s.placed || !( s.aiming || ( s.offMs != 0 && now - s.offMs <= LATE_CLICK_MS ) ) )
		return;
	addShot( s, s.aim, s.sinceMs, now );
	s.aiming = false;
	s.placed = false;
	s.offMs = 0;
}

inline void clear( State &s )
{
	const bool enabled = s.enabled;
	s = State();
	s.enabled = enabled;
}

/// How everything stands at one moment.
struct Motion
{
	float scale;							///< of the radius
	float flash;							///< 0..1, how thick and bright the ring is
	float ring;								///< how much of each shows, 0..1
	float parts;
	float arrows;
	float turn;								///< of the ticks
	float bracketOut;					///< 1 = apart, 0 = snapped in
	float sway;
	float arrowOut;						///< -1..1
};

/// `aimed`: seconds since aiming began. `clicked`: seconds since the click, below 0 while aiming.
inline Motion motionAt( float aimed, float clicked )
{
	Motion m;
	const bool done = clicked >= 0.0f;
	const float t = done ? aimed - clicked : aimed;		// the turning stops at the click
	const float in = easeOut( aimed / CLOSE_IN );
	const float left = done ? 1.0f - clamp01( ( clicked - FADE_AT ) / FADE ) : 1.0f;
	const float snap = done ? easeOut( clicked / SNAP ) : 0.0f;
	m.scale = 1.15f - 0.15f * in;
	m.flash = done ? clamp01( 1.0f - clicked / FLASH ) : 0.0f;
	m.ring = in * left * ( done ? 0.9f : 0.82f * ( 0.78f + 0.22f * sinf( 7.5f * t ) ) );
	m.parts = in * left;
	m.arrows = in * left;
	m.turn = 0.35f * t;
	m.bracketOut = 1.0f - snap;
	m.sway = 0.09f * sinf( 2.2f * t ) * ( 1.0f - snap );
	m.arrowOut = done ? -m.flash : sinf( 4.0f * t );
	return m;
}

inline Motion heldMotion( void )
{
	const Motion m = { 1.0f, 0.0f, 0.45f, 0.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f };
	return m;
}

/// Four in a row make a quad. `across` runs 0..1 over a line's width, for its soft edge; 0.5 is solid.
struct Vert
{
	float x, y, across;
	Colour colour;
};

typedef std::vector<Vert> Verts;

/// Lays the pieces of one circle, on the flat; `right` is the angle of the screen's right on the ground.
class Builder
{
public:
	Builder( Verts &out, const Circle &c, float right ) : m_out( out ), m_c( c ), m_right( right ), m_dark( false ), m_edge( 0.0f ) { }

	/// Everything twice: a dark edge under it all first, so a pale line reads on pale ground.
	void build( const Motion &m )
	{
		const float u = unit( m_c.radius );
		m_edge = 0.05f * u + 0.5f;
		for( int pass = 0; pass < 2; ++pass )
		{
			m_dark = pass == 0;
			pieces( m, m_c.radius * m.scale, u );
		}
	}

	/// The size the pieces are measured in: with the circle, within bounds.
	static float unit( float radius )
	{
		const float u = radius * 0.088f;
		return u < 4.0f ? 4.0f : u > 20.0f ? 20.0f : u;
	}

private:
	void pieces( const Motion &m, float r, float u )
	{
		const float flat = 0.09f * u + 0.4f;		// a thin line
		arc( r, 0.0f, PI2, flat + 0.3f * u * m.flash, m.ring + ( 1.0f - m.ring ) * 0.5f * m.flash );

		const int ticks = m_c.radius < 60.0f ? 36 : 72;
		for( int i = 0; i < ticks && m.parts > 0.0f; ++i )
		{
			const float a = m.turn + PI2 * (float)i / (float)ticks;
			const float from = r - 0.34f * u;
			const float to = from - ( i % 9 == 0 ? 0.57f : 0.3f ) * u;
			line( from * cosf( a ), from * sinf( a ), to * cosf( a ), to * sinf( a ), flat * 0.8f, 0.8f * m.parts );
		}

		const float out = r + ( 0.34f + 0.51f * m.bracketOut ) * u;
		for( int i = 0; i < 4 && m.parts > 0.0f; ++i )
		{
			const float mid = m_right + PI2 * ( 0.125f + 0.25f * (float)i ) + m.sway;
			arc( out, mid + 0.045f, mid + 0.2f, 0.17f * u + 0.4f, m.parts );
			arc( out, mid - 0.2f, mid - 0.045f, 0.17f * u + 0.4f, m.parts );
		}

		for( int i = 0; i < 4 && m.arrows > 0.0f; ++i )
			arrow( m_right + PI2 * 0.25f * (float)i, r + 0.14f * u * m.arrowOut, 0.4f * u, m.arrows );

		if( m.parts <= 0.0f )
			return;
		if( m_c.emblem == EMBLEM_SHIELD )
			shield( 0.25f * r, flat * 1.3f, 0.9f * m.parts );
		else if( m_c.emblem == EMBLEM_CROSS )
			for( int i = 0; i < 4; ++i )
			{
				const float a = m_right + PI2 * 0.25f * (float)i, c = cosf( a ), s = sinf( a );
				line( 0.04f * r * c, 0.04f * r * s, 0.13f * r * c, 0.13f * r * s, flat * 1.3f, 0.9f * m.parts );
			}
	}

	Colour shade( float alpha ) const
	{
		const Colour a = (Colour)( clamp01( alpha * ( m_dark ? 0.5f : 1.0f ) ) * 255.0f + 0.5f );
		return a << 24 | ( m_dark ? 0u : m_c.colour & 0xFFFFFFu );
	}

	void put( float x, float y, float across, Colour colour )
	{
		const Vert v = { m_c.x + x, m_c.y + y, across, colour };
		m_out.push_back( v );
	}

	void arc( float r, float from, float to, float width, float alpha )
	{
		int steps = (int)( ( to - from ) * r / 10.0f ) + 1;		// a terrain cell at most
		const int least = (int)( ( to - from ) / PI2 * 96.0f ) + 1;
		steps = steps < least ? least : steps > 200 ? 200 : steps;
		if( m_dark )
			width += 2.0f * m_edge;
		const float in = r - 0.5f * width, out = r + 0.5f * width;
		const Colour c = shade( alpha );
		for( int i = 0; i < steps; ++i )
		{
			const float a = from + ( to - from ) * (float)i / (float)steps;
			const float b = from + ( to - from ) * (float)( i + 1 ) / (float)steps;
			put( out * cosf( a ), out * sinf( a ), 0.0f, c );
			put( out * cosf( b ), out * sinf( b ), 0.0f, c );
			put( in * cosf( b ), in * sinf( b ), 1.0f, c );
			put( in * cosf( a ), in * sinf( a ), 1.0f, c );
		}
	}

	void line( float x0, float y0, float x1, float y1, float width, float alpha )
	{
		const float dx = x1 - x0, dy = y1 - y0, len = sqrtf( dx * dx + dy * dy );
		if( len <= 0.001f )
			return;
		if( m_dark )
			width += 2.0f * m_edge;
		const float nx = -dy / len * 0.5f * width, ny = dx / len * 0.5f * width;
		const int steps = (int)( len / 10.0f ) + 1;
		const Colour c = shade( alpha );
		for( int i = 0; i < steps; ++i )
		{
			const float a = (float)i / (float)steps, b = (float)( i + 1 ) / (float)steps;
			put( x0 + dx * a + nx, y0 + dy * a + ny, 0.0f, c );
			put( x0 + dx * b + nx, y0 + dy * b + ny, 0.0f, c );
			put( x0 + dx * b - nx, y0 + dy * b - ny, 1.0f, c );
			put( x0 + dx * a - nx, y0 + dy * a - ny, 1.0f, c );
		}
	}

	/// Points at the middle, half outside the ring and half inside.
	void arrow( float a, float r, float half, float alpha )
	{
		const float c = cosf( a ), s = sinf( a );
		const float wide = half + ( m_dark ? m_edge * 1.5f : 0.0f ), out = r + half + ( m_dark ? m_edge : 0.0f );
		const float tip = r - half - ( m_dark ? m_edge * 2.0f : 0.0f );
		const Colour shadeOf = shade( alpha );
		put( out * c - wide * s, out * s + wide * c, 0.5f, shadeOf );
		put( out * c + wide * s, out * s - wide * c, 0.5f, shadeOf );
		put( tip * c, tip * s, 0.5f, shadeOf );
		put( tip * c, tip * s, 0.5f, shadeOf );
	}

	/// Upright on the screen, with a stroke across it.
	void shield( float size, float width, float alpha )
	{
		static const float U[7] = { -0.42f, 0.42f, 0.42f, 0.30f, 0.0f, -0.30f, -0.42f };
		static const float V[7] = { 0.46f, 0.46f, 0.02f, -0.24f, -0.50f, -0.24f, 0.02f };
		for( int i = 0; i < 7; ++i )
			onScreen( U[i], V[i], U[( i + 1 ) % 7], V[( i + 1 ) % 7], size, width, alpha );
		onScreen( -0.24f, -0.22f, 0.30f, 0.36f, size, width, alpha );
	}

	void onScreen( float u0, float v0, float u1, float v1, float size, float width, float alpha )
	{
		const float c = cosf( m_right ) * size, s = sinf( m_right ) * size;
		line( u0 * c - v0 * s, u0 * s + v0 * c, u1 * c - v1 * s, u1 * s + v1 * c, width, alpha );
	}

	Verts &m_out;
	const Circle &m_c;
	float m_right;
	bool m_dark;
	float m_edge;
};

/// How much of a line shows at `across` its width: full in the middle, soft at both sides.
inline float softEdge( float across )
{
	return clamp01( ( 0.5f - fabsf( across - 0.5f ) ) / 0.22f );
}

/// The circle on the mouse and the clicked ones.
inline void buildState( Verts &out, State &s, float right, unsigned now )
{
	expire( s, now );
	if( !s.enabled )
		return;
	for( int i = 0; i < s.shotCount; ++i )
		Builder( out, s.shots[i].circle, right ).build( motionAt( secondsSince( now, s.shots[i].aimedMs ), secondsSince( now, s.shots[i].clickMs ) ) );
	if( s.aiming && s.placed )
		Builder( out, s.aim, right ).build( motionAt( secondsSince( now, s.sinceMs ), -1.0f ) );
}

}	// namespace GXAimCircle
