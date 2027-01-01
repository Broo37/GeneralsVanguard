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

enum
{
	MAX_LOOK_NAME = 24			///< a look's name with its closing zero: 23 letters at most
};

/// How the local player's own rings are drawn is a look, told by its name in small letters. "classic" is the plain
/// line and plain dashes; any other name ("lite", "busy", "radar"...) is a ring made of the layers that carry it in
/// GXRingLooks.txt (below). Anyone else's rings, and the strike rings, are always the classic.
struct Settings
{
	bool on;								///< rings on selection and while placing (the hold key always works)
	bool dashesInPieces;		///< draw every dash as its own line, the slower way that needs no dash picture
	char look[MAX_LOOK_NAME];		///< small letters; "classic" when no line names one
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

/// May this letter stand in a look's name? Letters, digits, - and _.
inline bool lookLetter( char c )
{
	return ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '-' || c == '_';
}

/// Are two names the same, letter for letter? Null is no name, and the same as nothing.
inline bool sameName( const char *a, const char *b )
{
	if( a == nullptr || b == nullptr )
		return false;
	for( ; *a != 0 && *a == *b; ++a, ++b )
	{
	}
	return *a == *b;
}

/// The name of a look that starts at `text`, in small letters into `out` (MAX_LOOK_NAME chars), cut to fit. It ends at
/// the first char no look name has. Returns how many letters the name had before any cut.
inline int lookNameIn( const char *text, char *out )
{
	int letters = 0, n = 0;
	for( ; lookLetter( text[letters] ); ++letters )
	{
		char c = text[letters];
		if( c >= 'A' && c <= 'Z' )
			c = (char)( c - 'A' + 'a' );
		if( n < MAX_LOOK_NAME - 1 )
			out[n++] = c;
	}
	out[n] = 0;
	return letters;
}

inline void setClassic( char *look )
{
	const char *classic = "classic";
	int i = 0;
	for( ; classic[i] != 0; ++i )
		look[i] = classic[i];
	look[i] = 0;
}

/// Is this the classic look? No name at all is the classic too.
inline bool isClassic( const char *look )
{
	return look == nullptr || *look == 0 || sameName( look, "classic" );
}

/// The text of GXRings.ini. "Rings = Off" (also No, False, 0) switches the rings off; "Dashes = Pieces" picks the
/// slower dashes; "Look = Lite", "Look = Radar" or any other look's name picks the side's own ring (the value's first
/// word, kept in small letters and cut to a look name's length). Anything else, or no such line, leaves the usual:
/// on, dashes as one line, the classic look. The first line of a key counts. A name no layer carries is not found
/// out here: see lookHasLayers.
inline Settings settingsIn( const char *text )
{
	Settings settings;
	settings.on = true;
	settings.dashesInPieces = false;
	setClassic( settings.look );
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
			if( lookNameIn( value, settings.look ) == 0 )
				setClassic( settings.look );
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
// round, MARKS sit at a few places, a FILL covers the whole area inside the ring. The pictures are files in the
// user's Textures folder and the list of layers is the text file GXRingLooks.txt beside GXRings.ini, so a look can be
// changed without a new game. One line a layer:
//
//   layer <side> <look> <ground|air> <pattern|marks|fill> <picture> <offset> <width> <length> <count> <turn> <spin> [breathe] [live]
//
//   side      usa, china or gla
//   look      the look's name, the one "Look =" in GXRings.ini picks: 1 to 23 letters, digits, - or _, big or small
//             letters alike. Any name but "classic", which is the ring without layers
//   picture   the file's name. Across the picture (left to right) is from the ring's inside to its outside (FILL: from
//             the ring's centre to its edge); down the picture is along the ring
//   offset    how far outside the ring's own radius the layer's middle runs (less than 0 = inside).
//             FILL: how far outside the ring's own radius the fill's outer edge lies
//   width     how wide the layer is, across the ring. FILL: not used (it reaches from the centre to the edge), but
//             it must be a sane number
//   length    PATTERN and FILL: how much of the ring one repeat covers. MARKS: how long one mark is
//   count     PATTERN and FILL: the repeats are made a multiple of this, so the pattern meets the marks (0 = any
//             number). MARKS: how many, spread evenly round the ring (1 to 64)
//   turn      where the first mark or repeat starts, in degrees from east, going over north
//   spin      turns round the ring per minute, kept to tenths (0 = still). Marks go round the ring with it too
//   breathe   may be left out. How far the layer's strength drops and comes back, over and over: 0 = never (the
//             same as leaving it out), 0.7 = down to three tenths, 1 = down to nothing. Kept to hundredths
//   live      may be left out; the word "live", the last of the line. Such a layer is only on a moving ring
//
// A line written before there were breathe and live (eleven words after "layer") means what it always did.
//
// The layers of a ring are drawn in the order of their lines: a later one lies on an earlier one.
//
// A ring is MOVING when it belongs to something selected or being placed; the rings of a crowd (the hold key, the
// neighbours while placing) stand still: no spin, no breathing, no fill and no live layer.
//
// A filled area covers ground, and many of them together hide it. So the moving rings have their filled areas (the
// Radar's beam is one) only while at most MAX_FILLED_THINGS things have moving rings; with more, the lines, the
// marks, the motion and the live layers that are not fills (the running light) stay and the fills go.
//
// Offset, width and length are in world units for a ring of radius SIZE_RADIUS; smaller and bigger rings shrink and
// grow them, within limits.

enum
{
	MAX_LAYERS = 512,				///< lines of GXRingLooks.txt that are kept (of the chosen look, when layersIn is told it)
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

enum Kind
{
	KIND_PATTERN = 0,		///< the picture repeats all the way round the ring
	KIND_MARKS,					///< the picture sits at a few places on the ring
	KIND_FILL						///< the picture covers the area inside the ring, from the centre to the edge
};

struct Layer
{
	int side;
	char look[MAX_LOOK_NAME];		///< small letters
	bool air;				///< the air ring's layer; else the ground ring's
	Kind kind;
	char picture[MAX_PICTURE_NAME];
	float offset;
	float width;
	float length;
	int count;
	float turn;
	float spin;
	float breathe;	///< 0 to 1: how far the strength drops and comes back (0 = never)
	bool live;			///< only on a moving ring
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
	int letters = lookNameIn( word, layer.look );
	if( letters < 1 || letters >= MAX_LOOK_NAME || word[letters] != 0 )		// too long a name is no layer: cut short it would name another look
		return false;
	if( isClassic( layer.look ) )		// the classic ring has no layers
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
		layer.kind = KIND_PATTERN;
	else if( sameWord( word, "marks" ) && word[5] == 0 )
		layer.kind = KIND_MARKS;
	else if( sameWord( word, "fill" ) && word[4] == 0 )
		layer.kind = KIND_FILL;
	else
		return false;

	char name[MAX_PICTURE_NAME + 8];
	p = wordIn( p, name, sizeof( name ) );
	if( p == nullptr )
		return false;
	letters = 0;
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
	if( layer.kind == KIND_MARKS && layer.count < 1 )
		return false;

	// the two words a line may end with: a number is the breathing, "live" is the last word
	layer.breathe = 0.0f;
	layer.live = false;
	p = wordIn( p, word, sizeof( word ) );
	if( p == nullptr )
		return true;
	float breathe = 0.0f;
	if( numberIn( word, breathe ) )
	{
		if( breathe < 0.0f || breathe > 1.0f )
			return false;
		layer.breathe = floorf( breathe * 100.0f + 0.5f ) / 100.0f;
		p = wordIn( p, word, sizeof( word ) );
		if( p == nullptr )
			return true;
	}
	if( !( sameWord( word, "live" ) && word[4] == 0 ) )
		return false;
	layer.live = true;
	return wordIn( p, word, sizeof( word ) ) == nullptr;
}

/// Is a layer of `look` needed when the player chose the look `chosen`? Its own layers, and for the busy look the
/// lite ones too: its faint rings are drawn lite (lookFor).
inline bool lookNeeded( const char *look, const char *chosen )
{
	return sameName( look, chosen ) || ( sameName( chosen, "busy" ) && sameName( look, "lite" ) );
}

/// The text of GXRingLooks.txt: its sane layer lines, in the order written, which is the order they are drawn in.
/// With `chosen` (a look's name in small letters) only the lines that look needs are kept, so a file with many looks
/// never fills the room with the lines of the others. More lines than there is room for: the later ones are left out.
inline void layersIn( const char *text, Layers &out, const char *chosen = nullptr )
{
	out.count = 0;
	if( text != nullptr && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF )
		text += 3;		// the mark some editors put at the start of a file
	for( const char *line = text; line != nullptr && *line != 0; )
	{
		if( out.count < MAX_LAYERS && layerIn( line, out.layers[out.count] )
			&& ( chosen == nullptr || lookNeeded( out.layers[out.count].look, chosen ) ) )
			++out.count;
		while( *line != 0 && *line != '\n' )
			++line;
		if( *line == '\n' )
			++line;
	}
}

/// Does this layer belong to the ring of `side` in `look` (small letters), ground or air?
inline bool layerOf( const Layer &layer, int side, const char *look, bool air )
{
	return layer.side == side && layer.air == air && sameName( layer.look, look );
}

/// Has `side` any layer of `look`, for its ground or its air ring? When not (a name with a typing mistake, a list file
/// from before the look was made), the ring to draw is the classic one, not nothing.
inline bool lookHasLayers( const Layers &layers, int side, const char *look )
{
	for( int i = 0; i < layers.count; ++i )
		if( layers.layers[i].side == side && sameName( layers.layers[i].look, look ) )
			return true;
	return false;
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

/// Which layers' pictures to load before the player can see a ring, so the first ring of a match costs no more than
/// any other: every layer of the local player's `side`, ground and air, still and live, in the order of their lines
/// (`layers` holds only the chosen look's lines, and for the busy look the lite ones its faint rings need). Writes
/// their indices to `out`, at most `room`, and returns how many. None while the side is not known, or is one without
/// a ring of its own: those pictures are then looked for when a ring first wants them, as before.
inline int layersToPreload( const Layers &layers, int side, int *out, int room )
{
	if( side <= SIDE_NONE || side >= SIDE_COUNT || out == nullptr )
		return 0;
	int n = 0;
	for( int i = 0; i < layers.count && n < room; ++i )
		if( layers.layers[i].side == side )
			out[n++] = i;
	return n;
}

/// Which look a ring is drawn in, by name. Only the local player's own rings have another than the classic; a faint
/// ring (a neighbour while placing, the hold key's crowd) of the busy look is drawn lite, so a full screen stays
/// readable. The other looks stay themselves when faint: what they leave out then is told by layerShown. The name
/// returned is `chosen` itself or a fixed word, so it lives as long as `chosen` does.
inline const char *lookFor( const char *chosen, bool mine, int side, bool faint )
{
	if( !mine || side == SIDE_NONE || isClassic( chosen ) )
		return "classic";
	if( faint && sameName( chosen, "busy" ) )
		return "lite";
	return chosen;
}

// ---------------------------------------------------------------------------------------------------------------
// Motion. Only a MOVING ring has any (the ring of something selected or being placed); the rings of a crowd stand
// still and leave out what would turn many overlapping rings into one sheet of colour.

const unsigned int BREATHE_MS = 4000;		///< one breath: the strength goes down and comes back

/// How strong a layer is drawn at the clock time `ms`, 1 = full. A layer that breathes by `breathe` is full at the
/// start of a breath and down to 1 - breathe in its middle. A ring that stands still never breathes.
inline float strengthOf( float breathe, unsigned int ms, bool moving )
{
	if( !moving || breathe <= 0.0f )
		return 1.0f;
	const float part = (float)( ms % BREATHE_MS ) / (float)BREATHE_MS;
	const float strength = 1.0f - breathe * ( 0.5f - 0.5f * cosf( 6.2831853f * part ) );
	return strength < 0.0f ? 0.0f : strength > 1.0f ? 1.0f : strength;
}

/// The most things with moving rings at once that still have their filled areas.
const int MAX_FILLED_THINGS = 3;

/// May the moving rings of this frame have their filled areas? `movingThings`: how many things have moving rings.
inline bool fillsAllowed( int movingThings )
{
	return movingThings <= MAX_FILLED_THINGS;
}

/// Is this layer drawn at all? On a ring that stands still the filled area and the live layers are left out. A
/// filled area (live or not) is also left out of a moving ring when `fills` says no: too many things have one.
inline bool layerShown( const Layer &layer, bool moving, bool fills = true )
{
	if( layer.kind == KIND_FILL )
		return moving && fills;
	return moving || !layer.live;
}

/// How far round the ring a layer of `spin` turns a minute has got at the clock time `ms`: the part of a whole turn,
/// from 0 up to (not reaching) 1. The clock starts again every ten minutes; spin is kept to tenths of a turn a
/// minute, so the layer is then where it was. A ring that stands still: 0.
inline float spunTurns( float spin, unsigned int ms, bool moving )
{
	if( !moving || spin == 0.0f )
		return 0.0f;
	const double turns = (double)spin * (double)( ms % 600000u ) / 60000.0;
	const float part = (float)( turns - floor( turns ) );
	return part >= 1.0f || part < 0.0f ? 0.0f : part;
}

// ---------------------------------------------------------------------------------------------------------------
// The filled area of a FILL layer: a round sheet of points from the ring's centre to its edge, in FILL_BANDS rings of
// cells, so the drawing can lift every point to the ground under it and the sheet follows a slope.

enum
{
	FILL_BANDS = 6,					///< rings of cells between the centre and the edge
	FILL_MAX_STEPS = 96,		///< cells round the ring, at most
	FILL_MAX_VERTS = ( FILL_BANDS + 1 ) * ( FILL_MAX_STEPS + 1 )
};

/// Cells round a filled area: more when it is bigger, as for a solid ring, within the fill's own limits.
inline int fillSteps( float radius )
{
	int steps = solidSteps( radius );
	if( steps > FILL_MAX_STEPS )
		steps = FILL_MAX_STEPS;
	if( steps < 24 )
		steps = 24;
	return steps;
}

struct FillVert
{
	float x, y;		///< from the ring's centre
	float u;			///< across the picture: 0 at the centre, 1 at the edge
	float v;			///< down the picture: along the ring, counted in repeats
};

/// The points of a filled area of `radius` (the fill's outer edge) into `out`, which has room for FILL_MAX_VERTS.
/// There are FILL_BANDS + 1 circles of fillSteps( radius ) + 1 points each, circle after circle: circle 0 is the
/// centre itself, circle FILL_BANDS the edge, and point `step` of circle `band` is out[band * ( steps + 1 ) + step].
/// The last point of a circle lies on its first, one whole picture run later. The first point is `turnDegrees` from
/// east, going over north. The picture runs `repeats` times round (less than 1 counts as 1) and is moved on by
/// `spun`, the part of a whole turn spunTurns gives, the same way a pattern is. Returns how many points were
/// written; 0 when there is no radius.
inline int fillVerts( float radius, float turnDegrees, int repeats, float spun, FillVert *out )
{
	if( radius <= 0.0f || out == nullptr )
		return 0;
	if( repeats < 1 )
		repeats = 1;
	const int steps = fillSteps( radius );
	const float start = turnDegrees * 6.2831853f / 360.0f;
	int n = 0;
	for( int band = 0; band <= FILL_BANDS; ++band )
	{
		const float u = (float)band / (float)FILL_BANDS;
		for( int step = 0; step <= steps; ++step )
		{
			const float part = (float)step / (float)steps;
			const float angle = start + 6.2831853f * part;
			FillVert &vert = out[n++];
			vert.x = radius * u * cosf( angle );
			vert.y = radius * u * sinf( angle );
			vert.u = u;
			vert.v = (float)repeats * ( part - spun );
		}
	}
	return n;
}

/// The triangles of a filled area of `steps` cells round (fillSteps), as numbers of fillVerts' points into `out`, which
/// has room for FILL_BANDS * FILL_MAX_STEPS * 6. Two triangles a cell, band after band from the centre; both go
/// the same way round (anticlockwise seen from above, with y to the north). The cells at the centre have one
/// triangle with no area. Returns how many numbers were written: FILL_BANDS * steps * 6, or 0 for steps out of
/// range.
inline int fillIndices( int steps, unsigned short *out )
{
	if( steps < 1 || steps > FILL_MAX_STEPS || out == nullptr )
		return 0;
	int n = 0;
	for( int band = 0; band < FILL_BANDS; ++band )
		for( int step = 0; step < steps; ++step )
		{
			const int inner = band * ( steps + 1 ) + step;		// this cell's corner nearest the centre and the start
			const int outer = inner + steps + 1;
			out[n++] = (unsigned short)inner;
			out[n++] = (unsigned short)outer;
			out[n++] = (unsigned short)( inner + 1 );
			out[n++] = (unsigned short)( inner + 1 );
			out[n++] = (unsigned short)outer;
			out[n++] = (unsigned short)( outer + 1 );
		}
	return n;
}

}	// namespace GXRingMath
