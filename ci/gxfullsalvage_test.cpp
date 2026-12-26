// Compiles Common/GXFullSalvage.h alone (no engine) and checks the three settings, which command sets are a Black
// Market's, the slot the button takes and the words the code carries.
//   cl /nologo /std:c++20 /W4 /WX /EHsc /I <src>\Core\GameEngine\Include /Fe:gxfullsalvage_test.exe ci\gxfullsalvage_test.cpp

#include <cstdio>
#include <cwchar>

#include "Common/GXFullSalvage.h"

static int s_failed = 0;

#define CHECK( what ) \
	do { if (!(what)) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while (0)

int main()
{
	using namespace GXFullSalvage;

	// nothing set, or no file at all: no button, the usual price and time
	Settings s = parse( "" );
	CHECK( !s.on && s.cost == 4000 && s.seconds == 60 );
	s = parse( nullptr );
	CHECK( !s.on && s.cost == 4000 && s.seconds == 60 );

	// the three lines among the file's other keys, with both line endings
	s = parse( "RingsOff = 1\r\nFullSalvageUpgrade = 1\r\nFullSalvageCost = 2500\r\nFullSalvageSeconds = 30\r\n" );
	CHECK( s.on && s.cost == 2500 && s.seconds == 30 );
	s = parse( "FullSalvageUpgrade=0\nFullSalvageCost=1\n" );
	CHECK( !s.on && s.cost == 1 && s.seconds == 60 );

	// the key in any case, blanks around it, the last line wins, a value that is no number changes nothing
	CHECK( parse( "  fullsalvageupgrade\t=  1" ).on );
	CHECK( !parse( "FullSalvageUpgrade = 1\nFullSalvageUpgrade = 0\n" ).on );
	CHECK( parse( "FullSalvageUpgrade = 1\nFullSalvageUpgrade = yes\n" ).on );
	CHECK( parse( "FullSalvageCost = lots\n" ).cost == 4000 );

	// a comment, a longer key that only starts the same, a line without '=' are not the key
	CHECK( !parse( "; FullSalvageUpgrade = 1\n# FullSalvageUpgrade = 1\n" ).on );
	CHECK( !parse( "FullSalvageUpgradeX = 1\n" ).on );
	CHECK( !parse( "FullSalvageUpgrade 1\n" ).on );
	CHECK( !parse( "XFullSalvageUpgrade = 1\n" ).on );
	CHECK( parse( "\xEF\xBB\xBF" "FullSalvageUpgrade = 1\n" ).on );

	// a price or a time out of range is pulled back in: never a negative price, never a zero time
	CHECK( parse( "FullSalvageCost = -500\n" ).cost == 0 );
	CHECK( parse( "FullSalvageCost = 99999999\n" ).cost == 100000 );
	CHECK( parse( "FullSalvageSeconds = 0\n" ).seconds == 1 );
	CHECK( parse( "FullSalvageSeconds = -3\n" ).seconds == 1 );
	CHECK( parse( "FullSalvageSeconds = 999999\n" ).seconds == 3600 );

	// every general's Black Market, in any case; not the fake building, not another building
	CHECK( isBlackMarketSet( "GLABlackMarketCommandSet" ) );
	CHECK( isBlackMarketSet( "Slth_GLABlackMarketCommandSet" ) );
	CHECK( isBlackMarketSet( "Chem_GLABlackMarketCommandSet" ) );
	CHECK( isBlackMarketSet( "Demo_GLABlackMarketCommandSet" ) );
	CHECK( isBlackMarketSet( "Demo_GLABlackMarketCommandSetUpgrade" ) );
	CHECK( isBlackMarketSet( "Salv_GLABlackMarketCommandSet" ) );
	CHECK( isBlackMarketSet( "slth_glablackmarketcommandset" ) );
	CHECK( !isBlackMarketSet( "FakeGLABlackMarketCommandSet" ) );
	CHECK( !isBlackMarketSet( "Slth_FakeGLABlackMarketCommandSet" ) );
	CHECK( !isBlackMarketSet( "GLAScudStormCommandSet" ) );
	CHECK( !isBlackMarketSet( "GLABlackMarket" ) );
	CHECK( !isBlackMarketSet( "" ) );
	CHECK( !isBlackMarketSet( nullptr ) );

	// the first free slot of the visible ones; a full set has none; a free slot past the visible ones does not count
	bool used[18] = { true, true, true, false, true, false };
	CHECK( freeSlot( used, 18, 12 ) == 3 );
	used[3] = true;
	CHECK( freeSlot( used, 18, 12 ) == 5 );
	for (int i = 0; i < 12; ++i)
		used[i] = true;
	CHECK( freeSlot( used, 18, 12 ) == -1 );
	CHECK( freeSlot( used, 18, 18 ) == 12 );
	CHECK( freeSlot( nullptr, 18, 12 ) == -1 );
	CHECK( freeSlot( used, 0, 12 ) == -1 );

	// the words: the three labels, nothing else, and no '&' (it would take a key on the keyboard)
	CHECK( codeText( "UPGRADE:GXFullSalvage" ) != nullptr && wcscmp( codeText( "UPGRADE:GXFullSalvage" ), L"Full Salvage" ) == 0 );
	CHECK( codeText( "CONTROLBAR:GXFullSalvage" ) != nullptr && wcschr( codeText( "CONTROLBAR:GXFullSalvage" ), L'&' ) == nullptr );
	CHECK( codeText( "CONTROLBAR:ToolTipGXFullSalvage" ) != nullptr && wcschr( codeText( "CONTROLBAR:ToolTipGXFullSalvage" ), L'%' ) == nullptr );
	CHECK( codeText( "CONTROLBAR:UpgradeGLAExtraSalvage" ) == nullptr );
	CHECK( codeText( "" ) == nullptr );
	CHECK( codeText( nullptr ) == nullptr );

	if (s_failed == 0)
		printf( "gxfullsalvage_test: all passed\n" );
	return s_failed == 0 ? 0 : 1;
}
