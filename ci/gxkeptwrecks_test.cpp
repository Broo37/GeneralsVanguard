// The list of Common/GXKeptWrecks.h: which burnt out wrecks stay.
#include <cstdio>
#include "Common/GXKeptWrecks.h"
static int s_failed = 0;
#define CHECK(x) do { if (!(x)) { ++s_failed; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
int main()
{
	using namespace GXKeptWrecks;
	CHECK(wanted(-3) == 0 && wanted(0) == 0 && wanted(150) == 150 && wanted(99999) == MOST);
	List l;
	CHECK(!has(l, 5) && !stays(l, 5, 10));
	const unsigned int ids[] = { 40, 10, 30, 20, 10 };		// after a load they come in any order, and twice
	for (unsigned int id : ids) add(l, id);
	CHECK(l.size() == 4 && l.front() == 10 && l.back() == 40);
	CHECK(stays(l, 10, 4) && !stays(l, 10, 3) && stays(l, 20, 3) && stays(l, 40, 1) && !stays(l, 40, 0));
	CHECK(!stays(l, 25, 4));
	drop(l, 10); drop(l, 10); drop(l, 99);
	CHECK(l.size() == 3 && !has(l, 10) && has(l, 20) && stays(l, 20, 3));
	// a long match: never more than wanted, and always the newest
	List m;
	for (unsigned int id = 1; id <= 2000; ++id)
	{
		add(m, id);
		if (!stays(m, m.front(), 150)) drop(m, m.front());
		CHECK(m.size() <= 150);
	}
	CHECK(m.front() == 1851 && m.back() == 2000);
	printf(s_failed ? "%d FAILED\n" : "all right\n", s_failed);
	return s_failed != 0;
}
