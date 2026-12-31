// Host test for the ring looks in GameClient/GXRingMath.h. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\ring_looks_test.cpp && ring_looks_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "GameClient/GXRingMath.h"

#include <cstdio>
#include <cstring>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

static bool about( float a, float b )
{
	return fabs( a - b ) < 0.001f;
}

// 599 lines of the look "a" and a last one of the look "z", more than are kept: the chosen look's line must be.
static bool manyLinesKeepLast()
{
	static char text[600 * 64];
	static GXRingMath::Layers out;
	text[0] = 0;
	char *end = text;
	for( int i = 0; i < 599; ++i )
		end += sprintf( end, "layer usa a ground pattern a.tga 0 10 10 0 0 0\n" );
	sprintf( end, "layer usa z ground pattern z.tga 0 10 10 0 0 0\n" );
	GXRingMath::layersIn( text, out, "z" );
	return out.count >= 1 && GXRingMath::lookHasLayers( out, GXRingMath::SIDE_USA, "z" );
}

int main()
{
	using namespace GXRingMath;

	// ---- GXRings.ini: the look, beside the older keys
	{
		CHECK( strcmp( settingsIn( "" ).look, "classic" ) == 0 );
		CHECK( strcmp( settingsIn( "Look = Lite\n" ).look, "lite" ) == 0 );
		CHECK( strcmp( settingsIn( "Rings = Off\r\nlook=BUSY\r\n" ).look, "busy" ) == 0 );
		CHECK( !settingsIn( "Rings = Off\r\nlook=BUSY\r\n" ).on );
		CHECK( strcmp( settingsIn( "Look = Classic\nLook = Busy\n" ).look, "classic" ) == 0 );		// the first line of a key counts
		// any name is taken, in small letters; a name no layer has is drawn classic (lookHasLayers, below)
		CHECK( strcmp( settingsIn( "Look = Shiny\n" ).look, "shiny" ) == 0 );
		CHECK( strcmp( settingsIn( "Look = Radar\n" ).look, "radar" ) == 0 );
		CHECK( strcmp( settingsIn( "Rings = Off\n" ).look, "classic" ) == 0 );
		CHECK( strcmp( settingsIn( "Look = \"Soft-Zone\" ; the filled one\r\n" ).look, "soft-zone" ) == 0 );
		CHECK( strcmp( settingsIn( "Look =\nRings = Off\n" ).look, "classic" ) == 0 && !settingsIn( "Look =\nRings = Off\n" ).on );
		CHECK( strcmp( settingsIn( "Look = ???\n" ).look, "classic" ) == 0 );
		// a name longer than a look's is cut, and so names no look
		CHECK( strlen( settingsIn( "Look = this-look-name-is-far-too-long\n" ).look ) == MAX_LOOK_NAME - 1 );
		CHECK( settingsIn( "Look = Busy\n" ).on && !settingsIn( "Look = Busy\n" ).dashesInPieces );
	}

	// ---- whose ring
	{
		CHECK( sideOf( "USA" ) == SIDE_USA && sideOf( "America" ) == SIDE_USA );
		CHECK( sideOf( "China" ) == SIDE_CHINA && sideOf( "GLA" ) == SIDE_GLA && sideOf( "gla" ) == SIDE_GLA );
		CHECK( sideOf( "Civilian" ) == SIDE_NONE && sideOf( "" ) == SIDE_NONE && sideOf( nullptr ) == SIDE_NONE );
		CHECK( sideOf( "ChinaNuke" ) == SIDE_NONE && sideOf( "US" ) == SIDE_NONE );
	}

	// ---- one layer line
	{
		Layer layer;
		CHECK( layerIn( "layer usa busy ground pattern GXRing_usa_ruler.tga -4.5 26 60 8 90 0", layer ) );
		CHECK( layer.side == SIDE_USA && strcmp( layer.look, "busy" ) == 0 && !layer.air && layer.kind == KIND_PATTERN );
		CHECK( strcmp( layer.picture, "GXRing_usa_ruler.tga" ) == 0 );
		CHECK( about( layer.offset, -4.5f ) && about( layer.width, 26.0f ) && about( layer.length, 60.0f ) );
		CHECK( layer.count == 8 && about( layer.turn, 90.0f ) && about( layer.spin, 0.0f ) );

		CHECK( layerIn( "  LAYER  China  Lite  Air  Marks  star.tga  0  20  20  4  +45  1.5\r\n", layer ) );
		CHECK( layer.side == SIDE_CHINA && strcmp( layer.look, "lite" ) == 0 && layer.air && layer.kind == KIND_MARKS );
		CHECK( layer.count == 4 && about( layer.turn, 45.0f ) && about( layer.spin, 1.5f ) );

		CHECK( !layerIn( "", layer ) );
		CHECK( !layerIn( "; layer usa busy ground pattern a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layers usa busy ground pattern a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer mars busy ground pattern a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa classic ground pattern a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy sea pattern a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground dots a.tga 0 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0", layer ) );			// a number short
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 ten 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 0 10 0 0 0", layer ) );			// no width
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 0 0 0 0", layer ) );			// no length
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 900 10 10 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground marks a.tga 0 10 10 0 0 0", layer ) );			// marks, but none
		CHECK( !layerIn( "layer usa busy ground marks a.tga 0 10 10 900 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern ..\\a.tga 0 10 10 0 0 0", layer ) );		// a plain file name only
		CHECK( !layerIn( "layer usa busy ground pattern C:/a.tga 0 10 10 0 0 0", layer ) );
		// a name too long for the layer is no layer (cut short it would name another file), and nothing is written
		// past the name's place
		{
			struct Guarded { Layer layer; char guard[8]; } g;
			memset( &g, 0x5A, sizeof( g ) );
			CHECK( !layerIn( "layer usa busy ground pattern aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.tga 0 10 10 0 0 0", g.layer ) );
			CHECK( !layerIn( "layer usa busy ground pattern aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 0 10 10 0 0 0", g.layer ) );		// 40 letters
			for( int i = 0; i < 8; ++i )
				CHECK( g.guard[i] == 0x5A );
			CHECK( layerIn( "layer usa busy ground pattern aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa 0 10 10 0 0 0", g.layer ) );		// 39 fit
			CHECK( strlen( g.layer.picture ) == MAX_PICTURE_NAME - 1 );
			for( int i = 0; i < 8; ++i )
				CHECK( g.guard[i] == 0x5A );
		}

		// a line a number short takes none from the next line
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0\n7\n", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0\r\n7", layer ) );

		// numbers no layer has
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 999999999999999999999999999999999999999 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0 999999999999999999999999999999999999999", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 99999999999 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 0.00001 0 0 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 5000 0", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0 5000", layer ) );
		CHECK( !layerIn( "layer usa busy ground pattern a.tga 0 10 10 -1 0 0", layer ) );

		// spin is kept to tenths of a turn a minute
		CHECK( layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0 0.26", layer ) );
		CHECK( about( layer.spin, 0.3f ) );
		CHECK( layerIn( "layer usa busy ground pattern a.tga 0 10 10 0 0 5", layer ) );
		CHECK( about( layer.spin, 5.0f ) );

		// a line as written before there were look names: it means what it meant
		Layer L;
		CHECK( layerIn( "layer usa lite ground pattern a.tga -4 8 40 8 0 0", L ) && strcmp( L.look, "lite" ) == 0
			&& L.kind == KIND_PATTERN && L.breathe == 0.0f && !L.live );
		// the new words: any look name, the filled area, breathing, live
		CHECK( layerIn( "layer china Soft-Zone ground fill f.tga 0 250 16 0 0 0 0.55 live", L ) && strcmp( L.look, "soft-zone" ) == 0
			&& L.kind == KIND_FILL && L.breathe == 0.55f && L.live );
		CHECK( layerIn( "layer gla radar ground marks m.tga 0 40 40 4 0 7.5", L ) && L.kind == KIND_MARKS && L.spin == 7.5f );
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 1.5", L ) );					// breathe above 1
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 -0.1", L ) );
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 0.5 alive", L ) );		// unknown last word
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 0.5 live 1", L ) );	// live is the last word
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 live 0.5", L ) );
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 16 0 0 0 0.5 0.5", L ) );
		CHECK( !layerIn( "layer usa this-look-name-is-far-too-long ground pattern a.tga 0 8 40 0 0 0", L ) );
		CHECK( !layerIn( "layer usa aaaaaaaaaaaaaaaaaaaaaaaa ground pattern a.tga 0 8 40 0 0 0", L ) );		// 24 letters
		CHECK( layerIn( "layer usa aaaaaaaaaaaaaaaaaaaaaaa ground pattern a.tga 0 8 40 0 0 0", L ) && strlen( L.look ) == MAX_LOOK_NAME - 1 );
		CHECK( !layerIn( "layer usa so.so ground pattern a.tga 0 8 40 0 0 0", L ) );				// letters, digits, - and _ only
		CHECK( layerIn( "layer usa Look_2-b ground pattern a.tga 0 8 40 0 0 0", L ) && strcmp( L.look, "look_2-b" ) == 0 );
		// live without breathing, breathing without live
		CHECK( layerIn( "layer usa radar ground pattern a.tga 0 8 40 0 0 30 LIVE\r\n", L ) && L.live && L.breathe == 0.0f );
		CHECK( layerIn( "layer usa radar ground pattern a.tga 0 8 40 0 0 0 0.7\n", L ) && !L.live && about( L.breathe, 0.7f ) );
		CHECK( layerIn( "layer usa radar ground pattern a.tga 0 8 40 0 0 0 1", L ) && L.breathe == 1.0f );
		// the words of one line never come from the next
		CHECK( layerIn( "layer usa radar ground pattern a.tga 0 8 40 0 0 0\nlive\n", L ) && !L.live );
		// a fill needs no count, but sane sizes
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 0 16 0 0 0", L ) );
		CHECK( !layerIn( "layer usa a ground fill f.tga 0 250 0 0 0 0", L ) );
	}

	// ---- the whole file: bad lines left out, the order kept, no more than there is room for
	{
		static Layers layers;
		layersIn( "; ring looks\r\n\r\nlayer usa busy ground pattern a.tga 0 10 10 0 0 0\r\nnonsense\r\nlayer gla lite air marks b.tga 0 10 10 4 0 0", layers );
		CHECK( layers.count == 2 );
		CHECK( strcmp( layers.layers[0].picture, "a.tga" ) == 0 && strcmp( layers.layers[1].picture, "b.tga" ) == 0 );
		CHECK( layerOf( layers.layers[0], SIDE_USA, "busy", false ) );
		CHECK( !layerOf( layers.layers[0], SIDE_USA, "busy", true ) );
		CHECK( !layerOf( layers.layers[0], SIDE_USA, "lite", false ) );
		CHECK( !layerOf( layers.layers[0], SIDE_GLA, "busy", false ) );
		CHECK( layerOf( layers.layers[1], SIDE_GLA, "lite", true ) );
		CHECK( !layerOf( layers.layers[1], SIDE_GLA, nullptr, true ) );

		static char many[MAX_LAYERS * 2 * 64];
		many[0] = 0;
		for( int i = 0; i < MAX_LAYERS * 2; ++i )
			strcat( many, "layer usa busy ground pattern a.tga 0 10 10 0 0 0\n" );
		layersIn( many, layers );
		CHECK( layers.count == MAX_LAYERS );

		// the mark some editors put at the start of a file does not cost the first line
		layersIn( "\xEF\xBB\xBF" "layer usa busy ground pattern a.tga 0 10 10 0 0 0\n", layers );
		CHECK( layers.count == 1 );

		layersIn( "", layers );
		CHECK( layers.count == 0 );
		layersIn( nullptr, layers );
		CHECK( layers.count == 0 );

		// an old line and a new one in one file: both read right
		static Layers all;
		layersIn( "layer usa lite ground pattern a.tga -4 8 40 8 0 0\nlayer usa radar ground fill f.tga 0 250 16 0 0 0 0.5 live\n", all );
		CHECK( all.count == 2 && lookHasLayers( all, SIDE_USA, "radar" ) && !lookHasLayers( all, SIDE_USA, "raddar" ) );
		CHECK( all.layers[0].kind == KIND_PATTERN && all.layers[0].breathe == 0.0f && !all.layers[0].live );
		CHECK( all.layers[1].kind == KIND_FILL && all.layers[1].breathe == 0.5f && all.layers[1].live );
		// a look name no layer has (a typo, an old file), or a look another side has: no layers, so the classic ring
		CHECK( lookHasLayers( all, SIDE_USA, "lite" ) && !lookHasLayers( all, SIDE_GLA, "radar" ) );
		CHECK( !lookHasLayers( all, SIDE_USA, "classic" ) && !lookHasLayers( all, SIDE_USA, nullptr ) && !lookHasLayers( all, SIDE_USA, "" ) );

		// only the chosen look's lines are kept; the busy look also needs the lite one, for its faint rings
		const char *three = "layer usa lite ground pattern a.tga 0 10 10 0 0 0\nlayer usa busy ground pattern b.tga 0 10 10 0 0 0\n"
			"layer usa radar ground pattern c.tga 0 10 10 0 0 0\n";
		layersIn( three, all, "radar" );
		CHECK( all.count == 1 && strcmp( all.layers[0].picture, "c.tga" ) == 0 );
		layersIn( three, all, "busy" );
		CHECK( all.count == 2 && strcmp( all.layers[0].picture, "a.tga" ) == 0 && strcmp( all.layers[1].picture, "b.tga" ) == 0 );
		layersIn( three, all, "lite" );
		CHECK( all.count == 1 && strcmp( all.layers[0].picture, "a.tga" ) == 0 );
		layersIn( three, all, "classic" );
		CHECK( all.count == 0 );
		layersIn( three, all, "raddar" );
		CHECK( all.count == 0 );
		layersIn( three, all );
		CHECK( all.count == 3 );

		// more lines than are kept: the chosen look's are not the ones dropped
		CHECK( manyLinesKeepLast() );
	}

	// ---- sizes follow the ring, within limits
	{
		CHECK( about( sizeOf( SIZE_RADIUS ), 1.0f ) );
		CHECK( about( sizeOf( 10.0f ), SIZE_SMALLEST ) && about( sizeOf( 5000.0f ), SIZE_BIGGEST ) );
		CHECK( sizeOf( 200.0f ) < 1.0f && sizeOf( 300.0f ) > 1.0f );
	}

	// ---- repeats of a pattern
	{
		CHECK( repeatsOf( 100.0f, 62.83f, 0 ) == 10 );
		CHECK( repeatsOf( 1.0f, 500.0f, 0 ) == 1 );
		CHECK( repeatsOf( 100.0f, 0.0f, 0 ) == 1 );
		CHECK( repeatsOf( 3000.0f, 0.001f, 0 ) == MAX_REPEATS );
		CHECK( repeatsOf( 3000.0f, 0.001f, 8 ) == MAX_REPEATS );
		CHECK( repeatsOf( 0.0f, 10.0f, 8 ) == 8 );
		CHECK( repeatsOf( 100.0f, 62.83f, 4 ) == 12 );			// 10 made a multiple of 4
		CHECK( repeatsOf( 100.0f, 62.83f, 8 ) == 8 );
		CHECK( repeatsOf( 1.0f, 500.0f, 8 ) == 8 );
		for( float radius = 20.0f; radius < 900.0f; radius += 37.0f )
			CHECK( repeatsOf( radius, 41.0f, 4 ) % 4 == 0 && repeatsOf( radius, 41.0f, 4 ) >= 4 );
	}

	// ---- how much of the turn a mark covers
	{
		CHECK( about( markTurn( 100.0f, 50.0f ), 0.5f ) );
		CHECK( about( markTurn( 10.0f, 500.0f ), 1.5707963f ) );		// never more than a quarter turn
		CHECK( about( markTurn( 0.0f, 50.0f ), 0.0f ) );
	}

	// ---- which look a ring wears
	{
		CHECK( strcmp( lookFor( "busy", true, SIDE_USA, false ), "busy" ) == 0 );
		CHECK( strcmp( lookFor( "busy", true, SIDE_USA, true ), "lite" ) == 0 );			// a crowd of rings stays readable
		CHECK( strcmp( lookFor( "lite", true, SIDE_GLA, false ), "lite" ) == 0 );
		CHECK( strcmp( lookFor( "lite", true, SIDE_GLA, true ), "lite" ) == 0 );
		CHECK( strcmp( lookFor( "radar", true, SIDE_USA, true ), "radar" ) == 0 );		// the new looks stay themselves
		CHECK( strcmp( lookFor( "radar", true, SIDE_USA, false ), "radar" ) == 0 );
		CHECK( isClassic( lookFor( "classic", true, SIDE_CHINA, false ) ) );
		CHECK( isClassic( lookFor( "busy", false, SIDE_USA, false ) ) );		// an enemy's ring
		CHECK( isClassic( lookFor( "radar", false, SIDE_USA, false ) ) );
		CHECK( isClassic( lookFor( "busy", true, SIDE_NONE, false ) ) );		// a side with no ring of its own
		CHECK( isClassic( lookFor( nullptr, true, SIDE_USA, false ) ) );
		CHECK( isClassic( "classic" ) && isClassic( nullptr ) && isClassic( "" ) && !isClassic( "lite" ) && !isClassic( "classics" ) );
	}

	if( s_failed == 0 )
		printf( "ring looks: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
