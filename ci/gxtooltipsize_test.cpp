// Tests the card sizes of GameClient/GXTooltipCard.h on their own (no engine): cl /std:c++20 /W4 /WX /EHsc /I <Include> this file.
#include <cstdio>
#include <string>

#include "GameClient/GXTooltipCard.h"

static int failures = 0;

#define CHECK( what ) do { if( !( what ) ) { ++failures; std::printf( "FAILED line %d: %s\n", __LINE__, #what ); } } while( 0 )

int main()
{
	using namespace GXTooltipCard;

	// the largest is the first card, untouched; each next one is no larger in any measure
	const Size large = sizeOf( SIZE_LARGE );
	CHECK( large.widthPct == 100 && large.fontPct == 100 && large.headerPct == 200 && large.rowPct == 150 );
	CHECK( large.padDivisor == 3 && large.headRows == 4 && !large.pairs && !large.badgesInHeader && !large.joined );
	for( int i = 1; i < SIZE_COUNT; ++i )
	{
		const Size a = sizeOf( i - 1 ), b = sizeOf( i );
		CHECK( b.widthPct <= a.widthPct && b.fontPct <= a.fontPct && b.headerPct <= a.headerPct && b.rowPct <= a.rowPct );
		CHECK( b.headRows <= a.headRows && b.padDivisor >= a.padDivisor );
		CHECK( b.widthPct >= 50 && b.fontPct >= 70 && b.padDivisor > 0 && b.headRows >= 2 );
	}
	CHECK( sizeOf( SIZE_TIGHT ).widthPct == 100 && !sizeOf( SIZE_TIGHT ).pairs );
	CHECK( sizeOf( SIZE_COMPACT ).pairs && sizeOf( SIZE_COMPACT ).fontPct == 100 );
	CHECK( sizeOf( SIZE_SMALL ).fontPct < 100 );
	// a number that is no size is the usual one
	CHECK( sizeOf( -1 ).widthPct == sizeOf( SIZE_USUAL ).widthPct && sizeOf( 99 ).pairs == sizeOf( SIZE_USUAL ).pairs );

	// the description runs on; our own rows keep a row each; blank rows go
	CHECK( joinedText( L"Artillery Vehicle.\nArmed with a railgun.\nCan be upgraded.\n\n\x00A6 Structures\n\x00A8 Tanks" )
			== L"Artillery Vehicle. Armed with a railgun. Can be upgraded.\n\x00A6 Structures\n\x00A8 Tanks" );
	CHECK( joinedText( L"Tank.\n\n\x00A6 Tanks\n\nRequires: Propaganda Center" ) == L"Tank.\n\x00A6 Tanks\nRequires: Propaganda Center" );
	// a weapon list keeps its rows
	CHECK( joinedText( L"Tank.\nGround: Range 150 + Range 300\nAir: Range 200" ) == L"Tank.\nGround: Range 150 + Range 300\nAir: Range 200" );
	// a blank row between two paragraphs still ends the first
	CHECK( joinedText( L"One.\n\nTwo.\nThree." ) == L"One.\nTwo. Three." );
	CHECK( joinedText( L"" ) == L"" && joinedText( L"Alone." ) == L"Alone." );

	if( failures == 0 )
		std::printf( "gxtooltipsize_test: all passed\n" );
	return failures ? 1 : 0;
}
