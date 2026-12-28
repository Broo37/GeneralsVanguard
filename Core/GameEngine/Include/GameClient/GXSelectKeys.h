// GeneralsX: the select buttons right of the command grid (whole army, next idle soldier, vehicle, aircraft) and the "!" that
// goes to the last alert: where they stand, which unit is next, and their pictures as shapes. Pure, no engine types, tested
// stand-alone (ci/gxhudlist6_test.cpp). Drawn by GXHudKeys.inl. The idea is Zero Hour Reforged's (olcayseygan, GPL-3.0); the
// pictures are our own.

#pragma once

namespace GXSelectKeys
{

enum Key { ARMY, SOLDIERS, VEHICLES, AIRCRAFT, ALERT, KEYS, COLUMN = ALERT };	///< the first COLUMN of them stand in the column
enum Face { DARK, PLAIN, LIT, FACES };	///< nothing of that kind / all busy / one waits for an order

inline Face face( int all, int idle ) { return idle > 0 ? LIT : all > 0 ? PLAIN : DARK; }

/// The place in `ids` (rising) a click goes to: the first after `last`, round again at the end; -1 = nobody waits.
inline int next( const unsigned *ids, int count, unsigned last )
{
	for (int i = 0; i < count; ++i)
		if (ids[i] > last)
			return i;
	return count > 0 ? 0 : -1;
}

struct Spot { int x, y, w, h; };	///< w 0 = no room

/// The column's panel: joined to the command window's right side, down to its foot, its buttons level with the ones on the left
/// (the first at `keyY`, one every `pitch`). No room before `limit` (the unit panel): none.
inline Spot column( const Spot &command, int keyY, int keyW, int keyH, int pitch, int pad, int limit )
{
	Spot p = { command.x + command.w, keyY - pad, keyW + 2 * pad, command.y + command.h - keyY + pad };
	const int need = pad + ( COLUMN - 1 ) * pitch + keyH;
	if (command.w <= 0 || keyW <= 0 || keyH <= 0 || pitch < keyH || p.x + p.w > limit || p.h < need)
		p.w = 0;
	return p;
}
inline Spot columnKey( const Spot &panel, int i, int keyW, int keyH, int pitch, int pad )
{
	const Spot k = { panel.x + pad, panel.y + pad + i * pitch, keyW, keyH };
	return k;
}

/// The "!" stands where the beacon's button does. Only a match against people has a beacon: there it keeps its place.
inline Spot alertKey( const Spot &beacon, bool beaconShown )
{
	const Spot none = { 0, 0, 0, 0 };
	return beaconShown || beacon.h <= 0 ? none : beacon;
}

/// Left edge of a help card `w` wide for something at `x`: it ends before `limit`.
inline int cardX( int x, int w, int limit ) { const int most = limit - w; return most < 0 ? 0 : x < most ? x : most; }

// ---- the pictures -------------------------------------------------------------------------------------------------------
// On a sheet of 72 x 50. A shape is a polygon, or with n = 0 a circle (x, y, radius). `cut` takes away what is under it.
const float SHEET_W = 72, SHEET_H = 50;
enum { CORNERS = 14 };

struct Shape
{
	int cut, n;
	float xy[CORNERS * 2];
};

inline const Shape *soldier( int &count )
{
	static const Shape s[] =
	{
		{ 0, 0, { 36, 16.5f, 8.5f } },
		{ 1, 4, { 26, 18, 46, 18, 46, 27, 26, 27 } },
		{ 0, 4, { 25, 17.5f, 47, 17.5f, 46, 20.5f, 26, 20.5f } },
		{ 0, 6, { 30, 21.8f, 42, 21.8f, 41.5f, 25.5f, 38.5f, 28, 33.5f, 28, 30.5f, 25.5f } },
		{ 0, 8, { 20, 42, 20, 36, 24, 31, 31, 29, 36, 32.5f, 41, 29, 48, 31, 52, 36 } },
		{ 0, 3, { 20, 42, 52, 36, 52, 42 } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

inline const Shape *tank( int &count )
{
	static const Shape s[] =
	{
		{ 0, 4, { 43, 17, 63, 14.5f, 63, 17.2f, 43, 20.5f } },
		{ 0, 4, { 59, 13.7f, 63.5f, 13.2f, 63.5f, 18, 59, 18.6f } },
		{ 0, 6, { 25, 14, 41, 14, 46, 19, 45, 23.5f, 20, 23.5f, 21, 18 } },
		{ 0, 6, { 12, 25, 56, 25, 60, 29, 58.5f, 31, 12, 31, 10, 29 } },
		{ 0, 8, { 13, 32.5f, 57, 32.5f, 60, 35, 60, 37, 54, 42, 18, 42, 11, 37, 11, 35 } },
		{ 1, 0, { 19, 37, 2.6f } }, { 1, 0, { 27.3f, 37, 2.6f } }, { 1, 0, { 35.6f, 37, 2.6f } }, { 1, 0, { 43.9f, 37, 2.6f } },
		{ 1, 0, { 52.2f, 37, 2.6f } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

inline const Shape *jet( int &count )
{
	static const Shape s[] =
	{
		{ 0, 7, { 36, 6, 38.6f, 13, 39.4f, 20, 39.4f, 39, 32.6f, 39, 32.6f, 20, 33.4f, 13 } },
		{ 0, 5, { 39, 18.5f, 57, 31, 57, 34.5f, 39, 32.5f, 36, 24 } },
		{ 0, 5, { 33, 18.5f, 15, 31, 15, 34.5f, 33, 32.5f, 36, 24 } },
		{ 0, 4, { 38, 34.5f, 47, 41, 47, 44, 38, 42 } },
		{ 0, 4, { 34, 34.5f, 25, 41, 25, 44, 34, 42 } },
		{ 1, 4, { 35.4f, 12.5f, 36.6f, 12.5f, 37, 18, 35, 18 } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

inline const Shape *bang( int &count )
{
	static const Shape s[] =
	{
		{ 0, 4, { 31.5f, 9, 40.5f, 9, 38.7f, 31, 33.3f, 31 } },
		{ 0, 0, { 36, 38, 4 } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

/// The corners of a selection box.
inline const Shape *corners( int &count )
{
	static const Shape s[] =
	{
		{ 0, 6, { 9, 6, 17, 6, 17, 8.2f, 11.2f, 8.2f, 11.2f, 14, 9, 14 } },
		{ 0, 6, { 63, 6, 63, 14, 60.8f, 14, 60.8f, 8.2f, 55, 8.2f, 55, 6 } },
		{ 0, 6, { 9, 44, 9, 36, 11.2f, 36, 11.2f, 41.8f, 17, 41.8f, 17, 44 } },
		{ 0, 6, { 63, 44, 55, 44, 55, 41.8f, 60.8f, 41.8f, 60.8f, 36, 63, 36 } },
	};
	count = (int)( sizeof( s ) / sizeof( s[0] ) );
	return s;
}

inline bool inside( const Shape &s, float x, float y )
{
	if (s.n == 0)
		return ( x - s.xy[0] ) * ( x - s.xy[0] ) + ( y - s.xy[1] ) * ( y - s.xy[1] ) <= s.xy[2] * s.xy[2];
	bool in = false;
	for (int i = 0, j = s.n - 1; i < s.n; j = i++)
	{
		const float xi = s.xy[i * 2], yi = s.xy[i * 2 + 1], xj = s.xy[j * 2], yj = s.xy[j * 2 + 1];
		if (( yi > y ) != ( yj > y ) && x < ( xj - xi ) * ( y - yi ) / ( yj - yi ) + xi)
			in = !in;
	}
	return in;
}

inline bool drawn( const Shape *s, int count, float x, float y )
{
	bool on = false;
	for (int i = 0; i < count; ++i)
		if (inside( s[i], x, y ))
			on = s[i].cut == 0;
	return on;
}

/// Is this spot of the sheet part of the key's picture?
inline bool ink( Key key, float x, float y )
{
	int n = 0;
	switch (key)
	{
		case SOLDIERS:	{ const Shape *s = soldier( n ); return drawn( s, n, x, y ); }
		case VEHICLES:	{ const Shape *s = tank( n ); return drawn( s, n, x, y ); }
		case AIRCRAFT:	{ const Shape *s = jet( n ); return drawn( s, n, x, y ); }
		case ALERT:			{ const Shape *s = bang( n ); return drawn( s, n, x, y ); }
		default:				break;
	}
	// the army: two soldiers behind, one in front with a dark line round him, in a selection box
	const Shape *box = corners( n );
	if (drawn( box, n, x, y ))
		return true;
	const Shape *man = soldier( n );
	if (drawn( man, n, 36 + ( x - 36 ) / 0.80f, 27 + ( y - 28.5f ) / 0.80f ))
		return true;
	for (int k = 0; k < 8; ++k)
	{
		static const float ring[8][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 }, { 0.7f, 0.7f }, { -0.7f, 0.7f }, { 0.7f, -0.7f }, { -0.7f, -0.7f } };
		if (drawn( man, n, 36 + ( x + ring[k][0] * 2.0f - 36 ) / 0.80f, 27 + ( y + ring[k][1] * 2.0f - 28.5f ) / 0.80f ))
			return false;
	}
	return drawn( man, n, 36 + ( x - 22 ) / 0.62f, 27 + ( y - 25.5f ) / 0.62f )
		|| drawn( man, n, 36 + ( x - 50 ) / 0.62f, 27 + ( y - 25.5f ) / 0.62f );
}

/// How much of pixel (px, py) of a w x h button the picture covers, 0 to 16.
inline int cover( Key key, int px, int py, int w, int h )
{
	// one scale both ways, so nothing is squashed on a button of another shape
	const float sx = (float)w / SHEET_W, sy = (float)h / SHEET_H, s = sx < sy ? sx : sy;
	const float x0 = ( w - SHEET_W * s ) * 0.5f, y0 = ( h - SHEET_H * s ) * 0.5f;
	int hit = 0;
	for (int b = 0; b < 4; ++b)
		for (int a = 0; a < 4; ++a)
			hit += ink( key, ( px + ( a + 0.5f ) * 0.25f - x0 ) / s, ( py + ( b + 0.5f ) * 0.25f - y0 ) / s ) ? 1 : 0;
	return hit;
}

struct Rgb { int r, g, b; };

inline int mix( int a, int b, int k, int of ) { return a + ( b - a ) * k / of; }
inline Rgb mix( const Rgb &a, const Rgb &b, int k, int of )
{
	const Rgb c = { mix( a.r, b.r, k, of ), mix( a.g, b.g, k, of ), mix( a.b, b.b, k, of ) };
	return c;
}

/// One pixel of a whole button: the bar's own slate plate with a light upper edge, cut corners showing `under`, the picture
/// with a soft dark line below it.
inline Rgb pixel( Key key, Face f, int px, int py, int w, int h, const Rgb &under )
{
	const int ex = px < w - 1 - px ? px : w - 1 - px, ey = py < h - 1 - py ? py : h - 1 - py;
	if (ex + ey < 2)
		return under;
	const Rgb top[FACES] = { { 30, 48, 62 }, { 52, 88, 108 }, { 60, 104, 128 } }, foot[FACES] = { { 16, 28, 38 }, { 24, 46, 60 }, { 26, 54, 72 } };
	const Rgb pic[FACES] = { { 66, 84, 98 }, { 172, 188, 204 }, { 240, 246, 252 } };
	Rgb c = mix( top[f], foot[f], py, h > 1 ? h - 1 : 1 );
	const Rgb light = { 116, 160, 184 }, dark = { 8, 16, 24 };
	if (py == 0)
		c = mix( c, light, f == DARK ? 4 : 9, 16 );
	else if (py == h - 1 || px == 0 || px == w - 1)
		c = mix( c, dark, 8, 16 );
	c = mix( c, dark, cover( key, px, py - ( h > 40 ? 2 : 1 ), w, h ), 28 );
	return mix( c, pic[f], cover( key, px, py, w, h ), 16 );
}

}
