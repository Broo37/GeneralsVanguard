// Host test for the card of a pack (GXPack.ini) and for the archive it can leave out. No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\pack_card_test.cpp && pack_card_test.exe
// Exit code 0 = all checks passed; each failed check prints its line.

#include "Common/GXPackCard.h"
#include "../../Core/GameEngineDevice/Include/StdDevice/Common/GXArchiveMount.h"	// by path: the test build gives one include folder

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXPackCard;

static bool is( const Card &card, const char *name, const char *version, bool communityPatch )
{
	return card.name == name && card.version == version && card.communityPatch == communityPatch;
}

int main()
{
	// all keys
	CHECK( is( parse( "Name = My Pack\nVersion = 1.2\nCommunityPatch = No\n" ), "My Pack", "1.2", false ) );
	CHECK( is( parse( "Name = My Pack\nVersion = 1.2\nCommunityPatch = Yes\n" ), "My Pack", "1.2", true ) );

	// nothing, and keys that are missing
	CHECK( is( parse( "" ), "", "", true ) );
	CHECK( is( parse( "\n\n  \n" ), "", "", true ) );
	CHECK( is( parse( "Name = My Pack" ), "My Pack", "", true ) );
	CHECK( is( parse( "CommunityPatch = no" ), "", "", false ) );
	CHECK( is( parse( "Name =\nVersion" ), "", "", true ) );

	// comments
	CHECK( is( parse( "; Name = Other\nName = My Pack ; the name\n  ;CommunityPatch = No\n" ), "My Pack", "", true ) );
	CHECK( is( parse( "CommunityPatch = No ; not under this one" ), "", "", false ) );

	// odd spacing and case
	CHECK( is( parse( "\t nAmE=My Pack  \n   VERSION\t=\t 2 \ncommunitypatch   =nO" ), "My Pack", "2", false ) );
	CHECK( is( parse( "COMMUNITYPATCH=YES" ), "", "", true ) );

	// a section line, unknown keys, a value that is neither Yes nor No, a value with '=' in it, a key given twice
	CHECK( is( parse( "[Pack]\nName = My Pack\nColour = Red\n" ), "My Pack", "", true ) );
	CHECK( is( parse( "CommunityPatch = maybe" ), "", "", true ) );
	CHECK( is( parse( "Name = A=B" ), "A=B", "", true ) );
	CHECK( is( parse( "Name = One\nName = Two" ), "Two", "", true ) );

	// Windows line ends, and the mark Notepad puts in front
	CHECK( is( parse( "[Pack]\r\nName = My Pack\r\nVersion = 1.2\r\nCommunityPatch = No\r\n" ), "My Pack", "1.2", false ) );
	CHECK( is( parse( "\xEF\xBB\xBFName = My Pack\r\n" ), "My Pack", "", true ) );

	// what the player sees
	CHECK( title( parse( "Name = My Pack\nVersion = 1.2" ) ) == "My Pack 1.2" );
	CHECK( title( parse( "Name = My Pack" ) ) == "My Pack" );
	CHECK( title( parse( "Version = 1.2" ) ).empty() );

	// a start without -pack
	CHECK( !started().folderGiven && !started().hasCard && started().card.communityPatch );

	// which archive is left out, and only when the card says so
	using namespace GXArchiveMount;
	const char *const patch = "C:\\Game\\GeneralsXPatch\\500_900_communitypatch_coreini.BIG";
	CHECK( leaveOutCommunityPatch( false, patch, "overlay" ) );
	CHECK( leaveOutCommunityPatch( false, "500_900_CommunityPatch_CoreINI.big", "game folder" ) );
	CHECK( !leaveOutCommunityPatch( true, patch, "overlay" ) );
	CHECK( !leaveOutCommunityPatch( false, "GeneralsXPatch/!GXUI.big", "overlay" ) );
	CHECK( !leaveOutCommunityPatch( false, nullptr, "overlay" ) );
	CHECK( isOverlayArchiveName( patch ) );
	CHECK( isOverlayArchiveName( "x/!gxui.big" ) );
	CHECK( !isOverlayArchiveName( "!GXBalance.big" ) );
	CHECK( !isOverlayArchiveName( nullptr ) );

	if( s_failed == 0 )
		printf( "pack_card_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
