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

int main()
{
	using namespace GXRingMath;

	// ---- GXRings.ini: the look, beside the older keys
	{
		CHECK( settingsIn( "" ).look == LOOK_CLASSIC );
		CHECK( settingsIn( "Look = Lite\n" ).look == LOOK_LITE );
		CHECK( settingsIn( "Rings = Off\r\nlook=BUSY\r\n" ).look == LOOK_BUSY );
		CHECK( !settingsIn( "Rings = Off\r\nlook=BUSY\r\n" ).on );
		CHECK( settingsIn( "Look = Classic\nLook = Busy\n" ).look == LOOK_CLASSIC );		// the first line of a key counts
		CHECK( settingsIn( "Look = Shiny\n" ).look == LOOK_CLASSIC );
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
		CHECK( layer.side == SIDE_USA && layer.look == LOOK_BUSY && !layer.air && !layer.marks );
		CHECK( strcmp( layer.picture, "GXRing_usa_ruler.tga" ) == 0 );
		CHECK( about( layer.offset, -4.5f ) && about( layer.width, 26.0f ) && about( layer.length, 60.0f ) );
		CHECK( layer.count == 8 && about( layer.turn, 90.0f ) && about( layer.spin, 0.0f ) );

		CHECK( layerIn( "  LAYER  China  Lite  Air  Marks  star.tga  0  20  20  4  +45  1.5\r\n", layer ) );
		CHECK( layer.side == SIDE_CHINA && layer.look == LOOK_LITE && layer.air && layer.marks );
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
	}

	// ---- the whole file: bad lines left out, the order kept, no more than there is room for
	{
		static Layers layers;
		layersIn( "; ring looks\r\n\r\nlayer usa busy ground pattern a.tga 0 10 10 0 0 0\r\nnonsense\r\nlayer gla lite air marks b.tga 0 10 10 4 0 0", layers );
		CHECK( layers.count == 2 );
		CHECK( strcmp( layers.layers[0].picture, "a.tga" ) == 0 && strcmp( layers.layers[1].picture, "b.tga" ) == 0 );
		CHECK( layerOf( layers.layers[0], SIDE_USA, LOOK_BUSY, false ) );
		CHECK( !layerOf( layers.layers[0], SIDE_USA, LOOK_BUSY, true ) );
		CHECK( !layerOf( layers.layers[0], SIDE_USA, LOOK_LITE, false ) );
		CHECK( !layerOf( layers.layers[0], SIDE_GLA, LOOK_BUSY, false ) );
		CHECK( layerOf( layers.layers[1], SIDE_GLA, LOOK_LITE, true ) );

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
		CHECK( lookFor( LOOK_BUSY, true, SIDE_USA, false ) == LOOK_BUSY );
		CHECK( lookFor( LOOK_BUSY, true, SIDE_USA, true ) == LOOK_LITE );			// a crowd of rings stays readable
		CHECK( lookFor( LOOK_LITE, true, SIDE_GLA, false ) == LOOK_LITE );
		CHECK( lookFor( LOOK_LITE, true, SIDE_GLA, true ) == LOOK_LITE );
		CHECK( lookFor( LOOK_CLASSIC, true, SIDE_CHINA, false ) == LOOK_CLASSIC );
		CHECK( lookFor( LOOK_BUSY, false, SIDE_USA, false ) == LOOK_CLASSIC );		// an enemy's ring
		CHECK( lookFor( LOOK_BUSY, true, SIDE_NONE, false ) == LOOK_CLASSIC );		// a side with no ring of its own
	}

	if( s_failed == 0 )
		printf( "ring looks: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
