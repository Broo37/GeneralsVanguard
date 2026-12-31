// Host test for the favourite maps rules. No engine needed:
//   cl /std:c++17 /EHsc /nologo /W4 /I GeneralsMD\Code\GameEngine\Include tests\gx\favourite_maps_test.cpp && favourite_maps_test.exe
// Exit code 0 = all checks passed; each failed check prints its line. "favourite_maps_test.exe show" draws the star.

#include "GameClient/GXFavouriteMaps.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXFavouriteMaps;

static std::vector<int> picture( int size, double line )
{
	std::vector<int> dots( size * size, 0 );
	const std::vector<Run> runs = starRuns( size, line );
	for (size_t i = 0; i < runs.size(); ++i)
	{
		CHECK( runs[i].x >= 0 && runs[i].y >= 0 && runs[i].w > 0 && runs[i].x + runs[i].w <= size && runs[i].y < size );
		CHECK( runs[i].alpha > 0 && runs[i].alpha <= 255 );
		for (int k = 0; k < runs[i].w; ++k)
		{
			CHECK( dots[runs[i].y * size + runs[i].x + k] == 0 );		// no pixel drawn twice
			dots[runs[i].y * size + runs[i].x + k] = runs[i].alpha;
		}
	}
	return dots;
}

int main( int argc, char ** )
{
	// a map of the player's own folder goes by its folder, so it survives a renamed account; the game's by its path
	CHECK( nameOf( "c:\\x\\maps\\china01 chaos tank\\china01 chaos tank.map", "china01 chaos tank" ) == "my:china01 chaos tank" );
	CHECK( nameOf( "maps\\alpine assault\\alpine assault.map", "" ) == "game:maps\\alpine assault\\alpine assault.map" );

	// what is written is read back, whatever is in a folder's name
	Names names;
	CHECK( toggle( names, "my:gla06 chaos stealth ver2 - demolition" ) );
	CHECK( toggle( names, "my:a = b; c # d" ) );
	CHECK( toggle( names, "game:maps\\alpine assault\\alpine assault.map" ) );
	CHECK( names.size() == 3 );
	CHECK( parse( format( names ) ) == names );
	CHECK( !toggle( names, "my:a = b; c # d" ) );		// the second click takes the star away
	CHECK( names.size() == 2 && parse( format( names ) ) == names );

	// a hand-made or damaged file
	CHECK( parse( "" ).empty() );
	CHECK( parse( "my:\r\ngame:\r\n# my maps\r\n\r\nsomething" ).empty() );
	CHECK( parse( "my:one\nmy:two\r\nmy:one" ).size() == 2 );

	// where the list stands after a star
	CHECK( topRowAfter( 0, 5, 0 ) == 0 );			// at the top: the map is seen arriving
	CHECK( topRowAfter( 40, 45, 2 ) == 41 );	// one row more above: the rows under the mouse do not move
	CHECK( topRowAfter( 40, 45, 60 ) == 40 );
	CHECK( topRowAfter( 1, 1, 30 ) == 1 );
	CHECK( topRowAfter( 40, 3, 60 ) == 39 );

	// the star: solid inside, empty corners, the same on both sides, smooth edges
	for (int size = 9; size <= 40; ++size)
	{
		const std::vector<int> full = picture( size, 0.0 ), line = picture( size, 1.5 );
		int soft = 0, fullSum = 0, lineSum = 0;
		for (int y = 0; y < size; ++y)
			for (int x = 0; x < size; ++x)
			{
				const int a = full[y * size + x], b = full[y * size + size - 1 - x];
				CHECK( a - b <= 8 && b - a <= 8 );
				CHECK( line[y * size + x] <= a );
				soft += a > 0 && a < 255;
				fullSum += a;
				lineSum += line[y * size + x];
			}
		CHECK( full[size / 2 * size + size / 2] == 255 );
		CHECK( full[0] == 0 && full[size - 1] == 0 && full[size * size - size / 2 - 1] < 255 );
		CHECK( soft > 8 );
		CHECK( lineSum > 0 && lineSum < fullSum );
		if (size >= 16)
			CHECK( line[size / 2 * size + size / 2] == 0 );		// hollow
	}
	CHECK( starRuns( 3, 0.0 ).empty() );

	if (argc > 1)
	{
		const std::vector<int> full = picture( 20, 0.0 ), line = picture( 20, 1.5 );
		for (int y = 0; y < 20; ++y)
		{
			for (int x = 0; x < 40; ++x)
				printf( "%c", " .:*#"[ ( x < 20 ? full[y * 20 + x] : line[y * 20 + x - 20] ) * 4 / 255 ] );
			printf( "\n" );
		}
		printf( "pieces: %d full, %d outline\n", (int)starRuns( 20, 0.0 ).size(), (int)starRuns( 20, 1.5 ).size() );
	}

	printf( s_failed ? "%d checks FAILED\n" : "all checks passed\n", s_failed );
	return s_failed != 0;
}
