// The rule of GameClient/GXSceneSkip.h: when Space skips a mission's scene.
#include <cstdio>
typedef bool Bool;
#include "GameClient/GXSceneSkip.h"

static int s_failed = 0;
#define CHECK(x) do { if (!(x)) { ++s_failed; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)

int main()
{
	using GXSceneSkipRule::Now;
	using GXSceneSkipRule::canSkip;
	const Now scene = { true, true, false, true, true, false };
	CHECK(canSkip(scene));
	// exactly one of the 64 cases is a scene: each fact alone turns it off
	int yes = 0;
	for (int i = 0; i < 64; ++i)
	{
		const Now n = { (i & 1) != 0, (i & 2) != 0, (i & 4) != 0, (i & 8) != 0, (i & 16) != 0, (i & 32) != 0 };
		if (canSkip(n)) { ++yes; CHECK(i == (1 | 2 | 8 | 16)); }
	}
	CHECK(yes == 1);
	printf(s_failed ? "%d FAILED\n" : "all right\n", s_failed);
	return s_failed != 0;
}
