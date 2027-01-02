// Host test for the lists of a pack (gxlists.txt). No engine needed:
//   cl /std:c++17 /EHsc /nologo /I Core\GameEngine\Include tests\gx\pack_lists_test.cpp && pack_lists_test.exe
// Exit code 0 = all checks passed; each failed check prints its line. What each look makes of its section: big_blast_test.cpp,
// toxin_fog_core_test.cpp, battlefield_looks_core_test.cpp, user_pictures_test.cpp, portrait_core_test.cpp.

#include "Common/GXPackLists.h"

#include <cstdio>

static int s_failed = 0;
#define CHECK( what ) do { if( !( what ) ) { ++s_failed; printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

using namespace GXPackLists;

int main()
{
	// a start without a file, and files with nothing in them
	CHECK( lists().names() == 0 && lists().sections() == 0 && lists().find( GAS, "My_Mist" ) == nullptr );
	for( const char *text : { "", "\n\n  \n", "; only a comment\n", "[Gas]", "[", "[]", "=", "Name = Before any section" } )
		CHECK( parse( text ).names() == 0 );

	// lines, comments, spacing, case, Windows line ends, Notepad's mark
	Lists l = parse( "\xEF\xBB\xBF; my mod\r\n[ nukeBLASTS ]  ; big\r\n\tMy_BigNuke=Big 1.3;comment\r\n  My_Shell \t=\t Small   0.46\t2.0  \r\n;Gone = Big\r\n[HELICOPTERS]\r\ngyro = yes" );
	CHECK( l.names() == 3 && l.sections() == 2 );
	const Entry *e = l.find( NUKE_BLASTS, "MY_BIGNUKE" );
	float n[2] = { 0.0f, 0.0f };
	CHECK( e != nullptr && e->name == "My_BigNuke" && e->has( "big" ) && !e->has( "Small" ) && e->numbers( n, 2 ) == 1 && n[0] == 1.3f && n[1] == 0.0f );
	e = l.find( NUKE_BLASTS, "My_Shell" );
	CHECK( e != nullptr && e->values.size() == 3 && e->numbers( n, 2 ) == 2 && n[0] == 0.46f && n[1] == 2.0f );
	CHECK( e != nullptr && e->numbers( n, 1 ) == 2 );		// more than asked for: counted, not written
	CHECK( l.find( NUKE_BLASTS, "My_Shel" ) == nullptr && l.find( NUKE_BLASTS, "My_Shells" ) == nullptr && l.find( NUKE_BLASTS, "Gone" ) == nullptr );
	CHECK( l.find( NUKE_PARTS, "My_Shell" ) == nullptr && l.find( NUKE_BLASTS, nullptr ) == nullptr && l.find( NUKE_BLASTS, "" ) == nullptr );
	CHECK( l.find( HELICOPTERS, "Gyro" ) != nullptr );

	// every section has its name
	for( int s = 0; s < SECTION_COUNT; ++s )
	{
		l = parse( std::string( "[" ) + sectionName( s ) + "]\nA = B\n" );
		CHECK( l.names() == 1 && l.of[s].size() == 1 );
	}

	// the pictures' sections: a file, its side and its edge; a word; two words behind a '*'
	l = parse( "[LogoPictures]\nMy_Logo = My_File2.tga 512\n[GeneralPictures]\nMy_Icon = My_File.tga 128 16\n[MedalPictures]\nMy_Medal = tank\n"
		"[PortraitPictures]\nMy_Tank_L = None\n[PortraitFacing]\nMy_Tank_* = Left Front\n" );
	CHECK( l.names() == 5 && l.sections() == 5 );
	e = l.exact( LOGO_PICTURES, "my_logo" );
	CHECK( e != nullptr && e->values[0] == "My_File2.tga" && e->numbers( n, 2 ) == 1 && n[0] == 512.0f );
	e = l.exact( GENERAL_PICTURES, "My_Icon" );
	CHECK( e != nullptr && e->numbers( n, 2 ) == 2 && n[0] == 128.0f && n[1] == 16.0f );
	CHECK( l.exact( MEDAL_PICTURES, "My_Medal" ) != nullptr && l.exact( PORTRAIT_PICTURES, "My_Tank_L" ) != nullptr );
	e = l.find( PORTRAIT_FACING, "My_Tank_W" );
	CHECK( e != nullptr && e->values.size() == 2 && e->values[1] == "Front" );

	// a newer file: a section this exe does not know swallows its lines; lines without '=', a name or a value are left out
	l = parse( "[Gas]\nA = Viral Cloud\n[Weather]\nB = Viral Cloud\n[Gas]\nC = Viral Cloud\nD\nE =\n= F\n" );
	CHECK( l.names() == 2 && l.find( GAS, "A" ) != nullptr && l.find( GAS, "B" ) == nullptr && l.find( GAS, "C" ) != nullptr );

	// a name given twice: the last one, in the first one's place
	l = parse( "[GasPictures]\nRed = 1 0 0\nBlue = 0 0 1\nRED = 1 0.2 0.2\n" );
	CHECK( l.names() == 2 && l.of[GAS_PICTURES][0].values[1] == "0.2" );

	// '*': any ending, the whole name first, then the first line that fits
	l = parse( "[NukeParts]\nMy_* = Cloud\nMy_Flash* = Flash\nMy_Flash2 = Haze\n* = None\n" );
	CHECK( l.find( NUKE_PARTS, "My_Flash2" )->has( "Haze" ) && l.find( NUKE_PARTS, "my_flash3" )->has( "Cloud" ) && l.find( NUKE_PARTS, "My_" )->has( "Cloud" ) );
	CHECK( l.find( NUKE_PARTS, "My" ) == nullptr && l.find( NUKE_PARTS, "Other" ) == nullptr && l.exact( NUKE_PARTS, "My_Ring" ) == nullptr );

	// numbers: the very ones the same text would be in C++
	float v = -1.0f;
	CHECK( toNumber( "0.32", v ) && v == 0.32f && toNumber( "2.4", v ) && v == 2.4f && toNumber( "0.05", v ) && v == 0.05f && toNumber( ".5", v ) && v == 0.5f && toNumber( "1", v ) && v == 1.0f );
	for( const char *not_one : { "", ".", "-1", "1e5", "1,5", "1.2.3", "Big", "1234567890123" } )
		CHECK( !toNumber( not_one, v ) );

	// the fires: no tint without a word for it, the engine's colours unless the file has three numbers
	Fire f = fireOf( Lists() );
	CHECK( !f.tint && f.first.empty() );
	f = fireOf( parse( "[Fire]\nEmberColour = 0.5 0.5 0.5\nGreyFirePicture = No\n" ) );
	CHECK( !f.tint );
	f = fireOf( parse( "[Fire]\nGreyFirePicture = Yes\n" ) );
	CHECK( f.tint && f.ember[0] == 1.0f && f.ember[1] == 0.25f && f.ember[2] == 0.05f && f.fire[0] == 1.0f && f.fire[1] == 0.55f && f.fire[2] == 0.15f );
	f = fireOf( parse( "[Fire]\ngreyfirepicture = yes\nEmberColour = 0.5 0.4 0.3\nFireColour = 1 1\nFirstFire = My_TankFire\n" ) );
	CHECK( f.tint && f.ember[0] == 0.5f && f.ember[2] == 0.3f && f.fire[1] == 0.55f && f.first == "My_TankFire" );

	if( s_failed == 0 )
		printf( "pack_lists_test: all checks passed\n" );
	return s_failed == 0 ? 0 : 1;
}
