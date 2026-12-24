// Tests GameClient/GXKeyList.h (the pure part of the key list) outside the game.
//   cl /std:c++20 /W4 /WX /EHsc /I <branch>\Core\GameEngine\Include ci\gxkeylist_test.cpp

#include "GameClient/GXKeyList.h"

#include <cstdio>
#include <string>

static int s_failed = 0;

static void same( const char *what, const std::string &got, const std::string &want )
{
	if( got != want )
	{
		++s_failed;
		printf( "FAIL %s\n  got : [%s]\n  want: [%s]\n", what, got.c_str(), want.c_str() );
	}
}

int main()
{
	same( "a full record",
		GXKeyList::row( "map", "SAVE_VIEW1", "KEY_F1", "CTRL", "DOWN", "GAME", "INTERFACE", "Set Bookmark 1", "Saves the view" ),
		"map\tSAVE_VIEW1\tKEY_F1\tCTRL\tDOWN\tGAME\tINTERFACE\tSet Bookmark 1\tSaves the view\n" );

	same( "an unbound record",
		GXKeyList::row( "map", "SELECT_HERO", "KEY_NONE", "NONE", "DOWN", "GAME OBSERVER", "", "", nullptr ),
		"map\tSELECT_HERO\tKEY_NONE\tNONE\tDOWN\tGAME OBSERVER\t-\t\t\n" );

	same( "a tab and line breaks in the texts",
		GXKeyList::row( "map", "STOP", "KEY_S", "NONE", "DOWN", "GAME", "CONTROL", "Stop\tObject", "one\r\ntwo" ),
		"map\tSTOP\tKEY_S\tNONE\tDOWN\tGAME\tCONTROL\tStop Object\tone  two\n" );

	same( "plain text", GXKeyList::utf8( L"Scatter" ), "Scatter" );
	same( "two and three byte letters", GXKeyList::utf8( L"\u00e9\u4e2d" ), "\xc3\xa9\xe4\xb8\xad" );
	same( "no text", GXKeyList::utf8( nullptr ), "" );
	if constexpr( sizeof( wchar_t ) == 2 )
	{
		const wchar_t pair[] = { (wchar_t)0xD83D, (wchar_t)0xDE00, 0 };
		const wchar_t lone[] = { (wchar_t)0xD83D, L'a', 0 };
		same( "a surrogate pair", GXKeyList::utf8( pair ), "\xf0\x9f\x98\x80" );
		same( "a lone surrogate", GXKeyList::utf8( lone ), "?a" );
	}

	same( "the header", GXKeyList::header(), "# GXKeyList 1" );
	if( GXKeyList::ours() == nullptr )
	{
		++s_failed;
		printf( "FAIL the list of own keys is missing\n" );
	}
	for( const GXKeyList::Ours *o = GXKeyList::ours(); o != nullptr && o->action != nullptr; ++o )
	{
		if( o->key == nullptr || o->mods == nullptr || o->name == nullptr || o->description == nullptr )
		{
			++s_failed;
			printf( "FAIL own key %s has an empty field\n", o->action );
		}
	}

	printf( s_failed ? "%d FAILED\n" : "all passed\n", s_failed );
	return s_failed ? 1 : 0;
}
