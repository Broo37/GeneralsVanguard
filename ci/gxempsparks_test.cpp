// The book of GameLogic/GXEmpSparks.h: which sparks a shut down unit still wears.
#include <cstdio>
#include "GameLogic/GXEmpSparks.h"
static int s_failed = 0;
#define CHECK(x) do { if (!(x)) { ++s_failed; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main()
{
	using namespace GXEmpSparks;
	Book b;
	const int fx = 0, other = 0;
	Set &a = b.worn(7, &fx, 100, 1);
	CHECK(a.ids.empty());
	a.until = 200; a.ids = { 1, 2, 3 };
	CHECK(b.worn(7, &fx, 150, 1).ids.size() == 3);			// hit again while they last: the same ones
	CHECK(b.worn(7, &other, 150, 1).ids.empty());				// another effect has its own
	CHECK(b.worn(8, &fx, 150, 1).ids.empty());					// so has another unit
	CHECK(b.worn(7, &fx, 199, 1).ids.size() == 3);
	CHECK(b.worn(7, &fx, 200, 1).ids.empty());					// gone out: a new set
	Set &c = b.worn(7, &fx, 210, 1);
	c.until = 400; c.ids = { 9 };
	CHECK(b.worn(7, &fx, 5, 2).ids.empty());						// a new match or a load: the numbers mean nothing any more
	CHECK(b.size() == 1);
	// a long match: units that were hit long ago do not stay in the book
	for (unsigned int id = 1; id <= 20000; ++id)
	{
		Set &s = b.worn(id, &fx, id * 10, 2);
		s.until = id * 10 + 300; s.ids.push_back(id);
		CHECK(b.size() <= Book::TIDY * 2);
	}
	// many at once: all kept while they last
	Book m;
	for (unsigned int id = 1; id <= 1000; ++id) { Set &s = m.worn(id, &fx, 1, 1); s.until = 50; s.ids.push_back(id); }
	for (unsigned int id = 1; id <= 1000; ++id) CHECK(m.worn(id, &fx, 2, 1).ids.size() == 1);
	printf(s_failed ? "%d FAILED\n" : "all right\n", s_failed);
	return s_failed != 0;
}
