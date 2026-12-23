// GeneralsX: WHICH DEVICES A ROOM TAKES: the host's "Allow Android players" switch, and its mirror for a
// host on Android, "Allow players on other devices". Both are ON by default.
//
// A COMFORT SETTING, NOT SECURITY. A player's platform is what its own build says; a patched client can say anything. It keeps apart
// people who would rather not mix touch and mouse, and nothing may ever trust it for more.
//
// WHERE IT TRAVELS
//   * join request   LANMessage GameToJoin.platTag/plat: the joiner's platform tag, the same one the relay roster shows ("W", "M",
//                    "L", "iP", "A"). THE HOST ALONE DECIDES (LANAPI::handleRequestJoin) and answers RET_DEVICE_REFUSED.
//   * LAN announce   "DR=<hex>;" in the options string (GameInfo.cpp), only while the room refuses somebody. Not in a replay.
//   * online list    " (no Android)" / " (Android only)" behind the host's listed name, as " (cheats)" is: the relay lists free text,
//                    so it needs no change, and an older build shows the words as they are. A reader takes them off again.
//
// VALUES THIS BUILD DOES NOT KNOW: a platform it has never heard of is "an other device" (not Android); a player that says nothing (a
// build from before this) is never refused for it; a mask bit it does not know refuses nobody.
//
// AN ANDROID BUILD NEEDS NOTHING HERE: __ANDROID__ makes localPlatform() say "A", and the switch, its label and its saved key follow.
// A FUTURE MATCHMAKER skips a room with refuses( listing.devicesRefused, localPlatform() ). There is none today: the retail Quick
// Match screen is GameSpy's and matches nobody.

#pragma once

#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(__APPLE__)
#include <TargetConditionals.h>	// TARGET_OS_IPHONE exists only after this, and is simply absent otherwise
#endif

namespace GXDeviceRule
{
	enum
	{
		REFUSE_ANDROID = 0x1,	///< the room takes no Android players
		REFUSE_OTHERS = 0x2,	///< the room takes only Android players
		PLATFORM_MAX = 4,		///< a tag is 1-3 letters (relay.js PLAT_RE) and a NUL; also its size in a join request
		WIRE_MAX = 9			///< "DR=" value: up to 8 hex digits and a NUL
	};
	const unsigned WIRE_TAG = 0x47585046u; // 'GXPF' - GameToJoin.plat was written; the union's dead bytes read as anything

	inline bool isTag( const char *p )
	{
		int n = 0;
		if( p == nullptr )
			return false;
		for( ; p[ n ] != '\0'; ++n )
			if( n >= PLATFORM_MAX - 1 || !( ( p[ n ] >= 'A' && p[ n ] <= 'Z' ) || ( p[ n ] >= 'a' && p[ n ] <= 'z' ) ) )
				return false;
		return n > 0;
	}

	/// This build's platform tag. ANDROID BEFORE LINUX: the NDK defines __linux__ too.
	inline const char *localPlatform()
	{
#if defined(GX_TEST_INSTRUMENTS)
		// Test builds only: "I am Android", before there is an Android build (device-switch-engine-test.sh).
		if( isTag( getenv( "GX_TEST_PLATFORM" ) ) )
			return getenv( "GX_TEST_PLATFORM" );
#endif
#if defined(_WIN32)
		return "W";
#elif defined(__APPLE__)
	#if TARGET_OS_IPHONE
		return "iP";
	#else
		return "M";
	#endif
#elif defined(__ANDROID__)
		return "A";
#elif defined(__linux__)
		return "L";
#else
		return "?";
#endif
	}

	inline bool isAndroid( const char *platform ) { return platform != nullptr && strcmp( platform, "A" ) == 0; }

	/// THE RULE. `platform` "" = the player never said, which is never a reason to refuse.
	inline bool refuses( unsigned mask, const char *platform )
	{
		if( platform == nullptr || platform[ 0 ] == '\0' )
			return false;
		return ( mask & ( isAndroid( platform ) ? REFUSE_ANDROID : REFUSE_OTHERS ) ) != 0;
	}

	/// The one bit a host on `platform` can switch: the devices that are not its own kind.
	inline unsigned hostBit( const char *platform ) { return isAndroid( platform ) ? REFUSE_OTHERS : REFUSE_ANDROID; }
	/// Network.ini's name for that host's choice; absent = allowed.
	inline const char *prefKey( const char *platform ) { return isAndroid( platform ) ? "AllowOtherDevices" : "AllowAndroid"; }

	// ---- the join request ----
	inline void writeWire( const char *platform, char wire[ PLATFORM_MAX ] )
	{
		memset( wire, 0, PLATFORM_MAX );
		for( int i = 0; i < PLATFORM_MAX - 1 && platform[ i ] != '\0'; ++i )
			wire[ i ] = platform[ i ];
	}

	/// The joiner's platform into `out`: "" when it never said (a request cut short after the tag reads as that too: the receiver
	/// zero-fills it), "?" when what it said is no tag of ours. Returns `out`.
	inline const char *readWire( unsigned tag, const char wire[ PLATFORM_MAX ], char out[ PLATFORM_MAX ] )
	{
		out[ 0 ] = '\0';
		if( tag != WIRE_TAG || wire[ 0 ] == '\0' )
			return out;
		memcpy( out, wire, PLATFORM_MAX );
		out[ PLATFORM_MAX - 1 ] = '\0';
		if( wire[ PLATFORM_MAX - 1 ] != '\0' && strlen( out ) == PLATFORM_MAX - 1 )
			out[ 0 ] = '\0';	// four letters: no tag of ours
		if( !isTag( out ) )
		{
			out[ 0 ] = '?';
			out[ 1 ] = '\0';
		}
		return out;
	}

	// ---- the LAN announce ----
	/// The "DR=" value: upper-case hex, no leading zero. Returns its length, 0 when there is nothing to write.
	inline int format( unsigned mask, char *out, int cap )
	{
		if( out == nullptr || cap <= 0 )
			return 0;
		out[ 0 ] = '\0';
		if( mask == 0 || cap < WIRE_MAX )
			return 0;
		return snprintf( out, (size_t)cap, "%X", mask );
	}

	/// Read a "DR=" value of exactly `len` characters, or false and `*mask` untouched. Strict about the spelling, not about the bits:
	/// a newer host's bit must not hide its room from this build - the host decides, and says so.
	inline bool parse( const char *value, int len, unsigned *mask )
	{
		if( value == nullptr || mask == nullptr || len < 1 || len > 8 || value[ 0 ] == '0' )
			return false;
		unsigned v = 0;
		for( int i = 0; i < len; ++i )
		{
			const char c = value[ i ];
			if( c >= '0' && c <= '9' )
				v = ( v << 4 ) | (unsigned)( c - '0' );
			else if( c >= 'A' && c <= 'F' )
				v = ( v << 4 ) | (unsigned)( c - 'A' + 10 );
			else
				return false;
		}
		*mask = v;
		return true;
	}

	// ---- the online list ----
	/// Behind the host's listed name. Never translated: it is a wire format that older builds show as text. Longer than a player
	/// name may be (g_lanPlayerNameLength 12), so no name passes for it.
	inline const char *listedSuffix( unsigned mask )
	{
		switch( mask & ( REFUSE_ANDROID | REFUSE_OTHERS ) )
		{
			case REFUSE_ANDROID: return " (no Android)";
			case REFUSE_OTHERS: return " (Android only)";
			default: return "";
		}
	}

	/// Take the suffix off a listed name and return what it said, 0 when there is none. The friends filter matches the bare name.
	inline unsigned takeListedSuffix( char *name )
	{
		static const unsigned bits[] = { REFUSE_ANDROID, REFUSE_OTHERS };
		const size_t len = strlen( name );
		for( unsigned bit : bits )
		{
			const char *s = listedSuffix( bit );
			const size_t n = strlen( s );
			if( len > n && strcmp( name + len - n, s ) == 0 )
			{
				name[ len - n ] = '\0';
				return bit;
			}
		}
		return 0;
	}

	// ---- the words, in every language Zero Hour shipped in ----
	// Here and not in a .csf: an edited .csf moves dataID and every peer would refuse every join. A .csf that has the label still wins
	// (FETCH_OR_SUBSTITUTE). \u escapes, because the compilers do not agree on the source file's encoding.
	enum Text
	{
		TEXT_ALLOW_ANDROID, TEXT_ALLOW_OTHERS,		///< the switch
		TEXT_TIP_ANDROID, TEXT_TIP_OTHERS,			///< its tooltip
		TEXT_REFUSED_ANDROID, TEXT_REFUSED_OTHERS,	///< what the refused player reads
		TEXT_TAG_ANDROID, TEXT_TAG_OTHERS,			///< the game list
		TEXT_COUNT
	};

	/// `language` as the registry spells it ("german", "German"); anything unknown reads English.
	inline const wchar_t *text( Text id, const char *language )
	{
		enum { LANGUAGES = 9 };
		static const char *const names[ LANGUAGES ] = { "english", "german", "french", "spanish", "italian", "korean", "chinese", "polish",
			"brazilian" };
		static const wchar_t *const words[ TEXT_COUNT ][ LANGUAGES ] = {
			{ // TEXT_ALLOW_ANDROID
				L"Allow Android players",
				L"Android-Spieler zulassen",
				L"Autoriser les joueurs Android",
				L"Permitir jugadores de Android",
				L"Consenti giocatori Android",
				L"Android \uD50C\uB808\uC774\uC5B4 \uD5C8\uC6A9",
				L"\u5141\u8A31 Android \u73A9\u5BB6",
				L"Zezwalaj graczom z Androida",
				L"Permitir jogadores no Android",
			},
			{ // TEXT_ALLOW_OTHERS
				L"Allow players on other devices",
				L"Spieler auf anderen Ger\u00E4ten zulassen",
				L"Autoriser les joueurs d'autres appareils",
				L"Permitir jugadores de otros dispositivos",
				L"Consenti giocatori di altri dispositivi",
				L"\uB2E4\uB978 \uAE30\uAE30 \uD50C\uB808\uC774\uC5B4 \uD5C8\uC6A9",
				L"\u5141\u8A31\u5176\u4ED6\u88DD\u7F6E\u7684\u73A9\u5BB6",
				L"Zezwalaj graczom z innych urz\u0105dze\u0144",
				L"Permitir jogadores de outros dispositivos",
			},
			{ // TEXT_TIP_ANDROID
				L"Off: Android players cannot join this game. Players already here stay.",
				L"Aus: Android-Spieler k\u00F6nnen diesem Spiel nicht beitreten. Wer schon hier ist, bleibt.",
				L"D\u00E9sactiv\u00E9 : les joueurs Android ne peuvent pas rejoindre cette partie. Les joueurs d\u00E9j\u00E0 pr\u00E9sents restent.",
				L"Desactivado: los jugadores de Android no pueden unirse a esta partida. Los que ya est\u00E1n se quedan.",
				L"Disattivato: i giocatori Android non possono unirsi a questa partita. Chi \u00E8 gi\u00E0 qui resta.",
				L"\uB044\uBA74 Android \uD50C\uB808\uC774\uC5B4\uB294 \uC774 \uAC8C\uC784\uC5D0 \uCC38\uAC00\uD560 \uC218 \uC5C6\uC2B5\uB2C8\uB2E4. \uC774\uBBF8 \uB4E4\uC5B4\uC628 \uD50C\uB808\uC774\uC5B4\uB294 \uB0A8\uC2B5\uB2C8\uB2E4.",
				L"\u95DC\u9589\u5F8C\uFF0CAndroid \u73A9\u5BB6\u7121\u6CD5\u52A0\u5165\u6B64\u904A\u6232\u3002\u5DF2\u5728\u623F\u9593\u5167\u7684\u73A9\u5BB6\u4E0D\u53D7\u5F71\u97FF\u3002",
				L"Wy\u0142\u0105czone: gracze z Androida nie mog\u0105 do\u0142\u0105czy\u0107 do tej gry. Gracze, kt\u00F3rzy ju\u017C tu s\u0105, zostaj\u0105.",
				L"Desligado: jogadores no Android n\u00E3o podem entrar nesta partida. Quem j\u00E1 est\u00E1 aqui fica.",
			},
			{ // TEXT_TIP_OTHERS
				L"Off: only Android players can join this game. Players already here stay.",
				L"Aus: Nur Android-Spieler k\u00F6nnen diesem Spiel beitreten. Wer schon hier ist, bleibt.",
				L"D\u00E9sactiv\u00E9 : seuls les joueurs Android peuvent rejoindre cette partie. Les joueurs d\u00E9j\u00E0 pr\u00E9sents restent.",
				L"Desactivado: solo los jugadores de Android pueden unirse a esta partida. Los que ya est\u00E1n se quedan.",
				L"Disattivato: solo i giocatori Android possono unirsi a questa partita. Chi \u00E8 gi\u00E0 qui resta.",
				L"\uB044\uBA74 Android \uD50C\uB808\uC774\uC5B4\uB9CC \uC774 \uAC8C\uC784\uC5D0 \uCC38\uAC00\uD560 \uC218 \uC788\uC2B5\uB2C8\uB2E4. \uC774\uBBF8 \uB4E4\uC5B4\uC628 \uD50C\uB808\uC774\uC5B4\uB294 \uB0A8\uC2B5\uB2C8\uB2E4.",
				L"\u95DC\u9589\u5F8C\uFF0C\u53EA\u6709 Android \u73A9\u5BB6\u53EF\u4EE5\u52A0\u5165\u6B64\u904A\u6232\u3002\u5DF2\u5728\u623F\u9593\u5167\u7684\u73A9\u5BB6\u4E0D\u53D7\u5F71\u97FF\u3002",
				L"Wy\u0142\u0105czone: tylko gracze z Androida mog\u0105 do\u0142\u0105czy\u0107 do tej gry. Gracze, kt\u00F3rzy ju\u017C tu s\u0105, zostaj\u0105.",
				L"Desligado: s\u00F3 jogadores no Android podem entrar nesta partida. Quem j\u00E1 est\u00E1 aqui fica.",
			},
			{ // TEXT_REFUSED_ANDROID
				L"This game does not accept Android players.",
				L"Dieses Spiel l\u00E4sst keine Android-Spieler zu.",
				L"Cette partie n'accepte pas les joueurs Android.",
				L"Esta partida no admite jugadores de Android.",
				L"Questa partita non accetta giocatori Android.",
				L"\uC774 \uAC8C\uC784\uC740 Android \uD50C\uB808\uC774\uC5B4\uB97C \uBC1B\uC9C0 \uC54A\uC2B5\uB2C8\uB2E4.",
				L"\u6B64\u904A\u6232\u4E0D\u63A5\u53D7 Android \u73A9\u5BB6\u3002",
				L"Ta gra nie przyjmuje graczy z Androida.",
				L"Esta partida n\u00E3o aceita jogadores no Android.",
			},
			{ // TEXT_REFUSED_OTHERS
				L"This game only accepts Android players.",
				L"Dieses Spiel l\u00E4sst nur Android-Spieler zu.",
				L"Cette partie n'accepte que les joueurs Android.",
				L"Esta partida solo admite jugadores de Android.",
				L"Questa partita accetta solo giocatori Android.",
				L"\uC774 \uAC8C\uC784\uC740 Android \uD50C\uB808\uC774\uC5B4\uB9CC \uBC1B\uC2B5\uB2C8\uB2E4.",
				L"\u6B64\u904A\u6232\u53EA\u63A5\u53D7 Android \u73A9\u5BB6\u3002",
				L"Ta gra przyjmuje tylko graczy z Androida.",
				L"Esta partida s\u00F3 aceita jogadores no Android.",
			},
			{ // TEXT_TAG_ANDROID
				L"no Android",
				L"ohne Android",
				L"sans Android",
				L"sin Android",
				L"senza Android",
				L"Android \uC81C\uC678",
				L"\u4E0D\u542B Android",
				L"bez Androida",
				L"sem Android",
			},
			{ // TEXT_TAG_OTHERS
				L"Android only",
				L"nur Android",
				L"Android seulement",
				L"solo Android",
				L"solo Android",
				L"Android \uC804\uC6A9",
				L"\u50C5\u9650 Android",
				L"tylko Android",
				L"s\u00F3 Android",
			},
		};
		int lang = 0;
		for( int i = 0; language != nullptr && i < LANGUAGES; ++i )
		{
			const char *a = names[ i ], *b = language;
			while( *a != '\0' && ( *b == *a || *b == *a - 'a' + 'A' ) )
				++a, ++b;
			if( *a == '\0' && *b == '\0' )
				lang = i;
		}
		return words[ id ][ lang ];
	}

	/// The label a .csf may override each with.
	inline const char *labelId( Text id )
	{
		static const char *const ids[ TEXT_COUNT ] = { "GUI:GXAllowAndroid", "GUI:GXAllowOtherDevices", "TOOLTIP:GXAllowAndroid",
			"TOOLTIP:GXAllowOtherDevices", "LAN:ErrorNoAndroid", "LAN:ErrorAndroidOnly", "GUI:GXNoAndroidTag", "GUI:GXAndroidOnlyTag" };
		return ids[ id ];
	}

	/// The refused player's sentence, from its own platform: the deny needs to carry no more than its reason.
	inline Text refusal( const char *platform ) { return isAndroid( platform ) ? TEXT_REFUSED_ANDROID : TEXT_REFUSED_OTHERS; }

	/// The game list's tag for a room, or TEXT_COUNT when there is nothing to say.
	inline Text listTag( unsigned mask )
	{
		const char *s = listedSuffix( mask );
		return s[ 0 ] == '\0' ? TEXT_COUNT : ( mask & REFUSE_ANDROID ) != 0 ? TEXT_TAG_ANDROID : TEXT_TAG_OTHERS;
	}
}
