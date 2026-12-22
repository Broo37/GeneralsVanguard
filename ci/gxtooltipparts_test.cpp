// Fork only: a stand-alone test of GameClient/GXTooltipParts.h (the parts and colours of a build tooltip). Not part of
// Generals Vanguard and never in a pull request. Built and run by .github/workflows/test-tooltip-parts.yml against any
// branch's header.

#include "GameClient/GXTooltipParts.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace GXTooltipParts;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

static bool yes( const char * ) { return true; }
static bool no( const char * ) { return false; }

static std::wstring textOf( const Line &line )
{
	std::wstring out;
	for( size_t i = 0; i < line.runs.size(); ++i )
		out += line.runs[i].text;
	return out;
}

/// Every letter of the text comes back, in order, with the line breaks between the lines.
static std::wstring joined( const std::vector<Line> &lines )
{
	std::wstring out;
	for( size_t i = 0; i < lines.size(); ++i )
	{
		if( i )
			out += L"\n";
		out += textOf( lines[i] );
	}
	return out;
}

static const Run *runWith( const Line &line, const wchar_t *text )
{
	for( size_t i = 0; i < line.runs.size(); ++i )
	{
		if( line.runs[i].text == text )
			return &line.runs[i];
	}
	return nullptr;
}

static bool sameRgb( Tone tone, int r, int g, int b )
{
	const Rgb c = rgbOf( tone );
	return c.r == r && c.g == g && c.b == b;
}

// The Tactical look's Battle Bus (Chaos, Cameo Names): icon letters in front of the words.
static const wchar_t *const BUS =
	L"Armoured Infantry Transport. \n Can transport up to 10 Infantry units. \n Comes with 4 RPG Troopers. \n\n"
	L" \x00A6 STRONG vs. N/A \n \x00A8 WEAK vs. Infantry, Vehicles\n"
	L" \x00AC HP 400 \x00B7 \x00AF Speed 70 \x00B7 \x00B4 Build 15s \x00B7 \x00A2 Seats 10\n Inside: RPG Trooper \x00D7" L"4";

// The Modern look's Crusader: the same lines in words only.
static const wchar_t *const CRUSADER =
	L"Medium Tank.\n Armed with a cannon.\n\n + STRONG vs. Vehicles, Structures \n - WEAK vs. Infantry, Aircraft\n"
	L" HP 480 \x00B7 Speed 40 \x00B7 Build 10s\n Ground: Range 150 \x00B7 Dmg 80 \x00BB 100 [40 \x00BB 50/s]";

static void colours( void )
{
	CHECK( sameRgb( TONE_WHITE, 255, 255, 255 ) );
	CHECK( sameRgb( TONE_GREY, 176, 182, 192 ) );
	CHECK( sameRgb( TONE_GREEN, 96, 224, 96 ) );
	CHECK( sameRgb( TONE_RED, 255, 96, 88 ) );
	CHECK( sameRgb( TONE_GOLD, 255, 208, 64 ) );
	CHECK( sameRgb( TONE_BLUE, 120, 200, 255 ) );
	CHECK( sameRgb( TONE_PURPLE, 200, 160, 255 ) );
	CHECK( sameRgb( TONE_ORANGE, 255, 160, 48 ) );
	CHECK( sameRgb( TONE_BRIGHT_GREEN, 144, 255, 144 ) );
	CHECK( sameRgb( TONE_STOCK, 255, 255, 255 ) );
	CHECK( sameRgb( (Tone)99, 255, 255, 255 ) );
}

static void tactical_unit( void )
{
	const std::vector<Line> lines = parse( BUS, yes );
	CHECK( lines.size() == 8 );
	if( lines.size() != 8 )
		return;
	CHECK( joined( lines ) == BUS );
	CHECK( lines[0].part == PART_ROLE && lines[0].main == TONE_WHITE );
	CHECK( lines[1].part == PART_DESCRIPTION && lines[1].main == TONE_GREY );
	CHECK( lines[2].part == PART_DESCRIPTION );
	CHECK( lines[3].part == PART_BLANK && lines[3].divider && lines[3].runs.empty() );
	CHECK( lines[4].part == PART_STRONG && lines[4].main == TONE_GREEN );
	CHECK( lines[5].part == PART_WEAK && lines[5].main == TONE_RED );
	CHECK( lines[6].part == PART_BODY && lines[6].main == TONE_GOLD );
	CHECK( lines[7].part == PART_WEAPON && lines[7].main == TONE_BLUE );
	// the pictures, each its own run of one letter
	const Run *strong = runWith( lines[4], L"\x00A6" );
	CHECK( strong && strong->picture && std::strcmp( strong->picture, "CCNEmoji_Strong" ) == 0 );
	const Run *weak = runWith( lines[5], L"\x00A8" );
	CHECK( weak && weak->picture && std::strcmp( weak->picture, "CCNEmoji_Weak" ) == 0 );
	int pictures = 0;
	for( size_t i = 0; i < lines[6].runs.size(); ++i )
		pictures += lines[6].runs[i].picture ? 1 : 0;
	CHECK( pictures == 4 );		// HP, Speed, Build, Seats
	const Run *seats = runWith( lines[6], L"\x00A2" );
	CHECK( seats && seats->picture && std::strcmp( seats->picture, "CCNEmoji_Seats" ) == 0 );
	// "Inside:" is a weapon line: white label, blue rest
	CHECK( lines[7].runs.size() == 2 );
	if( lines[7].runs.size() == 2 )
	{
		CHECK( lines[7].runs[0].text == L" Inside:" && lines[7].runs[0].tone == TONE_WHITE );
		CHECK( lines[7].runs[1].tone == TONE_BLUE );
	}
	for( size_t i = 0; i < lines.size(); ++i )
		CHECK( lines[i].divider == ( i == 3 ) );
}

static void modern_unit( void )
{
	const std::vector<Line> lines = parse( CRUSADER, yes );
	CHECK( lines.size() == 7 );
	if( lines.size() != 7 )
		return;
	CHECK( joined( lines ) == CRUSADER );
	CHECK( lines[0].part == PART_ROLE );
	CHECK( lines[1].part == PART_DESCRIPTION );
	CHECK( lines[2].part == PART_BLANK && lines[2].divider );
	CHECK( lines[3].part == PART_STRONG && lines[3].runs.size() == 1 && lines[3].runs[0].tone == TONE_GREEN );
	CHECK( lines[4].part == PART_WEAK && lines[4].runs.size() == 1 && lines[4].runs[0].tone == TONE_RED );
	CHECK( lines[5].part == PART_BODY && lines[5].runs.size() == 1 && lines[5].runs[0].tone == TONE_GOLD );
	CHECK( lines[6].part == PART_WEAPON );
}

static void weapon_label_white_numbers_blue( void )
{
	static const wchar_t *const labels[] = { L"Ground:", L"Air:", L"Ground + Air:", L"Inside:" };
	for( size_t i = 0; i < 4; ++i )
	{
		const std::wstring text = std::wstring( L"Tank.\n" ) + labels[i] + L" Range 150 \x00B7 Dmg 80";
		const std::vector<Line> lines = parse( text, yes );
		CHECK( lines.size() == 2 );
		if( lines.size() != 2 )
			continue;
		CHECK( lines[1].part == PART_WEAPON );
		CHECK( lines[1].runs.size() == 2 );
		if( lines[1].runs.size() != 2 )
			continue;
		CHECK( lines[1].runs[0].text == labels[i] && lines[1].runs[0].tone == TONE_WHITE );
		CHECK( lines[1].runs[1].text == L" Range 150 \x00B7 Dmg 80" && lines[1].runs[1].tone == TONE_BLUE );
	}
	// a weapon line without one of the labels is all blue
	const std::vector<Line> bare = parse( L"Tank.\nRange 150", yes );
	CHECK( bare.size() == 2 && bare[1].runs.size() == 1 && bare[1].runs[0].tone == TONE_BLUE );
}

static void arrow_cases( void )
{
	{
		const std::vector<Line> lines = parse( L"Tank.\nGround: Range 150 \x00B7 Dmg 80 \x00BB 100", yes );
		CHECK( lines.size() == 2 );
		const Run *up = lines.size() == 2 ? runWith( lines[1], L"100" ) : nullptr;
		CHECK( up && up->tone == TONE_BRIGHT_GREEN );
		CHECK( lines.size() == 2 && runWith( lines[1], L" Range 150 \x00B7 Dmg 80 \x00BB " ) );
	}
	{
		// the Tactical look's arrow letter, twice on a line, one inside brackets
		const std::vector<Line> lines = parse( L"Switches to Minigun.\nGround: \x00B6 Range 225 \x00A4 300 \x00B7 \x00B8 Dmg 10 \x00A4 13 [150 \x00A4 195/s]", no );
		CHECK( lines.size() == 2 );
		if( lines.size() == 2 )
		{
			const Run *a = runWith( lines[1], L"300" ), *b = runWith( lines[1], L"13" ), *c = runWith( lines[1], L"195" );
			CHECK( a && a->tone == TONE_BRIGHT_GREEN );
			CHECK( b && b->tone == TONE_BRIGHT_GREEN );
			CHECK( c && c->tone == TONE_BRIGHT_GREEN );
			CHECK( runWith( lines[1], L"/s]" ) && runWith( lines[1], L"/s]" )->tone == TONE_BLUE );
		}
	}
	{
		// an arrow with nothing, or with a word, after it
		const std::vector<Line> end = parse( L"Tank.\nDmg 80 \x00BB", yes );
		CHECK( end.size() == 2 && end[1].runs.size() == 1 && end[1].runs[0].tone == TONE_BLUE );
		const std::vector<Line> word = parse( L"Tank.\nDmg 80 \x00BB more", yes );
		CHECK( word.size() == 2 && word[1].runs.size() == 1 );
		const std::vector<Line> blanks = parse( L"Tank.\nDmg 80 \x00BB   ", yes );
		CHECK( blanks.size() == 2 && blanks[1].runs.size() == 1 );
	}
	{
		// times and decimals stay whole; a sentence's full stop is not part of the number
		const std::vector<Line> lines = parse( L"Power.\nCooldown 4:00 \x00BB 3:30.", yes );
		const Run *up = lines.size() == 2 ? runWith( lines[1], L"3:30" ) : nullptr;
		CHECK( up && up->tone == TONE_BRIGHT_GREEN );
		CHECK( lines.size() == 2 && lines[1].part == PART_EXTRA && lines[1].main == TONE_PURPLE );
	}
	{
		// an arrow in a text that is not ours changes nothing
		const std::vector<Line> lines = parse( L"Go \x00BB 5 there", yes );
		CHECK( lines.size() == 1 && lines[0].part == PART_PLAIN && lines[0].runs.size() == 1 && lines[0].runs[0].tone == TONE_STOCK );
	}
}

static void extra_lines( void )
{
	const std::vector<Line> lines = parse(
		L"Upgrade.\n\x00DE Research 0:30\n \x00AA Crusader, Paladin\nAffects: Crusader\nGarrison 5 \x00B7 Max 1\n\x00D0 Power -3", yes );
	CHECK( lines.size() == 6 );
	if( lines.size() != 6 )
		return;
	CHECK( lines[1].part == PART_EXTRA && lines[1].main == TONE_PURPLE );
	CHECK( lines[2].part == PART_EXTRA );
	CHECK( lines[3].part == PART_EXTRA );
	CHECK( lines[4].part == PART_EXTRA );
	CHECK( lines[5].part == PART_BODY && lines[5].main == TONE_GOLD );
	const Run *power = runWith( lines[5], L"\x00D0" );
	CHECK( power && power->picture && std::strcmp( power->picture, "CCNEmoji_Power" ) == 0 );
	// the words alone, inside a sentence, are not a field
	const std::vector<Line> prose = parse( L"Tank.\nRestores HP to units.\nMax out your Power today.\nAffects game speed.\n HP 100", yes );
	CHECK( prose.size() == 5 );
	if( prose.size() == 5 )
	{
		CHECK( prose[1].part == PART_DESCRIPTION );
		CHECK( prose[2].part == PART_DESCRIPTION );
		CHECK( prose[3].part == PART_DESCRIPTION );
		CHECK( prose[4].part == PART_BODY );
	}
}

static void requires_line_orange( void )
{
	const std::vector<Line> lines = parse( L"Tank.\n\n HP 480\nRequires: Strategy Center, War Factory", yes );
	CHECK( lines.size() == 4 );
	if( lines.size() == 4 )
	{
		CHECK( lines[3].part == PART_REQUIRES && lines[3].main == TONE_ORANGE );
		CHECK( lines[3].runs.size() == 1 && lines[3].runs[0].tone == TONE_ORANGE );
		CHECK( lines[1].divider );
	}
	// a tooltip that is not ours keeps the stock look, but its requirement line is still orange
	const std::vector<Line> plain = parse( L"A tank.\nIt shoots.\nRequires: War Factory", yes );
	CHECK( plain.size() == 3 );
	if( plain.size() == 3 )
	{
		CHECK( plain[0].part == PART_PLAIN && plain[0].main == TONE_STOCK );
		CHECK( plain[1].part == PART_PLAIN );
		CHECK( plain[2].part == PART_REQUIRES );
	}
}

static void status_lines_after_ours_are_orange( void )
{
	// the engine adds its own lines under the description: a requirement, "not enough money", "queue full"
	const std::vector<Line> lines = parse( L"Tank.\n Armed.\n\n \x00AC HP 480\n Ground: Range 150\n\nNot enough money to build\nBuild queue is full", yes );
	CHECK( lines.size() == 8 );
	if( lines.size() != 8 )
		return;
	CHECK( lines[1].part == PART_DESCRIPTION && lines[1].main == TONE_GREY );
	CHECK( lines[5].part == PART_BLANK && !lines[5].divider );
	CHECK( lines[6].part == PART_REQUIRES && lines[6].main == TONE_ORANGE );
	CHECK( lines[7].part == PART_REQUIRES && lines[7].runs.size() == 1 && lines[7].runs[0].tone == TONE_ORANGE );
	CHECK( lines[2].divider );
	// text above our lines stays the description, and a text without our lines stays stock
	const std::vector<Line> plain = parse( L"Tank.\n\nNot enough money to build", yes );
	CHECK( plain.size() == 3 && plain[2].part == PART_PLAIN && plain[2].main == TONE_STOCK );
}
static void parse_unknown_text_is_all_stock( void )
{
	const wchar_t *const text = L"Builds the Crusader tank.\n\nGood against vehicles.\nHP is high. \x00A9 EA";
	const std::vector<Line> lines = parse( text, yes );
	CHECK( lines.size() == 4 );
	CHECK( joined( lines ) == text );
	for( size_t i = 0; i < lines.size(); ++i )
	{
		CHECK( !lines[i].divider );
		if( i == 1 )
		{
			CHECK( lines[i].part == PART_BLANK );
			continue;
		}
		CHECK( lines[i].part == PART_PLAIN && lines[i].main == TONE_STOCK );
		CHECK( lines[i].runs.size() == 1 && lines[i].runs[0].tone == TONE_STOCK && !lines[i].runs[0].picture );
	}
}

static void missing_picture_keeps_letter( void )
{
	for( int pass = 0; pass < 2; ++pass )
	{
		const std::vector<Line> lines = parse( L"Tank.\n \x00AC HP 400", pass ? (HavePicture)nullptr : &no );
		CHECK( lines.size() == 2 );
		if( lines.size() != 2 )
			continue;
		CHECK( lines[1].runs.size() == 1 );
		CHECK( lines[1].runs[0].picture == nullptr );
		CHECK( lines[1].runs[0].text == L" \x00AC HP 400" );
	}
	CHECK( pictureName( L'A' ) == nullptr );
	CHECK( pictureName( 0x00A4 ) == nullptr );		// the arrow letter has no picture
}

static void divider_only_first_blank_after_description( void )
{
	// blank rows inside the description are not dividers; only the one right above our first line is
	const std::vector<Line> lines = parse( L"Gunship.\n Pummels. \n \n Level 1: 1 Spectre \n \n Deploy from: Command Center\n\n \x00FE Cooldown 4:00\n\n HP 100", yes );
	CHECK( lines.size() == 10 );
	for( size_t i = 0; i < lines.size(); ++i )
		CHECK( lines[i].divider == ( i == 6 ) );
	// our first line right under the description: no blank row, no divider
	const std::vector<Line> tight = parse( L"Gunship.\n \x00FE Cooldown 4:00\n\n HP 100", yes );
	for( size_t i = 0; i < tight.size(); ++i )
		CHECK( !tight[i].divider );
	// nothing above the blank row: no divider
	const std::vector<Line> top = parse( L"\n HP 100", yes );
	for( size_t i = 0; i < top.size(); ++i )
		CHECK( !top[i].divider );
}

static void empty_and_blank( void )
{
	CHECK( parse( L"", yes ).empty() );
	const std::vector<Line> blanks = parse( L"  \n\r\n \n", yes );
	CHECK( blanks.size() == 4 );
	for( size_t i = 0; i < blanks.size(); ++i )
		CHECK( blanks[i].part == PART_BLANK && blanks[i].runs.empty() && !blanks[i].divider );
	const std::vector<Line> trailing = parse( L"Tank.\n HP 100\n", yes );
	CHECK( trailing.size() == 3 && trailing[2].part == PART_BLANK );
	const std::vector<Line> crlf = parse( L"Tank.\r\n HP 100\r\n", yes );
	CHECK( crlf.size() == 3 && textOf( crlf[0] ) == L"Tank." && crlf[1].part == PART_BODY );
}

static void wrapping_line_collapses( void )
{
	const std::vector<Line> lines = parse( L"Tank.\nGround: \x00B6 Range 150 \x00BB 200", yes );
	CHECK( lines.size() == 2 );
	if( lines.size() != 2 )
		return;
	CHECK( lines[1].runs.size() >= 3 );
	const Line one = collapsed( lines[1] );
	CHECK( one.part == PART_WEAPON && one.main == TONE_BLUE && !one.divider );
	CHECK( one.runs.size() == 1 );
	if( one.runs.size() == 1 )
	{
		CHECK( one.runs[0].text == L"Ground: \x00B6 Range 150 \x00BB 200" );
		CHECK( one.runs[0].tone == TONE_BLUE && one.runs[0].picture == nullptr );
	}
	Line blank;
	blank.part = PART_BLANK;
	blank.main = TONE_STOCK;
	blank.divider = true;
	const Line still = collapsed( blank );
	CHECK( still.runs.empty() && still.divider );
}

static void very_long_line( void )
{
	std::wstring text = L"Tank.\n HP 100 ";
	text.append( 2000, L'x' );
	const std::vector<Line> lines = parse( text, yes );
	CHECK( lines.size() == 2 );
	CHECK( joined( lines ) == text );
	CHECK( lines.size() == 2 && lines[1].part == PART_BODY && lines[1].runs.size() == 1 );
	std::wstring arrows;
	for( int i = 0; i < 500; ++i )
		arrows += L"\x00BB 1 ";
	const std::vector<Line> many = parse( L"Dmg 5 " + arrows, yes );
	CHECK( many.size() == 1 && joined( many ) == L"Dmg 5 " + arrows );
}

int main( void )
{
	colours();
	tactical_unit();
	modern_unit();
	weapon_label_white_numbers_blue();
	arrow_cases();
	extra_lines();
	requires_line_orange();
	status_lines_after_ours_are_orange();
	parse_unknown_text_is_all_stock();
	missing_picture_keeps_letter();
	divider_only_first_blank_after_description();
	empty_and_blank();
	wrapping_line_collapses();
	very_long_line();
	if( s_failed )
	{
		std::printf( "%d check(s) failed\n", s_failed );
		return 1;
	}
	std::printf( "GXTooltipParts.h: all checks passed\n" );
	return 0;
}
