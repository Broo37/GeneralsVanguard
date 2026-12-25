// Compiles Common/GXSubtitle.h alone (no engine) and checks the mission subtitle rules.
//   cl /nologo /std:c++20 /W4 /WX /EHsc /I <src>\Core\GameEngine\Include /Fe:gxsubtitle_test.exe ci\gxsubtitle_test.cpp

#include <cstdio>
#include <cwchar>

#include "Common/GXSubtitle.h"

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while (0)

int main()
{
	using namespace GXSubtitle;

	// the mark and the blanks around it go, the words stay
	CHECK( wcscmp( spoken( L"*Fast movers in-bound" ), L"Fast movers in-bound" ) == 0 );
	CHECK( wcscmp( spoken( L" * \tI'm hit!" ), L"I'm hit!" ) == 0 );
	CHECK( wcscmp( spoken( L"No mark at all" ), L"No mark at all" ) == 0 );
	CHECK( wcscmp( spoken( L"**" ), L"" ) == 0 );
	CHECK( wcscmp( spoken( nullptr ), L"" ) == 0 );
	CHECK( wcscmp( spoken( L"*Range 300 * closing" ), L"Range 300 * closing" ) == 0 );	// only the front mark

	// nothing to read: no words, or a stage direction alone
	CHECK( worthShowing( L"*General, we are under attack" ) );
	CHECK( !worthShowing( L"*" ) );
	CHECK( !worthShowing( L"  \r\n" ) );
	CHECK( !worthShowing( nullptr ) );
	CHECK( !worthShowing( L"<Cheering>" ) );
	CHECK( !worthShowing( L"*<Cheering> \n" ) );
	CHECK( worthShowing( L"<static> Echo one, come in" ) );
	CHECK( worthShowing( L"< 300 metres" ) );	// no closing mark: words

	// reading time: never shorter or longer than the limits, longer lines stay longer
	CHECK( showMs( 0 ) == SHORTEST_MS );
	CHECK( showMs( 8 ) == SHORTEST_MS );
	CHECK( showMs( 50 ) == 1800 + 60 * 50 );
	CHECK( showMs( 100 ) > showMs( 50 ) );
	CHECK( showMs( 349 ) == LONGEST_MS );
	CHECK( showMs( (size_t)-1 ) == LONGEST_MS );

	// a new line: the first free slot, else the one showing longest
	{
		bool live[SLOTS] = { true, false, true };
		unsigned int age[SLOTS] = { 100, 0, 900 };
		CHECK( slotFor( live, age ) == 1 );
		live[1] = true;
		age[1] = 50;
		CHECK( slotFor( live, age ) == 2 );
		age[0] = 5000;
		CHECK( slotFor( live, age ) == 0 );
		bool none[SLOTS] = { false, false, false };
		CHECK( slotFor( none, age ) == 0 );
	}

	// full, then fading over the last moments, then gone
	CHECK( alphaAt( 0, 3000 ) == 255 );
	CHECK( alphaAt( 2600, 3000 ) == 255 );
	CHECK( alphaAt( 2800, 3000 ) == 127 );
	CHECK( alphaAt( 3000, 3000 ) == 0 );
	CHECK( alphaAt( 9000, 3000 ) == 0 );
	CHECK( alphaAt( 0, 0 ) == 0 );

	if (s_failed == 0)
		printf( "GXSubtitle.h: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
