// Fork only: a stand-alone test of GameClient/GXFontFile.h (one user-chosen font for the whole game). Not part of
// Generals Vanguard and never in a pull request. Built and run by .github/workflows/test-font-file.yml against any
// branch's header.

#include "GameClient/GXFontFile.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace gxfont;

static int s_failed = 0;

#define CHECK(cond) do { if( !( cond ) ) { ++s_failed; std::printf( "FAILED line %d: %s\n", __LINE__, #cond ); } } while( 0 )

typedef std::vector<unsigned char> Bytes;

static void put16( Bytes &b, unsigned v ) { b.push_back( (unsigned char)( v >> 8 ) ); b.push_back( (unsigned char)v ); }
static void put32( Bytes &b, unsigned long v ) { put16( b, (unsigned)( v >> 16 ) ); put16( b, (unsigned)( v & 0xFFFF ) ); }

struct NameRec
{
	unsigned platform, encoding, language, nameId;
	Bytes text;
};

static Bytes utf16be( const std::u16string &s )
{
	Bytes b;
	for( size_t i = 0; i < s.size(); ++i )
		put16( b, (unsigned)s[i] );
	return b;
}

static Bytes ascii( const char *s )
{
	Bytes b;
	for( ; *s; ++s )
		b.push_back( (unsigned char)*s );
	return b;
}

/// A minimal sfnt: a 'head' table of 4 bytes (so 'name' is not the first table) and a 'name' table.
static Bytes font( const std::vector<NameRec> &recs, unsigned long version = 0x00010000UL, bool withName = true )
{
	Bytes name;
	put16( name, 0 );
	put16( name, (unsigned)recs.size() );
	put16( name, (unsigned)( 6 + recs.size() * 12 ) );
	unsigned at = 0;
	for( size_t i = 0; i < recs.size(); ++i )
	{
		put16( name, recs[i].platform );
		put16( name, recs[i].encoding );
		put16( name, recs[i].language );
		put16( name, recs[i].nameId );
		put16( name, (unsigned)recs[i].text.size() );
		put16( name, at );
		at += (unsigned)recs[i].text.size();
	}
	for( size_t i = 0; i < recs.size(); ++i )
		name.insert( name.end(), recs[i].text.begin(), recs[i].text.end() );

	const unsigned tables = withName ? 2u : 1u;
	Bytes f;
	put32( f, version );
	put16( f, tables );
	put16( f, 0 ); put16( f, 0 ); put16( f, 0 );
	const unsigned long dataAt = 12 + tables * 16;
	put32( f, 0x68656164UL ); put32( f, 0 ); put32( f, dataAt ); put32( f, 4 );						// head
	if( withName )
	{
		put32( f, 0x6E616D65UL ); put32( f, 0 ); put32( f, dataAt + 4 ); put32( f, (unsigned long)name.size() );	// name
	}
	put32( f, 0xDEADBEEFUL );
	if( withName )
		f.insert( f.end(), name.begin(), name.end() );
	return f;
}

static NameResult nameOf( const Bytes &b, std::string &out )
{
	// an exact-size heap copy, so AddressSanitizer sees any read past the end
	unsigned char *copy = new unsigned char[b.size() + 1];
	if( !b.empty() )
		std::memcpy( copy, b.data(), b.size() );
	const NameResult r = familyName( copy, b.size(), out );
	delete[] copy;
	return r;
}

static void testSettings( void )
{
	Settings s = parseSettings( "FontFile = C:\\a b\\X.ttf\n" );
	CHECK( s.fontFile == "C:\\a b\\X.ttf" );
	CHECK( s.face.empty() );
	CHECK( s.keep.size() == 1 && s.keep[0] == "CCN*" );

	s = parseSettings( "; c\r\nfontfile=A.ttf\r\nFace = My Face \r\nKeep = CCN*; Russo One\r\n" );
	CHECK( s.fontFile == "A.ttf" );
	CHECK( s.face == "My Face" );
	CHECK( s.keep.size() == 2 && s.keep[0] == "CCN*" && s.keep[1] == "Russo One" );

	s = parseSettings( "FontFileX = no\n# FontFile = hidden.ttf\n" );
	CHECK( s.fontFile.empty() );

	s = parseSettings( "Keep =\n" );
	CHECK( s.keep.empty() );

	s = parseSettings( "\xEF\xBB\xBF" "FontFile = \"C:\\q\\Y.otf\"\n" );
	CHECK( s.fontFile == "C:\\q\\Y.otf" );

	s = parseSettings( "FontFile = C:\\D\xC3\xA9\\Z.ttf" );	// no end of line, UTF-8 path
	CHECK( s.fontFile == "C:\\D\xC3\xA9\\Z.ttf" );

	s = parseSettings( "FontFile =\n" );
	CHECK( s.fontFile.empty() );

	s = parseSettings( "" );
	CHECK( s.fontFile.empty() && s.keep.size() == 1 );
}

static void testKeep( void )
{
	std::vector<std::string> ccn( 1, "CCN*" );
	CHECK( isKept( "ccn tip code", ccn ) );
	CHECK( isKept( "CCN", ccn ) );
	CHECK( !isKept( "Arial", ccn ) );
	CHECK( !isKept( "CC", ccn ) );
	CHECK( isKept( "Russo One", std::vector<std::string>( 1, "russo one" ) ) );
	CHECK( !isKept( "Russo One Bold", std::vector<std::string>( 1, "russo one" ) ) );
	CHECK( !isKept( "Arial", std::vector<std::string>() ) );
	CHECK( isKept( "Anything", std::vector<std::string>( 1, "*" ) ) );

	CHECK( choose( "Arial", "Rajdhani", ccn ) == "Rajdhani" );
	CHECK( choose( "CCN Caption", "Rajdhani", ccn ) == "CCN Caption" );
	CHECK( choose( "Arial", "", std::vector<std::string>() ) == "Arial" );
}

static void testFamilyName( void )
{
	std::string out;

	std::vector<NameRec> win;
	win.push_back( { 3, 1, 0x0409, 4, utf16be( u"Test Sans Regular" ) } );
	win.push_back( { 1, 0, 0, 1, ascii( "Mac Name" ) } );
	win.push_back( { 3, 1, 0x0407, 1, utf16be( u"Test Ohne" ) } );
	win.push_back( { 3, 1, 0x0409, 1, utf16be( u"Test Sans" ) } );
	CHECK( nameOf( font( win ), out ) == NameResult::Ok && out == "Test Sans" );
	CHECK( nameOf( font( win, 0x4F54544FUL ), out ) == NameResult::Ok && out == "Test Sans" );	// OTTO

	std::vector<NameRec> mac;
	mac.push_back( { 1, 0, 0, 1, ascii( "Mac Only" ) } );
	CHECK( nameOf( font( mac ), out ) == NameResult::Ok && out == "Mac Only" );

	std::vector<NameRec> german;
	german.push_back( { 1, 0, 0, 1, ascii( "Plain" ) } );
	german.push_back( { 3, 1, 0x0407, 1, utf16be( u"Sch\u00E9n" ) } );
	CHECK( nameOf( font( german ), out ) == NameResult::Ok && out == "Sch\xC3\xA9n" );

	std::vector<NameRec> pair;
	pair.push_back( { 3, 10, 0x0409, 1, utf16be( u"A\U0001F600" ) } );
	CHECK( nameOf( font( pair ), out ) == NameResult::Ok && out == "A\xF0\x9F\x98\x80" );

	std::vector<NameRec> noFamily;
	noFamily.push_back( { 3, 1, 0x0409, 4, utf16be( u"Full Name" ) } );
	CHECK( nameOf( font( noFamily ), out ) == NameResult::NoFamilyName && out.empty() );
	CHECK( nameOf( font( noFamily, 0x00010000UL, false ), out ) == NameResult::NoFamilyName );

	std::vector<NameRec> macHigh;
	macHigh.push_back( { 1, 0, 0, 1, Bytes( 3, 0x8E ) } );
	CHECK( nameOf( font( macHigh ), out ) == NameResult::NoFamilyName && out.empty() );

	std::vector<NameRec> loneSurrogate;
	loneSurrogate.push_back( { 3, 1, 0x0409, 1, utf16be( std::u16string( 1, (char16_t)0xD800 ) ) } );
	CHECK( nameOf( font( loneSurrogate ), out ) == NameResult::NoFamilyName && out.empty() );

	CHECK( nameOf( ascii( "ttcf\0\1\0\0" ), out ) == NameResult::Collection );
	CHECK( nameOf( ascii( "abc" ), out ) == NameResult::NotAFont );
	CHECK( nameOf( ascii( "MZ this is a program, not a font" ), out ) == NameResult::NotAFont );
	CHECK( nameOf( Bytes(), out ) == NameResult::NotAFont );

	// cut at every length: never a wrong name, never a read past the end (AddressSanitizer)
	const Bytes whole = font( win );
	for( size_t n = 0; n < whole.size(); ++n )
	{
		const NameResult r = nameOf( Bytes( whole.begin(), whole.begin() + n ), out );
		CHECK( r != NameResult::Ok || out == "Test Sans" );
		CHECK( r != NameResult::Ok || n >= whole.size() - 1 );
	}

	// a record that points past the name table
	Bytes bad = font( mac );
	bad[bad.size() - 8 - 2] = 0xFF;	// the record's offset field, high byte
	const NameResult r = nameOf( bad, out );
	CHECK( r == NameResult::Truncated && out.empty() );

	CHECK( std::strlen( reason( NameResult::Collection ) ) > 0 && std::strlen( reason( NameResult::Truncated ) ) > 0 );
}

int main( void )
{
	testSettings();
	testKeep();
	testFamilyName();
	std::printf( "%d failed\n", s_failed );
	return s_failed == 0 ? 0 : 1;
}
