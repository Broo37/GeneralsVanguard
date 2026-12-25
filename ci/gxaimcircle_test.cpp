// Compiles GameClient/GXAimCircle.h alone, checks when the aim circle shows and how it moves, and draws a sheet of it
// (aim_sheet.bmp) with the same soft edge and the same see-through as the game's drawing.
#include "GameClient/GXAimCircle.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>

using namespace GXAimCircle;

static int s_failed = 0;
#define CHECK( c ) do { if (!( c )) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #c ); } } while (0)

static bool near2( float a, float b, float by = 0.01f ) { return fabsf( a - b ) <= by; }

struct Picture
{
	int w, h;
	std::vector<float> rgb;
	Picture( int w_, int h_ ) : w( w_ ), h( h_ ), rgb( (size_t)w_ * h_ * 3 )
	{
		for( int y = 0; y < h; ++y ) for( int x = 0; x < w; ++x )
		{
			const float n = 0.92f + 0.08f * sinf( x * 0.031f ) * cosf( y * 0.043f );
			float *p = &rgb[( (size_t)y * w + x ) * 3];
			p[0] = 128 * n; p[1] = 88 * n; p[2] = 52 * n;		// desert
		}
	}
	void triangle( const float ( &sx )[3], const float ( &sy )[3], const Vert *const ( &v )[3] )
	{
		const float area = ( sx[1] - sx[0] ) * ( sy[2] - sy[0] ) - ( sx[2] - sx[0] ) * ( sy[1] - sy[0] );
		if( fabsf( area ) < 1e-6f ) return;
		const int x0 = std::max( 0, (int)floorf( std::min( { sx[0], sx[1], sx[2] } ) ) ), x1 = std::min( w - 1, (int)ceilf( std::max( { sx[0], sx[1], sx[2] } ) ) );
		const int y0 = std::max( 0, (int)floorf( std::min( { sy[0], sy[1], sy[2] } ) ) ), y1 = std::min( h - 1, (int)ceilf( std::max( { sy[0], sy[1], sy[2] } ) ) );
		for( int y = y0; y <= y1; ++y ) for( int x = x0; x <= x1; ++x )
		{
			const float px = x + 0.5f, py = y + 0.5f;
			const float b = ( ( px - sx[0] ) * ( sy[2] - sy[0] ) - ( sx[2] - sx[0] ) * ( py - sy[0] ) ) / area;
			const float c = ( ( sx[1] - sx[0] ) * ( py - sy[0] ) - ( px - sx[0] ) * ( sy[1] - sy[0] ) ) / area;
			const float a = 1 - b - c;
			if( a < 0 || b < 0 || c < 0 ) continue;
			const Colour col = v[0]->colour;
			const float alpha = ( col >> 24 ) / 255.0f * softEdge( a * v[0]->across + b * v[1]->across + c * v[2]->across );
			float *p = &rgb[( (size_t)y * w + x ) * 3];
			for( int k = 0; k < 3; ++k )
				p[k] += ( (float)( col >> ( 16 - 8 * k ) & 255 ) - p[k] ) * alpha;
		}
	}
	void lay( const Verts &verts, float cx, float cy, float scale )
	{
		for( size_t q = 0; q + 3 < verts.size(); q += 4 )
		{
			static const int T[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };
			for( const auto &t : T )
			{
				float sx[3], sy[3]; const Vert *v[3];
				for( int i = 0; i < 3; ++i )
				{
					v[i] = &verts[q + t[i]];
					const float d = 1.0f + v[i]->y * 0.0005f;
					sx[i] = cx + v[i]->x * scale / d; sy[i] = cy - v[i]->y * scale * 0.66f / d;
				}
				triangle( sx, sy, v );
			}
		}
	}
	bool save( const char *name, int by ) const
	{
		const int ow = w / by, oh = h / by, row = ( ow * 3 + 3 ) & ~3;
		std::vector<uint8_t> out( 54 + (size_t)row * oh );
		const uint32_t size = (uint32_t)out.size(), off = 54, head = 40, bits = 1 | 24 << 16;
		out[0] = 'B'; out[1] = 'M';
		memcpy( &out[2], &size, 4 ); memcpy( &out[10], &off, 4 ); memcpy( &out[14], &head, 4 );
		memcpy( &out[18], &ow, 4 ); memcpy( &out[22], &oh, 4 ); memcpy( &out[26], &bits, 4 );
		for( int y = 0; y < oh; ++y ) for( int x = 0; x < ow; ++x ) for( int k = 0; k < 3; ++k )
		{
			float sum = 0;
			for( int j = 0; j < by; ++j ) for( int i = 0; i < by; ++i )
				sum += rgb[( (size_t)( y * by + j ) * w + x * by + i ) * 3 + k];
			out[54 + (size_t)( oh - 1 - y ) * row + x * 3 + 2 - k] = (uint8_t)std::clamp( sum / ( by * by ), 0.0f, 255.0f );
		}
		FILE *f = nullptr;
		if( fopen_s( &f, name, "wb" ) != 0 || f == nullptr ) return false;
		const bool ok = fwrite( out.data(), 1, out.size(), f ) == out.size();
		fclose( f );
		return ok;
	}
};

int main()
{
	// aiming, and the game's habit of switching the circle off and on
	State s = {};
	s.enabled = true;
	start( s, 4, 200.0f, GOLD, EMBLEM_SHIELD, 1000 );
	CHECK( s.aiming && !s.placed && s.sinceMs == 1000 );
	land( s, 1010 );
	CHECK( s.shotCount == 0 );				// no spot yet: nothing to flash
	moveTo( s, 10, 20 );
	stop( s, 1100 );
	start( s, 4, 200.0f, GOLD, EMBLEM_SHIELD, 1200 );
	CHECK( s.sinceMs == 1000 && s.placed );
	start( s, 5, 200.0f, GOLD, EMBLEM_PICTURE, 1300 );
	CHECK( s.sinceMs == 1300 && !s.placed );	// another power begins afresh
	moveTo( s, 10, 20 );
	stop( s, 1400 );
	start( s, 5, 200.0f, GOLD, EMBLEM_PICTURE, 1400 + SAME_AIM_MS + 1 );
	CHECK( s.sinceMs == 1400 + SAME_AIM_MS + 1 );

	// the click
	moveTo( s, 30, 40 );
	land( s, 3000 );
	CHECK( s.shotCount == 1 && s.shots[0].circle.x == 30 && s.shots[0].circle.kind == 5 && !s.aiming );
	land( s, 3001 );
	CHECK( s.shotCount == 1 );				// one order, one flash
	expire( s, 3000 + 1190 );
	CHECK( s.shotCount == 1 );
	expire( s, 3000 + 1210 );
	CHECK( s.shotCount == 0 );
	start( s, 5, 200.0f, GOLD, EMBLEM_PICTURE, 5000 );
	moveTo( s, 1, 1 );
	stop( s, 5100 );
	land( s, 5200 );									// sent just after it was switched off
	CHECK( s.shotCount == 1 );
	start( s, 5, 200.0f, GOLD, EMBLEM_PICTURE, 6000 );
	moveTo( s, 1, 1 );
	stop( s, 6100 );
	land( s, 6100 + LATE_CLICK_MS + 1 );	// a cancelled aim does not flash later
	CHECK( s.shotCount == 1 );
	for( unsigned i = 0; i < 20; ++i )
		addShot( s, s.aim, 7000, 7000 + i );
	CHECK( s.shotCount == MAX_SHOTS && s.shots[MAX_SHOTS - 1].clickMs == 7019 );
	Circle none = s.aim;
	none.radius = 0;
	addShot( s, none, 7000, 7020 );
	CHECK( s.shots[s.shotCount - 1].clickMs == 7019 );

	// across the clock's wrap
	CHECK( near2( secondsSince( 500, 0xFFFFFE0Cu ), 1.0f ) );
	CHECK( secondsSince( 100, 200 ) == 0.0f );

	// off: nothing is kept and nothing is built
	clear( s );
	CHECK( s.enabled && s.shotCount == 0 && !s.aiming );
	s.enabled = false;
	start( s, 5, 200.0f, GOLD, EMBLEM_PICTURE, 100 );
	moveTo( s, 0, 0 );
	Verts v;
	buildState( v, s, 0, 200 );
	land( s, 210 );
	CHECK( v.empty() && s.shotCount == 0 );

	// the motion
	CHECK( near2( motionAt( 0, -1 ).scale, 1.15f ) && motionAt( 0, -1 ).ring == 0.0f );
	CHECK( near2( motionAt( 1, -1 ).scale, 1.0f ) && motionAt( 1, -1 ).parts == 1.0f && motionAt( 1, -1 ).flash == 0.0f );
	CHECK( near2( motionAt( 2, 0 ).flash, 1.0f ) && near2( motionAt( 2, 0 ).bracketOut, 1.0f ) );
	CHECK( near2( motionAt( 2.3f, 0.3f ).bracketOut, 0.0f ) && near2( motionAt( 2.3f, 0.3f ).turn, motionAt( 2, 0 ).turn, 0.001f ) );
	CHECK( near2( motionAt( 2 + SHOT_LIFE, SHOT_LIFE ).ring, 0 ) && near2( motionAt( 2 + SHOT_LIFE, SHOT_LIFE ).parts, 0 ) );

	// colours and pictures
	CHECK( bright( 0xFF800000u ) == 0xFFEB0000u && bright( 0xFFFFC43Cu ) == 0xFFFFC43Cu && bright( 0 ) == 0xFFFFFFFFu );
	CHECK( plainPicture( "EXTargeterAlpha" ) && plainPicture( "extargeteralpha2" ) );
	CHECK( !plainPicture( "SCCNuclearMissile_China" ) && !plainPicture( "" ) && !plainPicture( "EXTar" ) );

	// the pieces: whole quads, near the circle, and few enough to draw
	for( float radius : { 5.0f, 25.0f, 60.0f, 150.0f, 400.0f, 1500.0f } )
	{
		const Circle c = { 1, 1000, 2000, radius, GOLD, EMBLEM_SHIELD };
		for( float clicked : { -1.0f, 0.0f, 0.4f, 1.0f } )
		{
			Verts out;
			Builder( out, c, 0.6f ).build( motionAt( 3.0f, clicked ) );
			CHECK( !out.empty() && out.size() % 4 == 0 && out.size() / 4 < 1600 );
			float far2 = 0;
			for( const Vert &p : out )
			{
				far2 = std::max( far2, sqrtf( ( p.x - 1000 ) * ( p.x - 1000 ) + ( p.y - 2000 ) * ( p.y - 2000 ) ) );
				CHECK( p.x == p.x && p.y == p.y && p.across >= 0 && p.across <= 1 );
			}
			CHECK( far2 >= radius && far2 <= radius + 1.6f * Builder::unit( radius ) + 4 );
		}
		Verts held;
		Builder( held, c, 0 ).build( heldMotion() );
		CHECK( held.size() / 4 <= 408 );
		if( radius == 400.0f )
			std::printf( "quads at 400: %d held\n", (int)( held.size() / 4 ) );
	}

	// the sheet: rows = guard, a red power with its picture, a plain blue one, a small green one; across = the moments
	{
		const int by = 3, cw = 420, ch = 330;
		Picture sheet( cw * 5 * by, ch * 4 * by );
		const Circle rows[4] = {
			{ 1, 0, 0, 200, GOLD, EMBLEM_SHIELD }, { 2, 0, 0, 200, bright( 0xFFFF0000u ), EMBLEM_PICTURE },
			{ 3, 0, 0, 200, bright( 0xFF286ED2u ), EMBLEM_CROSS }, { 4, 0, 0, 40, bright( 0xFF21FF43u ), EMBLEM_CROSS } };
		const Motion moments[5] = { motionAt( 0.08f, -1 ), motionAt( 1.6f, -1 ), motionAt( 1.65f, 0.05f ), motionAt( 2.1f, 0.5f ), heldMotion() };
		for( int r = 0; r < 4; ++r ) for( int m = 0; m < 5; ++m )
		{
			Verts out;
			Builder( out, rows[r], 0 ).build( moments[m] );
			sheet.lay( out, ( m + 0.5f ) * cw * by, ( r + 0.5f ) * ch * by, ( r == 3 ? 2.4f : 0.85f ) * by );
		}
		CHECK( sheet.save( "aim_sheet.bmp", by ) );
	}

	std::printf( s_failed ? "%d check(s) FAILED\n" : "all checks passed\n", s_failed );
	return s_failed ? 1 : 0;
}
