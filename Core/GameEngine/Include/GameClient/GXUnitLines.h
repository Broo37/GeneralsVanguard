// GeneralsX: three thin lines on the map that say where things are and where they go. This header has their rules and their
// shape; W3DDevice/GameClient/GXUnitLineDraw.h finds the units and draws.
//
//   BUILDER  dashes from a builder to the site it is on its way to, arched over what stands between; gone once it builds there
//   AIR      straight down from an aircraft to the ground or water under it, with a mark there: AirLineLook = 0 a plain ring,
//            1 scope (a broken ring that turns, with a cross), 2 brackets (a locked square), 3 arrow (where it is heading), the usual one
//   ORDER    dashes along the ground from a selected unit to where its order takes it, coloured by the order
//
// The idea of the builder's and the order's lines is from Zero Hour Reforged (olcayseygan, GPL-3.0). The code is our own.
//
// GXHud.ini: BuilderLines = 0|1, AirLines = 0 off | 1 selected and under the mouse | 2 all you can see, OrderLines = 0|1.
// Display only. Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <math.h>
#include <vector>

namespace GXUnitLines
{

typedef unsigned int Colour;			///< 0xAARRGGBB

enum { AIR_OFF, AIR_SELECTED, AIR_ALL };
enum { LOOK_PLAIN, LOOK_SCOPE, LOOK_BRACKETS, LOOK_ARROW, LOOKS };
enum { MAX_LINES = 120 };					///< of one kind: more than that says nothing any more

enum Order { ORDER_NONE, ORDER_MOVE, ORDER_ATTACK, ORDER_ATTACK_MOVE, ORDER_GUARD, ORDER_ENTER };

inline Colour orderColour( Order order )
{
	switch( order )
	{
		case ORDER_MOVE:				return 0xFF5CF06Eu;		// green
		case ORDER_ATTACK:			return 0xFFFF4A3Cu;		// red
		case ORDER_ATTACK_MOVE:	return 0xFFFF9A2Eu;		// orange
		case ORDER_GUARD:				return 0xFFFFC43Cu;		// gold, as the guard circle
		case ORDER_ENTER:				return 0xFF55B8FFu;		// blue: getting in, docking, repairs
		default:								return 0u;
	}
}

inline int airLook( int setting ) { return setting < 0 || setting >= LOOKS ? (int)LOOK_ARROW : setting; }
inline int airMode( int setting ) { return setting <= 0 ? AIR_OFF : setting >= 2 ? AIR_ALL : AIR_SELECTED; }

struct Point
{
	float x, y, z;
};

inline Point point( float x, float y, float z ) { const Point p = { x, y, z }; return p; }
inline Point mix( const Point &a, const Point &b, float t ) { return point( a.x + ( b.x - a.x ) * t, a.y + ( b.y - a.y ) * t, a.z + ( b.z - a.z ) * t ); }
inline float flatLength( const Point &a, const Point &b ) { return sqrtf( ( b.x - a.x ) * ( b.x - a.x ) + ( b.y - a.y ) * ( b.y - a.y ) ); }
inline float length( const Point &a, const Point &b )
{
	return sqrtf( ( b.x - a.x ) * ( b.x - a.x ) + ( b.y - a.y ) * ( b.y - a.y ) + ( b.z - a.z ) * ( b.z - a.z ) );
}

/// How strong each line is when `count` are shown: a big group must not paint the map.
inline float crowdAlpha( int count )
{
	if( count <= 10 )
		return 1.0f;
	const float a = 1.0f - (float)( count - 10 ) * 0.012f;
	return a < 0.45f ? 0.45f : a;
}

inline Colour fade( Colour c, float by )
{
	const float a = (float)( c >> 24 ) * ( by < 0.0f ? 0.0f : by > 1.0f ? 1.0f : by );
	return ( (unsigned)( a + 0.5f ) << 24 ) | ( c & 0xFFFFFFu );
}

/// A player's colour light enough for a thin line: a dark blue or a deep red is mixed with white until it reads on dark ground.
inline Colour clear( Colour c )
{
	const float r = (float)( c >> 16 & 255u ), g = (float)( c >> 8 & 255u ), b = (float)( c & 255u );
	const float light = 0.3f * r + 0.59f * g + 0.11f * b, wanted = 130.0f;
	if( light >= wanted )
		return c;
	const float t = ( wanted - light ) / ( 255.0f - light );
	const unsigned x = (unsigned)( r + ( 255.0f - r ) * t ), y = (unsigned)( g + ( 255.0f - g ) * t ), z = (unsigned)( b + ( 255.0f - b ) * t );
	return ( c & 0xFF000000u ) | x << 16 | y << 8 | z;
}

/// Half the width of a line `away` from the eye, in map feet: about the same on the screen at every zoom, never fat up close.
inline float halfWidth( float away )
{
	const float w = away * 0.0012f;
	return w < 0.3f ? 0.3f : w > 2.4f ? 2.4f : w;
}

/// One dash and the gap after it, in map feet, for a camera this far away.
inline float dashStep( float away )
{
	const float s = away * 0.045f;
	return s < 10.0f ? 10.0f : s > 40.0f ? 40.0f : s;
}

const float DASH_PART = 0.6f;			///< of a step is drawn
const float FLOW = 0.9f;					///< steps the dashes go forward in a second

/// Where the dashes stand now, 0 to 1 of a step. The clock may be any size.
inline float flowAt( unsigned ms )
{
	const unsigned turn = (unsigned)( 1000.0f / FLOW );
	return (float)( ms % turn ) / (float)turn;
}

/// How high the builder's line rises over its two ends.
inline float archHeight( float flat )
{
	const float h = flat * 0.16f;
	return h < 8.0f ? 8.0f : h > 70.0f ? 70.0f : h;
}

/// The points of an arch from a to b.
inline void arch( std::vector<Point> &out, const Point &a, const Point &b )
{
	const float flat = flatLength( a, b );
	const float high = archHeight( flat );
	int parts = (int)( flat / 12.0f );
	parts = parts < 12 ? 12 : parts > 64 ? 64 : parts;
	for( int i = 0; i <= parts; ++i )
	{
		const float t = (float)i / (float)parts;
		Point p = mix( a, b, t );
		p.z += 4.0f * high * t * ( 1.0f - t );
		out.push_back( p );
	}
}

/// The points from a to b laid on the ground, which `ground( x, y )` gives. a itself only when asked: the second leg of a way
/// starts where the first one ended.
template<class Ground>
inline void lay( std::vector<Point> &out, const Point &a, const Point &b, float lift, bool withFirst, Ground ground )
{
	const float flat = flatLength( a, b );
	int parts = (int)( flat / 10.0f ) + 1;
	parts = parts > 200 ? 200 : parts;
	for( int i = withFirst ? 0 : 1; i <= parts; ++i )
	{
		Point p = mix( a, b, (float)i / (float)parts );
		p.z = ground( p.x, p.y ) + lift;
		out.push_back( p );
	}
}

/// The heights the lines lie on, kept in squares of 10 map feet: asking the map for the water and the bridges at every point of
/// every line in every picture is dear. A square is asked again after some seconds (a bridge may fall), not all in one picture.
class Heights
{
public:
	enum { SQUARE = 10, KEEP_MS = 4000, MOST = 1200 };

	/// The map's far corner. Another size forgets everything.
	void size( float x, float y )
	{
		const int w = side( x ), h = side( y );
		if( w == m_wide && h == m_high )
			return;
		m_wide = w;
		m_high = h;
		forget();
	}

	void forget( void ) { m_squares.assign( (size_t)m_wide * (size_t)m_high, Square() ); }

	/// The height at a spot, between the four corners round it. `ask( x, y )` gives the real one.
	template<class Ask>
	float at( float x, float y, unsigned now, Ask ask )
	{
		if( m_squares.empty() )
			return ask( x, y );
		const float fx = within( x / (float)SQUARE, m_wide ), fy = within( y / (float)SQUARE, m_high );
		const int ix = (int)fx, iy = (int)fy;
		const float tx = fx - (float)ix, ty = fy - (float)iy;
		const float low = corner( ix, iy, now, ask ) * ( 1.0f - tx ) + corner( ix + 1, iy, now, ask ) * tx;
		const float high = corner( ix, iy + 1, now, ask ) * ( 1.0f - tx ) + corner( ix + 1, iy + 1, now, ask ) * tx;
		return low * ( 1.0f - ty ) + high * ty;
	}

private:
	struct Square
	{
		float z = 0.0f;
		unsigned until = 0u;
		bool known = false;
	};

	static int side( float feet )
	{
		const int n = (int)( feet / (float)SQUARE ) + 2;
		return n < 2 ? 2 : n > (int)MOST ? (int)MOST : n;
	}

	static float within( float v, int n ) { const float top = (float)( n - 1 ) - 0.001f; return v < 0.0f ? 0.0f : v > top ? top : v; }

	template<class Ask>
	float corner( int ix, int iy, unsigned now, Ask ask )
	{
		const size_t i = (size_t)iy * (size_t)m_wide + (size_t)ix;
		Square &s = m_squares[i];
		if( !s.known || (int)( now - s.until ) >= 0 )
		{
			s.z = ask( (float)( ix * SQUARE ), (float)( iy * SQUARE ) );
			s.until = now + KEEP_MS + (unsigned)( i * 37u % KEEP_MS );
			s.known = true;
		}
		return s.z;
	}

	std::vector<Square> m_squares;
	int m_wide = 0, m_high = 0;
};

/// The orders' lines drawn so far. In a big group most lines run side by side to nearly the same spot: one of them says it.
class Drawn
{
public:
	explicit Drawn( int selected ) : m_near( selected <= 12 ? 0.0f : selected <= 30 ? 30.0f : 60.0f ) { }

	/// TRUE, and remembered, when this line says something new.
	bool isNew( Order order, const Point &from, const Point &to )
	{
		if( m_near > 0.0f )
			for( size_t i = 0; i < m_lines.size(); ++i )
				if( m_lines[i].order == order && flatLength( m_lines[i].to, to ) < m_near && flatLength( m_lines[i].from, from ) < 250.0f )
					return false;
		const Line line = { order, from, to };
		m_lines.push_back( line );
		return true;
	}

private:
	struct Line
	{
		Order order;
		Point from, to;
	};
	std::vector<Line> m_lines;
	float m_near;
};

struct Vert
{
	float x, y, z, across;
	Colour colour;
};

typedef std::vector<Vert> Verts;

/// Turns ways into flat strips that face the eye, four corners each: a dark one under, the coloured one over.
class Builder
{
public:
	Builder( Verts &out, const Point &eye ) : m_out( out ), m_eye( eye ) { }

	/// A whole line along the way.
	void line( const std::vector<Point> &way, Colour colour )
	{
		shade( colour );
		for( size_t i = 0; i + 1 < way.size(); ++i )
			strip( way[i], way[i + 1], m_dark, 1.7f );
		for( size_t i = 0; i + 1 < way.size(); ++i )
			strip( way[i], way[i + 1], colour, 1.0f );
	}

	/// Dashes along the way, moving to its end. `flow` is flowAt().
	void dashes( const std::vector<Point> &way, float step, float flow, Colour colour )
	{
		shade( colour );
		dashed( way, step, flow, m_dark, 1.7f );
		dashed( way, step, flow, colour, 1.0f );
	}

	/// A small flat ring.
	void ring( const Point &at, float radius, Colour colour )
	{
		enum { PARTS = 20 };
		std::vector<Point> way;
		for( int i = 0; i <= PARTS; ++i )
		{
			const float a = 6.2831853f * (float)i / (float)PARTS;
			way.push_back( point( at.x + radius * cosf( a ), at.y + radius * sinf( a ), at.z ) );
		}
		line( way, colour );
	}

	/// The mark of an aircraft: its line from `top` down to `foot` and the shape on the ground there, `r` wide, turned to its
	/// `heading`. `turn` is an angle that grows with time. `ground( x, y )` gives the ground, so the shape follows a slope.
	template<class Ground>
	void aircraft( int look, const Point &top, const Point &foot, float r, float heading, float turn, Colour colour, Ground ground )
	{
		const Colour soft = fade( colour, 0.85f ), edge = pale( colour );
		if( look == LOOK_PLAIN )
		{
			straight( top, foot, colour );
			arc( foot, r, 0.0f, TURN, colour, ground );
			return;
		}
		ladder( top, foot, r, soft );
		if( look == LOOK_SCOPE )
		{
			for( int i = 0; i < 4; ++i )
			{
				const float a = turn + TURN * 0.25f * (float)i;
				arc( foot, r, a + 0.28f, a + TURN * 0.25f - 0.28f, colour, ground );
				spoke( foot, a, r * 0.72f, r * 1.3f, colour, ground );
			}
			for( int i = 0; i < 4; ++i )
				spoke( foot, heading + TURN * 0.25f * (float)i, r * 0.1f, r * 0.34f, colour, ground );
		}
		else if( look == LOOK_BRACKETS )
		{
			for( int i = 0; i < 4; ++i )
			{
				const float a = heading + TURN * 0.25f * (float)i;
				const float cx = cosf( a ), cy = sinf( a );
				// the corner at ( 1, 1 ) of the square that looks along a, with a leg along each side
				flat( foot, r * ( cx - cy ), r * ( cy + cx ), r * ( 0.45f * cx - cy ), r * ( 0.45f * cy + cx ), colour, ground );
				flat( foot, r * ( cx - cy ), r * ( cy + cx ), r * ( cx - 0.45f * cy ), r * ( cy + 0.45f * cx ), colour, ground );
				// a small diamond in the middle
				const float bx = -cy, by = cx, s = r * 0.3f;
				flat( foot, s * cx, s * cy, s * bx, s * by, colour, ground );
			}
		}
		else
		{
			const float cx = cosf( heading ), cy = sinf( heading );
			const float nose = r * 1.25f, tail = -r * 0.75f, wing = r * 0.8f, notch = -r * 0.3f;
			const Point tip = on( foot, nose * cx, nose * cy, ground ), back = on( foot, notch * cx, notch * cy, ground );
			const Point left = on( foot, tail * cx - wing * cy, tail * cy + wing * cx, ground );
			const Point right = on( foot, tail * cx + wing * cy, tail * cy - wing * cx, ground );
			const Colour body = fade( colour, 0.6f );
			fill( tip, left, back, body );
			fill( tip, back, right, body );
			straight( tip, left, edge, 1.25f );
			straight( tip, right, edge, 1.25f );
			straight( back, left, edge, 1.25f );
			straight( back, right, edge, 1.25f );
			for( int i = 0; i < 3; ++i )
			{
				// chevrons ahead, each fainter: the way it is heading
				const float at = r * ( 1.75f + 0.6f * (float)i ), behind = at - r * 0.35f, half = r * 0.38f;
				const Colour c = fade( edge, 1.0f - 0.28f * (float)i );
				flat( foot, at * cx, at * cy, behind * cx - half * cy, behind * cy + half * cx, c, ground, 1.25f );
				flat( foot, at * cx, at * cy, behind * cx + half * cy, behind * cy - half * cx, c, ground, 1.25f );
			}
		}
	}

private:
	static constexpr float TURN = 6.2831853f;

	/// Half way to white: the edge of a filled shape.
	static Colour pale( Colour c )
	{
		const unsigned r = ( c >> 16 & 255u ) / 2u + 127u, g = ( c >> 8 & 255u ) / 2u + 127u, b = ( c & 255u ) / 2u + 127u;
		return ( c & 0xFF000000u ) | r << 16 | g << 8 | b;
	}

	template<class Ground>
	static Point on( const Point &mid, float x, float y, Ground ground ) { return point( mid.x + x, mid.y + y, ground( mid.x + x, mid.y + y ) ); }

	/// A filled three-cornered piece: four corners as all the others, the last one twice.
	void fill( const Point &a, const Point &b, const Point &c, Colour colour )
	{
		const Point none = point( 0.0f, 0.0f, 0.0f );
		put( a, none, 0.0f, 0.5f, colour );
		put( b, none, 0.0f, 0.5f, colour );
		put( c, none, 0.0f, 0.5f, colour );
		put( c, none, 0.0f, 0.5f, colour );
	}

	void straight( const Point &a, const Point &b, Colour colour, float wide = 1.0f )
	{
		shade( colour );
		strip( a, b, m_dark, 1.7f * wide );
		strip( a, b, colour, wide );
	}

	/// A straight piece on the ground, given from the middle of the mark.
	template<class Ground>
	void flat( const Point &mid, float ax, float ay, float bx, float by, Colour colour, Ground ground, float wide = 1.0f )
	{
		straight( point( mid.x + ax, mid.y + ay, ground( mid.x + ax, mid.y + ay ) ), point( mid.x + bx, mid.y + by, ground( mid.x + bx, mid.y + by ) ), colour, wide );
	}

	template<class Ground>
	void spoke( const Point &mid, float angle, float from, float to, Colour colour, Ground ground )
	{
		flat( mid, from * cosf( angle ), from * sinf( angle ), to * cosf( angle ), to * sinf( angle ), colour, ground );
	}

	template<class Ground>
	void arc( const Point &mid, float r, float from, float to, Colour colour, Ground ground )
	{
		const int parts = 2 + (int)( ( to - from ) * 3.0f );
		for( int i = 0; i < parts; ++i )
		{
			const float a = from + ( to - from ) * (float)i / (float)parts, b = from + ( to - from ) * (float)( i + 1 ) / (float)parts;
			flat( mid, r * cosf( a ), r * sinf( a ), r * cosf( b ), r * sinf( b ), colour, ground );
		}
	}

	/// The line down, as the scale of a height meter: a step every 20 feet, every third one wider.
	void ladder( const Point &top, const Point &foot, float r, Colour colour )
	{
		straight( top, foot, colour );
		const float high = top.z - foot.z;
		const float ex = m_eye.x - foot.x, ey = m_eye.y - foot.y, far2 = sqrtf( ex * ex + ey * ey );
		if( far2 < 0.01f )
			return;
		const float sx = -ey / far2, sy = ex / far2;				// across the screen
		for( int i = 1; i < 40 && (float)i * 20.0f < high - 6.0f; ++i )
		{
			const Point p = mix( foot, top, (float)i * 20.0f / high );
			const float half = r * ( i % 3 == 0 ? 0.42f : 0.2f );
			straight( point( p.x - sx * half, p.y - sy * half, p.z ), point( p.x + sx * half, p.y + sy * half, p.z ), colour );
		}
	}

	void shade( Colour colour ) { m_dark = fade( 0x8C000000u, (float)( colour >> 24 ) / 255.0f ); }

	void dashed( const std::vector<Point> &way, float step, float flow, Colour colour, float wide )
	{
		if( step < 1.0f )
			step = 1.0f;
		float done = 0.0f;
		for( size_t i = 0; i + 1 < way.size(); ++i )
		{
			const float len = length( way[i], way[i + 1] );
			if( len <= 0.001f )
				continue;
			// the dashes start at ( n + flow ) * step along the whole way
			for( int n = (int)floorf( done / step - flow ) ; ; ++n )
			{
				const float from = ( (float)n + flow ) * step, to = from + step * DASH_PART;
				if( from >= done + len )
					break;
				const float a = from > done ? from - done : 0.0f, b = to < done + len ? to - done : len;
				if( b > a )
					strip( mix( way[i], way[i + 1], a / len ), mix( way[i], way[i + 1], b / len ), colour, wide );
			}
			done += len;
		}
	}

	void strip( const Point &a, const Point &b, Colour colour, float wide )
	{
		const Point d = point( b.x - a.x, b.y - a.y, b.z - a.z ), mid = mix( a, b, 0.5f );
		const Point e = point( m_eye.x - mid.x, m_eye.y - mid.y, m_eye.z - mid.z );
		Point s = point( d.y * e.z - d.z * e.y, d.z * e.x - d.x * e.z, d.x * e.y - d.y * e.x );
		const float big = sqrtf( s.x * s.x + s.y * s.y + s.z * s.z );
		if( big < 0.0001f )							// right at the eye
			return;
		const float half = halfWidth( sqrtf( e.x * e.x + e.y * e.y + e.z * e.z ) ) * wide / big;
		s = point( s.x * half, s.y * half, s.z * half );
		put( a, s, -1.0f, 0.0f, colour );
		put( a, s, 1.0f, 1.0f, colour );
		put( b, s, 1.0f, 1.0f, colour );
		put( b, s, -1.0f, 0.0f, colour );
	}

	void put( const Point &p, const Point &s, float side, float across, Colour colour )
	{
		const Vert v = { p.x + s.x * side, p.y + s.y * side, p.z + s.z * side, across, colour };
		m_out.push_back( v );
	}

	Verts &m_out;
	Point m_eye;
	Colour m_dark = 0u;
};

}	// namespace GXUnitLines
