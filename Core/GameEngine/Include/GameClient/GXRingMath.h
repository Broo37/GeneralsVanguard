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

// The sums behind the attack-range rings (W3DDevice/GameClient/GXRangeRings.h draws them): how far a thing reaches,
// which rings that makes, how a ring is cut into points and dashes, and the GXRings.ini settings.
// Nothing of the game is used here, so this header can be built and tested on its own.

#pragma once

#include <math.h>

namespace GXRingMath
{

enum
{
	MAX_POINTS = 161,				///< points of one ring
	MIN_DASHES = 12,
	MAX_DASHES = 40,
	STEPS_PER_DASH = 4,			///< steps along the ring for one dash and the gap after it
	LIT_STEPS = 2,					///< how many of those steps are the dash
	MAX_KINDS = 64					///< kinds of selected things that get rings when one set per kind is drawn
};

const float MAX_SANE_RANGE = 3000.0f;		///< longer than any map-wide weapon worth a ring
const float DASH_PERIOD = 64.0f;				///< a dash and its gap, along the ring, in world units
const float SAME_REACH = 2.0f;					///< ground and air reach closer than this are one ring
const float NEIGHBOUR_FACTOR = 1.5f;		///< while placing: how far apart two reaches still count as neighbours

/// How far a thing can hit, measured from its middle. 0 = cannot hit that kind of target.
struct Reach
{
	float ground;
	float air;
};

inline bool armed( const Reach &reach )
{
	return reach.ground > 0.0f || reach.air > 0.0f;
}

inline float longest( const Reach &reach )
{
	return reach.ground > reach.air ? reach.ground : reach.air;
}

/// One weapon: its range counts for the kinds of target it can hit, when it is the longest so far.
inline void take( Reach &reach, bool hitsGround, bool hitsAir, float range )
{
	if( range <= 0.0f || range >= MAX_SANE_RANGE )
		return;
	if( hitsGround && range > reach.ground )
		reach.ground = range;
	if( hitsAir && range > reach.air )
		reach.air = range;
}

/// The reach with `by` added to the parts it has: the shooter's own body, or the building it shoots from.
inline Reach grown( const Reach &reach, float by )
{
	Reach out = reach;
	if( by <= 0.0f )
		return out;
	if( out.ground > 0.0f )
		out.ground += by;
	if( out.air > 0.0f )
		out.air += by;
	return out;
}

/// `into` also reaches as far as `other`: soldiers in a bunker, the soldiers of a Stinger Site.
inline void merge( Reach &into, const Reach &other )
{
	if( other.ground > into.ground )
		into.ground = other.ground;
	if( other.air > into.air )
		into.air = other.air;
}

struct RingPair
{
	bool ground;		///< the solid ring
	bool air;				///< the dashed ring
};

/// Ground ring when it can hit the ground; air ring when that reach differs, or when air is all it has.
inline RingPair rings( const Reach &reach )
{
	RingPair pair;
	pair.ground = reach.ground > 0.0f;
	pair.air = reach.air > 0.0f && ( !pair.ground || fabs( reach.air - reach.ground ) > SAME_REACH );
	return pair;
}

/// While placing a building: does a defense `dx, dy` away, reaching `mine`, matter to one reaching `placing`?
inline bool nearEnough( float dx, float dy, float mine, float placing )
{
	const float limit = ( mine + placing ) * NEIGHBOUR_FACTOR;
	return dx * dx + dy * dy <= limit * limit;
}

/// Steps of a solid ring: more when it is bigger, so it still follows the ground.
inline int solidSteps( float radius )
{
	int steps = (int)( radius / 4.0f );
	if( steps < 48 )
		steps = 48;
	if( steps > MAX_POINTS - 1 )
		steps = MAX_POINTS - 1;
	return steps;
}

/// Dashes of a dashed ring: about DASH_PERIOD long each, and a whole number so the ring closes cleanly.
inline int dashCount( float radius )
{
	int count = (int)( 6.2831853f * radius / DASH_PERIOD + 0.5f );
	if( count < MIN_DASHES )
		count = MIN_DASHES;
	if( count > MAX_DASHES )
		count = MAX_DASHES;
	return count;
}

inline int dashedSteps( int dashes )
{
	return dashes * STEPS_PER_DASH;
}

/// Where point `index` of a dashed ring sits in the dash picture, which repeats once per dash.
inline float dashV( int index )
{
	return (float)index / (float)STEPS_PER_DASH;
}

/// Is the dash picture lit at `v`? The first half of every repeat is the dash, the rest the gap.
inline bool dashLit( float v )
{
	return v - floorf( v ) < (float)LIT_STEPS / (float)STEPS_PER_DASH;
}

/// How the local player's own rings are drawn. Anyone else's rings, and the strike rings, are always the classic.
enum Look
{
	LOOK_CLASSIC = 0,		///< a plain line and plain dashes
	LOOK_LITE,					///< the player's side has its own ring, with few parts
	LOOK_BUSY,					///< the same with every part
	LOOK_COUNT
};

struct Settings
{
	bool on;								///< rings on selection and while placing (the hold key always works)
	bool dashesInPieces;		///< draw every dash as its own line, the slower way that needs no dash picture
	Look look;
};

inline bool sameWord( const char *text, const char *word )
{
	for( ; *word != 0; ++text, ++word )
	{
		char c = *text;
		if( c >= 'A' && c <= 'Z' )
			c = (char)( c - 'A' + 'a' );
		if( c != *word )
			return false;
	}
	return true;
}

/// The value after "key =" on a line that starts with `key`, or null. `key` in small letters.
inline const char *valueOf( const char *line, const char *key )
{
	const char *p = line;
	while( *p == ' ' || *p == '\t' )
		++p;
	if( !sameWord( p, key ) )
		return nullptr;
	while( *key != 0 )
	{
		++p;
		++key;
	}
	while( *p == ' ' || *p == '\t' )
		++p;
	if( *p != '=' )
		return nullptr;
	++p;
	while( *p == ' ' || *p == '\t' || *p == '"' )
		++p;
	return p;
}

/// The text of GXRings.ini. "Rings = Off" (also No, False, 0) switches the rings off; "Dashes = Pieces" picks the
/// slower dashes; "Look = Lite" or "Look = Busy" picks the side's own ring. Anything else, or no such line, leaves the
/// usual: on, dashes as one line, the classic look. The first line of a key counts.
inline Settings settingsIn( const char *text )
{
	Settings settings;
	settings.on = true;
	settings.dashesInPieces = false;
	settings.look = LOOK_CLASSIC;
	bool hadRings = false, hadDashes = false, hadLook = false;
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		const char *value = hadRings ? nullptr : valueOf( line, "rings" );
		if( value != nullptr )
		{
			hadRings = true;
			settings.on = !( sameWord( value, "off" ) || sameWord( value, "no" ) || sameWord( value, "false" ) || *value == '0' );
		}
		value = hadDashes ? nullptr : valueOf( line, "dashes" );
		if( value != nullptr )
		{
			hadDashes = true;
			settings.dashesInPieces = sameWord( value, "pieces" );
		}
		value = hadLook ? nullptr : valueOf( line, "look" );
		if( value != nullptr )
		{
			hadLook = true;
			settings.look = sameWord( value, "lite" ) ? LOOK_LITE : sameWord( value, "busy" ) ? LOOK_BUSY : LOOK_CLASSIC;
		}
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
	return settings;
}

/// The on/off switch and its key.
struct Toggle
{
	bool on;
	bool wasDown;
};

/// Call every frame with the key's state. Flips the switch once per press; true when it has just flipped.
inline bool press( Toggle &toggle, bool down )
{
	const bool flipped = down && !toggle.wasDown;
	if( flipped )
		toggle.on = !toggle.on;
	toggle.wasDown = down;
	return flipped;
}

/// The kinds of thing that already have rings this frame.
struct Kinds
{
	const void *seen[MAX_KINDS];
	int count;
};

/// True the first time a kind is asked about, while the list has room: only then does it get rings.
inline bool firstOfKind( Kinds &kinds, const void *kind )
{
	for( int i = 0; i < kinds.count; ++i )
		if( kinds.seen[i] == kind )
			return false;
	if( kinds.count >= MAX_KINDS )
		return false;
	kinds.seen[kinds.count++] = kind;
	return true;
}

// ---------------------------------------------------------------------------------------------------------------
// The sides' own rings. A ring is made of layers, each a picture laid along the ring: a PATTERN repeats all the way
// round, MARKS sit at a few places. The pictures are files in the user's Textures folder and the list of layers is
// the text file GXRingLooks.txt beside GXRings.ini, so a look can be changed without a new game. One line a layer:
//
//   layer <side> <lite|busy> <ground|air> <pattern|marks> <picture> <offset> <width> <length> <count> <turn> <spin>
//
//   side      usa, china or gla
//   picture   the file's name. Across the picture (left to right) is from the ring's inside to its outside; down the
//             picture is along the ring
//   offset    how far outside the ring's own radius the layer's middle runs (less than 0 = inside)
//   width     how wide the layer is, across the ring
//   length    PATTERN: how much of the ring one repeat covers. MARKS: how long one mark is
//   count     PATTERN: the repeats are made a multiple of this, so the pattern meets the marks (0 = any number)
//             MARKS: how many, spread evenly round the ring (1 to 64)
//   turn      where the first mark or repeat starts, in degrees from east, going over north
//   spin      PATTERN: turns round the ring per minute, kept to tenths (0 = still)
//
// The layers of a ring are drawn in the order of their lines: a later one lies on an earlier one.
//
// Offset, width and length are in world units for a ring of radius SIZE_RADIUS; smaller and bigger rings shrink and
// grow them, within limits.

enum
{
	MAX_LAYERS = 96,				///< lines of GXRingLooks.txt that are kept
	MAX_PICTURE_NAME = 40,
	MAX_MARK_POINTS = 9,		///< points along one mark
	SIDE_NONE = -1,
	SIDE_USA = 0,
	SIDE_CHINA,
	SIDE_GLA,
	SIDE_COUNT
};

const float SIZE_RADIUS = 250.0f;		///< the ring radius the layer sizes are written for
const float SIZE_SMALLEST = 0.55f;				///< a small ring's parts shrink no further than this
const float SIZE_BIGGEST = 1.25f;

struct Layer
{
	int side;
	Look look;
	bool air;				///< the air ring's layer; else the ground ring's
	bool marks;			///< marks at a few places; else a pattern all the way round
	char picture[MAX_PICTURE_NAME];
	float offset;
	float width;
	float length;
	int count;
	float turn;
	float spin;
};

struct Layers
{
	Layer layers[MAX_LAYERS];
	int count;
};

/// Whose ring: by the base side of the player's general, as the game names it ("America" is the plain side's own
/// name). Another side has no ring of its own.
inline int sideOf( const char *baseSide )
{
	if( baseSide == nullptr )
		return SIDE_NONE;
	const char *end = baseSide;
	while( *end != 0 )
		++end;
	const int length = (int)( end - baseSide );
	if( ( length == 3 && sameWord( baseSide, "usa" ) ) || ( length == 7 && sameWord( baseSide, "america" ) ) )
		return SIDE_USA;
	if( length == 5 && sameWord( baseSide, "china" ) )
		return SIDE_CHINA;
	if( length == 3 && sameWord( baseSide, "gla" ) )
		return SIDE_GLA;
	return SIDE_NONE;
}

inline const char *skipBlank( const char *p )
{
	while( *p == ' ' || *p == '\t' )
		++p;
	return p;
}

/// The next word of a line into `out` (cut to fit); returns where the line goes on, or null when there is no word.
inline const char *wordIn( const char *p, char *out, int size )
{
	p = skipBlank( p );
	if( *p == 0 || *p == '\n' || *p == '\r' )
		return nullptr;
	int n = 0;
	while( *p != 0 && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' )
	{
		if( n < size - 1 )
			out[n++] = *p;
		++p;
	}
	out[n] = 0;
	return p;
}

/// A plain number: sign, digits, a dot, digits. False when the word is not one.
inline bool numberIn( const char *word, float &out )
{
	const char *p = word;
	float sign = 1.0f;
	if( *p == '-' )
	{
		sign = -1.0f;
		++p;
	}
	else if( *p == '+' )
		++p;
	float value = 0.0f, place = 1.0f;
	bool digits = false, dot = false;
	for( ; *p != 0; ++p )
	{
		if( value > 1000000.0f )		// no layer number is this big: stop before it stops being a number at all
			return false;
		if( *p == '.' && !dot )
		{
			dot = true;
			continue;
		}
		if( *p < '0' || *p > '9' )
			return false;
		digits = true;
		if( dot )
		{
			place *= 0.1f;
			value += (float)( *p - '0' ) * place;
		}
		else
			value = value * 10.0f + (float)( *p - '0' );
	}
	if( !digits )
		return false;
	out = sign * value;
	return true;
}

/// One line of GXRingLooks.txt. False for a line that is not a whole, sane layer: such a line is left out.
inline bool layerIn( const char *line, Layer &layer )
{
	char word[MAX_PICTURE_NAME];
	const char *p = wordIn( line, word, sizeof( word ) );
	if( p == nullptr || !( sameWord( word, "layer" ) && word[5] == 0 ) )
		return false;

	p = wordIn( p, word, sizeof( word ) );
	if( p == nullptr )
		return false;
	layer.side = sideOf( word );
	if( layer.side == SIDE_NONE )
		return false;

	p = wordIn( p, word, sizeof( word ) );
	if( p == nullptr )
		return false;
	if( sameWord( word, "lite" ) && word[4] == 0 )
		layer.look = LOOK_LITE;
	else if( sameWord( word, "busy" ) && word[4] == 0 )
		layer.look = LOOK_BUSY;
	else
		return false;

	p = wordIn( p, word, sizeof( word ) );
	if( p == nullptr )
		return false;
	if( sameWord( word, "ground" ) && word[6] == 0 )
		layer.air = false;
	else if( sameWord( word, "air" ) && word[3] == 0 )
		layer.air = true;
	else
		return false;

	p = wordIn( p, word, sizeof( word ) );
	if( p == nullptr )
		return false;
	if( sameWord( word, "pattern" ) && word[7] == 0 )
		layer.marks = false;
	else if( sameWord( word, "marks" ) && word[5] == 0 )
		layer.marks = true;
	else
		return false;

	char name[MAX_PICTURE_NAME + 8];
	p = wordIn( p, name, sizeof( name ) );
	if( p == nullptr )
		return false;
	int letters = 0;
	for( const char *c = name; *c != 0; ++c, ++letters )		// a plain file name: no folders
		if( *c == '/' || *c == '\\' || *c == ':' )
			return false;
	if( letters >= MAX_PICTURE_NAME )		// too long a name is no layer: cut short it would name another file
		return false;
	for( int i = 0; i <= letters; ++i )
		layer.picture[i] = name[i];

	float numbers[6];
	for( int i = 0; i < 6; ++i )
	{
		p = wordIn( p, word, sizeof( word ) );
		if( p == nullptr || !numberIn( word, numbers[i] ) )
			return false;
	}
	if( numbers[3] < 0.0f || numbers[3] > 64.0f )
		return false;
	if( numbers[4] < -3600.0f || numbers[4] > 3600.0f || numbers[5] < -600.0f || numbers[5] > 600.0f )
		return false;
	layer.offset = numbers[0];
	layer.width = numbers[1];
	layer.length = numbers[2];
	layer.count = (int)( numbers[3] + 0.5f );
	layer.turn = numbers[4];
	// in tenths of a turn a minute: the game's clock for it starts again every ten minutes, and the pattern must then
	// be where it was
	layer.spin = floorf( numbers[5] * 10.0f + 0.5f ) / 10.0f;

	if( layer.width <= 0.0f || layer.width > 400.0f || layer.length < 1.0f || layer.length > 4000.0f )
		return false;
	if( layer.offset < -400.0f || layer.offset > 400.0f )
		return false;
	if( layer.marks && layer.count < 1 )
		return false;
	return true;
}

/// The text of GXRingLooks.txt: its sane layer lines, in the order written, which is the order they are drawn in.
inline void layersIn( const char *text, Layers &out )
{
	out.count = 0;
	if( text != nullptr && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF )
		text += 3;		// the mark some editors put at the start of a file
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		if( out.count < MAX_LAYERS && layerIn( line, out.layers[out.count] ) )
			++out.count;
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
}

/// Does this layer belong to the ring of `side` in `look`, ground or air?
inline bool layerOf( const Layer &layer, int side, Look look, bool air )
{
	return layer.side == side && layer.look == look && layer.air == air;
}

/// How much a ring of this radius shrinks or grows its layers' sizes.
inline float sizeOf( float radius )
{
	float size = radius / SIZE_RADIUS;
	if( size < SIZE_SMALLEST )
		size = SIZE_SMALLEST;
	if( size > SIZE_BIGGEST )
		size = SIZE_BIGGEST;
	return size;
}

const int MAX_REPEATS = 2048;

/// How many times a pattern repeats round a ring of `radius`: about one per `length`, at least one, no more than
/// MAX_REPEATS, and a multiple of `multiple` when that is given.
inline int repeatsOf( float radius, float length, int multiple )
{
	if( length <= 0.0f || radius <= 0.0f )
		return multiple > 0 ? multiple : 1;
	float wanted = 6.2831853f * radius / length;
	if( wanted > (float)MAX_REPEATS )
		wanted = (float)MAX_REPEATS;
	if( multiple > 0 )
	{
		int groups = (int)( wanted / (float)multiple + 0.5f );
		if( groups < 1 )
			groups = 1;
		return groups * multiple;
	}
	const int repeats = (int)( wanted + 0.5f );
	return repeats < 1 ? 1 : repeats;
}

/// The part of the full turn one mark of `length` covers on a ring of `radius`, never more than a quarter turn.
inline float markTurn( float radius, float length )
{
	if( radius <= 0.0f )
		return 0.0f;
	const float turn = length / radius;
	return turn > 1.5707963f ? 1.5707963f : turn;
}

/// Which look a ring is drawn in. Only the local player's own rings have another than the classic; a faint ring (a
/// neighbour while placing, the hold key's crowd) of the busy look is drawn lite, so a full screen stays readable.
inline Look lookFor( Look chosen, bool mine, int side, bool faint )
{
	if( !mine || side == SIDE_NONE || chosen == LOOK_CLASSIC )
		return LOOK_CLASSIC;
	if( chosen == LOOK_BUSY && faint )
		return LOOK_LITE;
	return chosen;
}

}	// namespace GXRingMath
