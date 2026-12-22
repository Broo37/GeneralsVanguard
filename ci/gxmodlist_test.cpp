// Fork only: a stand-alone test of GameClient/GXModList.h (the rows of the main menu's MODS list). Not part of Generals
// Vanguard and never in a pull request. Built and run by .github/workflows/test-modlist.yml against any branch's header.

#include "GameClient/GXModList.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace GXModList;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static std::string show( const std::vector<Row> &rows )
{
	std::string out;
	for( size_t i = 0; i < rows.size(); ++i )
		out += rows[i].group + "/" + rows[i].name + "/" + std::to_string( rows[i].archives ) + "\n";
	return out;
}

static std::vector<NameLine> parse( const std::string &text )
{
	return parseNames( text.data(), text.size() );
}

static Mounted at( const char *path, bool overlay = false )
{
	Mounted m;
	m.path = path;
	m.overlay = overlay;
	return m;
}

static const char *const MOD = "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\";

static std::vector<Mounted> chaosLike( void )
{
	std::vector<Mounted> m;
	m.push_back( at( "INIZH.big" ) );
	m.push_back( at( "C:\\Game\\W3DZH.big" ) );
	m.push_back( at( "C:\\Game\\MapsZH.big" ) );
	m.push_back( at( "..\\Command and Conquer Generals\\INI.big" ) );
	m.push_back( at( "C:\\gv\\GeneralsXPatch\\500_900_CommunityPatch_CoreINI.big", true ) );
	m.push_back( at( "C:\\gv\\GeneralsXPatch\\!!GXCameoHD.big", true ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V001_!ShwW3D.big" ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V002_!ShwVoice.big" ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V003_!Shw_ini.big" ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V004_!!ChaosZoomOut.big" ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V005_!!!ChaosPrivateTweaks.big" ) );
	m.push_back( at( "C:\\Users\\me\\Documents\\GeneralsX\\GeneralsZH\\Mods\\Shockwave Chaos\\V006_VanguardFixes.big" ) );
	return m;
}

static const char *const CHAOS_NAMES =
	"; written by build_vanguard_chaos.py\r\n"
	"V001_!ShwW3D.big | Mod | Shockwave Chaos 49\r\n"
	"V002_!ShwVoice.big | Mod | Shockwave Chaos 49\r\n"
	"V003_!Shw_ini.big | Mod | Shockwave Chaos 49\r\n"
	"V004_!!ChaosZoomOut.big | Add-ons | Chaos Zoom Out\r\n"
	"V005_!!!ChaosPrivateTweaks.big | Add-ons | Chaos Private Tweaks\r\n"
	"V006_VanguardFixes.big | Fixes | Chaos for Vanguard fixes\r\n";

static void chaosSet( void )
{
	const std::string got = show( build( chaosLike(), MOD, "", "Shockwave Chaos", parse( CHAOS_NAMES ) ) );
	CHECK( got ==
		"Mod/Shockwave Chaos 49/3\n"
		"Add-ons/Chaos Zoom Out/1\n"
		"Add-ons/Chaos Private Tweaks/1\n"
		"Fixes/Chaos for Vanguard fixes/1\n"
		"Vanguard/!!GXCameoHD.big/1\n"
		"Vanguard/500_900_CommunityPatch_CoreINI.big/1\n"
		"Game/Zero Hour's own files/4\n" );
	if( s_failed )
		std::printf( "%s", got.c_str() );
}

static void noMod( void )
{
	// Review focus 1: never an empty panel. The mod's archives are not mounted and nothing is the mod's.
	std::vector<Mounted> m;
	m.push_back( at( "INIZH.big" ) );
	m.push_back( at( "C:\\gv\\GeneralsXPatch\\!!GXCameoHD.big", true ) );
	CHECK( show( build( m, "", "", "", parse( CHAOS_NAMES ) ) ) ==
		"Mod/none/0\nVanguard/!!GXCameoHD.big/1\nGame/Zero Hour's own files/1\n" );
	CHECK( show( build( std::vector<Mounted>(), "", "", "", std::vector<NameLine>() ) ) == "Mod/none/0\n" );
}

static void noNamesFile( void )
{
	// Review focus 3: any other mod. Its name heads the list, its archives follow by file name, sorted without case.
	std::vector<Mounted> m;
	m.push_back( at( "C:\\Mods\\Raptor\\zz_Raptor.big" ) );
	m.push_back( at( "C:\\Mods\\Raptor\\!Raptor.big" ) );
	m.push_back( at( "C:\\Mods\\Raptor\\Art.big" ) );
	m.push_back( at( "INIZH.big" ) );
	CHECK( show( build( m, "C:\\Mods\\Raptor\\", "", "Project Raptor", std::vector<NameLine>() ) ) ==
		"Mod/Project Raptor/0\nOther/!Raptor.big/1\nOther/Art.big/1\nOther/zz_Raptor.big/1\nGame/Zero Hour's own files/1\n" );
	CHECK( show( build( m, "C:\\Mods\\Raptor\\", "", "", std::vector<NameLine>() ) ).compare( 0, 14, "Mod/(no name)/" ) == 0 );
}

static void unmountedAndUnnamed( void )
{
	// A line for an archive that is not there adds nothing; an archive without a line is "Other"; a second line for the
	// same archive is not counted; a names line never claims an archive outside the mod folder.
	const std::string names =
		"V001_!ShwW3D.big | Mod | Shockwave Chaos 49\n"
		"V001_!ShwW3D.big | Add-ons | Twice\n"
		"V099_Gone.big | Add-ons | Not installed\n"
		"INIZH.big | Add-ons | Not the mod's\n";
	CHECK( show( build( chaosLike(), MOD, "", "Shockwave Chaos", parse( names ) ) ) ==
		"Mod/Shockwave Chaos 49/1\n"
		"Other/V002_!ShwVoice.big/1\n"
		"Other/V003_!Shw_ini.big/1\n"
		"Other/V004_!!ChaosZoomOut.big/1\n"
		"Other/V005_!!!ChaosPrivateTweaks.big/1\n"
		"Other/V006_VanguardFixes.big/1\n"
		"Vanguard/!!GXCameoHD.big/1\n"
		"Vanguard/500_900_CommunityPatch_CoreINI.big/1\n"
		"Game/Zero Hour's own files/4\n" );
}

static void pathSpellings( void )
{
	// Review focus 4: the mod folder spelled another way, and names lines in another case.
	const std::string expect = show( build( chaosLike(), MOD, "", "Shockwave Chaos", parse( CHAOS_NAMES ) ) );
	CHECK( show( build( chaosLike(), "c:/users/ME/documents/generalsx/generalszh/mods/shockwave chaos", "", "Shockwave Chaos",
		parse( CHAOS_NAMES ) ) ) == expect );
	std::string upper = CHAOS_NAMES;
	for( size_t i = 0; i < upper.size(); ++i )
	{
		if( upper.compare( i, 5, "V001_" ) == 0 || upper.compare( i, 5, "V004_" ) == 0 )
			upper[i] = 'v';
	}
	CHECK( show( build( chaosLike(), MOD, "", "Shockwave Chaos", parse( upper ) ) ) == expect );

	// A folder whose name only starts like the mod's is not the mod.
	std::vector<Mounted> m;
	m.push_back( at( "C:\\Mods\\Chaos Extra\\a.big" ) );
	m.push_back( at( "C:\\Mods\\Chaos\\b.big" ) );
	m.push_back( at( "C:\\Mods\\Chaos\\sub\\c.big" ) );		// a -mod folder is scanned with its subfolders
	CHECK( show( build( m, "C:\\Mods\\Chaos", "", "Chaos", std::vector<NameLine>() ) ) ==
		"Mod/Chaos/0\nOther/b.big/1\nOther/c.big/1\nGame/Zero Hour's own files/1\n" );
}

static void singleArchiveMod( void )
{
	std::vector<Mounted> m;
	m.push_back( at( "INIZH.big" ) );
	m.push_back( at( "C:/Mods/Small.BIG", true ) );		// picked with -mod, so the mod's even with an overlay's flag
	CHECK( show( build( m, "", "c:\\mods\\small.big", "Small", std::vector<NameLine>() ) ) ==
		"Mod/Small/0\nOther/Small.BIG/1\nGame/Zero Hour's own files/1\n" );
}

static void groupsStayTogether( void )
{
	// Lines of one group apart in the file still make one block, in the group's first-seen place; a file may use the
	// built-in group names too.
	const std::string names =
		"V004_!!ChaosZoomOut.big | Add-ons | Chaos Zoom Out\n"
		"V001_!ShwW3D.big | Mod | Shockwave Chaos 49\n"
		"V006_VanguardFixes.big | Other | Fixes\n"
		"V005_!!!ChaosPrivateTweaks.big | Add-ons | Chaos Private Tweaks\n";
	CHECK( show( build( chaosLike(), MOD, "", "Shockwave Chaos", parse( names ) ) ) ==
		"Mod/Shockwave Chaos 49/1\n"
		"Add-ons/Chaos Zoom Out/1\n"
		"Add-ons/Chaos Private Tweaks/1\n"
		"Other/Fixes/1\n"
		"Other/V002_!ShwVoice.big/1\n"
		"Other/V003_!Shw_ini.big/1\n"
		"Vanguard/!!GXCameoHD.big/1\n"
		"Vanguard/500_900_CommunityPatch_CoreINI.big/1\n"
		"Game/Zero Hour's own files/4\n" );
}

static void damagedNamesFile( void )
{
	// Review focus 2.
	std::vector<NameLine> n = parse( std::string( "\xEF\xBB\xBF" ) + "a.big | Mod | First\r\n; note | x | y\r\n\r\n  b.big|Add-ons|  Second  \r\n" );
	CHECK( n.size() == 2 );
	CHECK( n.size() == 2 && n[0].archive == "a.big" && n[0].group == "Mod" && n[0].name == "First" );
	CHECK( n.size() == 2 && n[1].archive == "b.big" && n[1].group == "Add-ons" && n[1].name == "Second" );

	CHECK( parse( "a.big | Mod\n" ).empty() );						// two fields
	CHECK( parse( "a.big | Mod | x | y | z\n" ).empty() );	// five fields
	CHECK( parse( "a.big |  | x\n" ).empty() );						// an empty field
	CHECK( parse( "" ).empty() );
	CHECK( parseNames( nullptr, 10 ).empty() );
	CHECK( parse( "a.big | Mod | no line end" ).size() == 1 );

	n = parse( "a.big | Mod | " + std::string( 200, 'x' ) + "\n" );
	CHECK( n.size() == 1 && n[0].name == std::string( 96, 'x' ) );

	n = parse( std::string( "a.big | Mod | b\x01" "d\xE9" "f\n" ) );
	CHECK( n.size() == 1 && n[0].name == "b?d?f" );
	const std::string zero( "a.big | M\0d | x\n", 16 );
	n = parseNames( zero.data(), zero.size() );
	CHECK( n.size() == 1 && n[0].group == "M?d" );

	std::string many;
	for( int i = 0; i < 300; ++i )
		many += "f" + std::to_string( i ) + ".big | Mod | N\n";
	CHECK( parse( many ).size() == 256 );

	// 100 KB: only the first 64 KB is read, and the line the cap cuts through is dropped, not shown as half a name.
	std::string big;
	while( big.size() < 100 * 1024 )
		big += std::string( 90, 'a' ) + ".big | Mod | N\n";		// 105 bytes a line
	n = parse( big );
	CHECK( !n.empty() && n.size() <= 256 );
	const std::string wide = std::string( 30000, ' ' ) + "a.big | Mod | Kept\n" + std::string( 35500, 'z' ) + " | Mod | Cut" + std::string( 2000, 'q' ) + "\n";
	n = parse( wide );
	CHECK( wide.size() > 64 * 1024 && n.size() == 1 && n[0].name == "Kept" );

	// A damaged file never hides what is mounted.
	const std::string junk( "\xFF\xFE|||\n\0\0\0|a|b|c|d\n|||||\n", 24 );
	CHECK( show( build( chaosLike(), MOD, "", "Shockwave Chaos", parseNames( junk.data(), junk.size() ) ) ).find( "Other/V006_VanguardFixes.big/1\n" ) != std::string::npos );
}

static void notes( void )
{
	// A fourth field says what the archive changes. Rows that fold keep the first note given; a line may leave it out.
	std::vector<NameLine> n = parse( "a.big | Mod | X | Units and maps\nb.big | Mod | X\nc.big | Add-ons | Y |\nd.big|Add-ons|Z|  " + std::string( 200, 'n' ) + "\xE9\n" );
	CHECK( n.size() == 4 );
	CHECK( n.size() == 4 && n[0].note == "Units and maps" && n[1].note.empty() && n[2].note.empty() );
	CHECK( n.size() == 4 && n[3].note == std::string( 96, 'n' ) );

	const std::string names =
		"V001_!ShwW3D.big | Mod | Shockwave Chaos 49\n"
		"V002_!ShwVoice.big | Mod | Shockwave Chaos 49 | The mod itself\n"
		"V003_!Shw_ini.big | Mod | Shockwave Chaos 49 | Not this one\n"
		"V004_!!ChaosZoomOut.big | Add-ons | Chaos Zoom Out | Camera goes higher\n"
		"V005_!!!ChaosPrivateTweaks.big | Add-ons | Chaos Private Tweaks\n";
	const std::vector<Row> rows = build( chaosLike(), MOD, "", "Shockwave Chaos", parse( names ) );
	CHECK( rows.size() == 7 );
	CHECK( rows.size() == 7 && rows[0].name == "Shockwave Chaos 49" && rows[0].archives == 3 && rows[0].note == "The mod itself" );
	CHECK( rows.size() == 7 && rows[1].note == "Camera goes higher" && rows[2].note.empty() );
	CHECK( rows.size() == 7 && rows[3].group == "Other" && rows[3].note.empty() );
	// Generals Vanguard's own archives carry a note by name, whatever the case; one it does not know has none.
	CHECK( rows.size() == 7 && rows[4].name == "!!GXCameoHD.big" && rows[4].note == "HD button pictures" );
	CHECK( rows.size() == 7 && rows[5].note == "Community patch: game rules and balance" );
	CHECK( rows.size() == 7 && rows[6].group == "Game" && rows[6].note.empty() );
	CHECK( std::string( overlayNote( "!!GXMODELSHD.BIG" ) ) == "HD 3D models" );
	CHECK( std::string( overlayNote( "SomethingNew.big" ) ).empty() );
	// The heading row made for a mod without a names file has no note.
	CHECK( build( chaosLike(), MOD, "", "Shockwave Chaos", std::vector<NameLine>() )[0].note.empty() );
}

static void shownTextIsClean( void )
{
	std::vector<Mounted> m;
	m.push_back( at( ( std::string( "C:\\Mods\\M\\caf\xE9" ) + std::string( 120, 'n' ) + ".big" ).c_str() ) );
	const std::vector<Row> rows = build( m, "C:\\Mods\\M", "", "M\xF6" "d", std::vector<NameLine>() );
	CHECK( rows.size() == 2 && rows[0].name == "M?d" );
	CHECK( rows.size() == 2 && rows[1].name.size() == 96 && rows[1].name.compare( 0, 5, "caf?n" ) == 0 );
}

int main( void )
{
	chaosSet();
	noMod();
	noNamesFile();
	unmountedAndUnnamed();
	pathSpellings();
	singleArchiveMod();
	groupsStayTogether();
	damagedNamesFile();
	notes();
	shownTextIsClean();
	if( s_failed )
	{
		std::printf( "%d check(s) failed\n", s_failed );
		return 1;
	}
	std::printf( "gxmodlist: all checks passed\n" );
	return 0;
}
