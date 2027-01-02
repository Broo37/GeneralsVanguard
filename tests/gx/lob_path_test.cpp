// Host test for the path of a lobbed projectile at 60 ticks. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\lob_path_test.cpp && lob_path_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXLobPath.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXLobPath;

struct P
{
	float x, y, z;
};

static bool is( const P &p, float x, float y, float z )
{
	return p.x == x && p.y == y && p.z == z;
}

static bool same( const P &a, const P &b )
{
	return is( a, b.x, b.y, b.z );
}

static bool middle( const P &p, const P &a, const P &b )
{
	return is( p, ( a.x + b.x ) * 0.5f, ( a.y + b.y ) * 0.5f, ( a.z + b.z ) * 0.5f );
}

int main()
{
	CHECK( gxLobCoarseCount( 0 ) == 0 );
	CHECK( gxLobCoarseCount( 1 ) == 1 );
	CHECK( gxLobCoarseCount( 2 ) == 1 );
	CHECK( gxLobCoarseCount( 3 ) == 2 );
	CHECK( gxLobCoarseCount( 4 ) == 2 );
	CHECK( gxLobCoarseCount( 9 ) == 5 );
	CHECK( gxLobCoarseCount( 10 ) == 5 );

	const P untouched = { -1.0f, -2.0f, -3.0f };
	const P start = { 0.0f, 0.0f, 0.0f };
	const P two[2] = { { 87.0f, 0.0f, 210.0f }, { 175.0f, 0.0f, 0.0f } };

	// the points after the start
	{
		P fine[5] = { untouched, untouched, untouched, untouched, untouched };
		gxLobFinePoints( start, two, 2, fine, 0 );
		CHECK( same( fine[0], untouched ) );

		gxLobFinePoints( start, two, 2, fine, 4 );
		CHECK( is( fine[0], 43.5f, 0.0f, 105.0f ) );
		CHECK( is( fine[1], 87.0f, 0.0f, 210.0f ) );
		CHECK( is( fine[2], 131.0f, 0.0f, 105.0f ) );
		CHECK( is( fine[3], 175.0f, 0.0f, 0.0f ) );
		CHECK( same( fine[4], untouched ) );

		gxLobFinePoints( start, two, 2, fine, 3 );
		CHECK( same( fine[2], two[1] ) );

		gxLobFinePoints( start, two + 1, 1, fine, 1 );
		CHECK( same( fine[0], two[1] ) );
	}

	P coarse[6];
	for( int k = 0; k < 6; ++k )
		coarse[k] = { 10.0f * k, 3.0f * k, static_cast<float>( k * ( 5 - k ) ) };

	{
		P fine[10];
		gxLobFinePoints( start, coarse, 5, fine, 10 );
		for( int k = 0; k < 5; ++k )
			CHECK( same( fine[2 * k + 1], coarse[k] ) );
	}

	// the whole path, coarse point 0 is the gun: a fast bullet goes straight, there is no lob to see
	{
		const P shot[2] = { { 0.0f, 0.0f, 10.0f }, { 175.0f, 0.0f, 20.0f } };
		P fine[5] = { untouched, untouched, untouched, untouched, untouched };
		gxLobFinePath( shot, fine, 0 );
		CHECK( same( fine[0], untouched ) );

		gxLobFinePath( shot, fine, 4 );
		CHECK( same( fine[0], shot[0] ) );
		CHECK( is( fine[1], 87.5f, 0.0f, 15.0f ) );
		CHECK( same( fine[2], shot[1] ) );
		CHECK( same( fine[3], shot[1] ) );
		CHECK( same( fine[4], untouched ) );
	}

	// every second tick is the 30-tick position, the ticks between are half way, the end is the target
	for( int count = 3; count <= 11; ++count )
	{
		P fine[12];
		fine[count] = untouched;
		const int coarseCount = gxLobCoarseCount( count );
		gxLobFinePath( coarse, fine, count );
		for( int k = 0; k < coarseCount; ++k )
			CHECK( same( fine[2 * k], coarse[k] ) );
		for( int k = 0; k + 1 < coarseCount; ++k )
			CHECK( middle( fine[2 * k + 1], coarse[k], coarse[k + 1] ) );
		CHECK( same( fine[count - 1], coarse[coarseCount - 1] ) );
		CHECK( same( fine[count], untouched ) );
	}

	if( s_failed == 0 )
		printf( "lob_path_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
