// The notes of GameClient/GXCaptureBar.h: who captures what, and how far it is.
#include <cstdio>
#include "GameClient/GXCaptureBar.h"
static int s_failed = 0;
#define CHECK(x) do { if (!(x)) { ++s_failed; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main()
{
	using namespace GXCaptureBar;
	static Board b;
	clear(b);
	CHECK(find(b, 7, 0) == nullptr && find(b, 0, 0) == nullptr);
	tell(b, 7, 100, 300, 400, 50);
	const Note *n = find(b, 7, 50);
	CHECK(n != nullptr && n->by == 100 && done(*n) > 0.249f && done(*n) < 0.251f);
	CHECK(find(b, 7, 53) != nullptr && find(b, 7, 54) == nullptr);		// it stopped
	CHECK(find(b, 7, 49) == nullptr);		// a save from before
	// two soldiers on one building: the faster one counts, and the slower one takes over when that one is gone
	tell(b, 7, 100, 200, 400, 60); tell(b, 7, 101, 100, 400, 60); tell(b, 7, 100, 199, 400, 61);
	CHECK(find(b, 7, 61)->by == 101);
	tell(b, 7, 100, 190, 400, 70);
	CHECK(find(b, 7, 70)->by == 100);
	tell(b, 0, 1, 1, 1, 70); tell(b, 8, 1, 1, 0, 70);
	CHECK(find(b, 8, 70) == nullptr);
	// more captures than places: the extra ones have no bar, nothing is overwritten
	clear(b);
	for (unsigned int i = 1; i <= 100; ++i) tell(b, i, 500 + i, 10, 20, 80);
	int have = 0;
	for (unsigned int i = 1; i <= 100; ++i) if (const Note *k = find(b, i, 80)) { ++have; CHECK(k->by == 500 + i); }
	CHECK(have == PLACES);
	tell(b, 100, 600, 10, 20, 90);
	CHECK(find(b, 100, 90) != nullptr);		// old places are free again
	Note late = { 1, 1, 50, 20, 0 }; tell(b, 9, 1, late.left, late.total, 90);
	CHECK(done(*find(b, 9, 90)) == 0.0f);
	CHECK(shows(true, true, false) && shows(true, false, true) && !shows(true, false, false) && !shows(false, true, true));
	printf(s_failed ? "%d FAILED\n" : "all right\n", s_failed);
	return s_failed != 0;
}
