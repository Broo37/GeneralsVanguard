// The rules and the shape of GameClient/GXUnitLines.h: the builders', the aircraft's and the orders' lines.
#include <cstdio>
#include "GameClient/GXUnitLines.h"
static int s_failed = 0;
#define CHECK(x) do { if (!(x)) { ++s_failed; printf("FAILED line %d: %s\n", __LINE__, #x); } } while (0)
using namespace GXUnitLines;
static bool same(float a, float b, float by = 0.01f) { return fabsf(a - b) < by; }

// how much of the way the coloured quads cover (the second half of the corners: the dark ones come first)
static float covered(const Verts &v, float *last)
{
	float sum = 0.0f;
	*last = 0.0f;
	for (size_t q = v.size() / 8; q < v.size() / 4; ++q)
	{
		const float a = (v[q * 4].x + v[q * 4 + 1].x) * 0.5f, b = (v[q * 4 + 2].x + v[q * 4 + 3].x) * 0.5f;
		sum += b - a;
		if (b > *last) *last = b;
	}
	return sum;
}

int main()
{
	// settings
	CHECK(airMode(-1) == AIR_OFF); CHECK(airMode(0) == AIR_OFF); CHECK(airMode(1) == AIR_SELECTED); CHECK(airMode(2) == AIR_ALL); CHECK(airMode(9) == AIR_ALL);
	// every order has its own colour, none has none
	const Order all[] = { ORDER_MOVE, ORDER_ATTACK, ORDER_ATTACK_MOVE, ORDER_GUARD, ORDER_ENTER };
	CHECK(orderColour(ORDER_NONE) == 0u);
	for (Order a : all) { CHECK((orderColour(a) >> 24) == 255u); for (Order b : all) CHECK(a == b || orderColour(a) != orderColour(b)); }
	// a crowd fades, but never away
	CHECK(crowdAlpha(1) == 1.0f); CHECK(crowdAlpha(10) == 1.0f); CHECK(crowdAlpha(30) < 1.0f); CHECK(crowdAlpha(500) == 0.45f);
	for (int i = 1; i < 300; ++i) CHECK(crowdAlpha(i + 1) <= crowdAlpha(i));
	CHECK(fade(0xFF123456u, 0.5f) == 0x80123456u); CHECK(fade(0xFF123456u, 2.0f) == 0xFF123456u); CHECK(fade(0xFF123456u, -1.0f) == 0x00123456u);
	// dark players' colours get lighter, light ones stay
	CHECK(clear(0xFFFFFF00u) == 0xFFFFFF00u); CHECK(clear(0xFF3333FFu) != 0xFF3333FFu);
	CHECK((clear(0xFF3333FFu) & 255u) >= 254u); CHECK((clear(0xFF3333FFu) >> 16 & 255u) > 80u); CHECK((clear(0xFF000000u) >> 24) == 255u);
	// the arch: ends where it should, highest in the middle
	{
		std::vector<Point> way;
		const Point a = point(0, 0, 10), b = point(300, 0, 30);
		arch(way, a, b);
		CHECK(way.size() >= 13 && way.size() <= 65);
		CHECK(same(way.front().x, 0) && same(way.front().z, 10)); CHECK(same(way.back().x, 300) && same(way.back().z, 30));
		float top = 0;
		for (const Point &p : way) if (p.z > top) top = p.z;
		CHECK(top > 60.0f && top < 72.0f);
		way.clear(); arch(way, a, a); CHECK(way.size() == 13);			// standing on it: no crash
		CHECK(archHeight(10000.0f) == 70.0f);
	}
	// on the ground: every point lies on it, a second leg does not repeat the corner, long ways stay cheap
	{
		const auto hill = [](float x, float y) { return x * 0.1f + y; };
		std::vector<Point> way;
		lay(way, point(0, 0, 99), point(95, 0, 99), 1.5f, true, hill);
		CHECK(way.size() == 11);
		for (const Point &p : way) CHECK(same(p.z, p.x * 0.1f + 1.5f));
		const size_t one = way.size();
		lay(way, point(95, 0, 0), point(95, 50, 0), 1.5f, false, hill);
		CHECK(way[one].y > 0.0f); CHECK(same(way.back().y, 50.0f));
		way.clear(); lay(way, point(0, 0, 0), point(9000, 0, 0), 0, true, hill); CHECK(way.size() == 201);
	}
	// the kept heights: right between the corners, asked once, again after a while, and not past the map's ends
	{
		Heights h;
		int asked = 0;
		const auto ask = [&asked](float x, float y) { ++asked; return x * 0.5f + y; };
		CHECK(same(h.at(33.0f, 7.0f, 0u, ask), 23.5f)); CHECK(asked == 1);		// no size yet: the real one
		h.size(1000.0f, 500.0f); asked = 0;
		CHECK(same(h.at(33.0f, 7.0f, 100u, ask), 23.5f)); CHECK(asked == 4);
		CHECK(same(h.at(36.0f, 2.0f, 200u, ask), 20.0f)); CHECK(asked == 4);
		h.size(1000.0f, 500.0f); h.at(36.0f, 2.0f, 300u, ask); CHECK(asked == 4);
		h.at(36.0f, 2.0f, 100u + 8000u, ask); CHECK(asked == 8);
		h.forget(); h.at(36.0f, 2.0f, 9000u, ask); CHECK(asked == 12);
		h.at(-500.0f, -500.0f, 1u, ask); h.at(99999.0f, 99999.0f, 1u, ask);
		h.size(0.0f, 0.0f); h.at(5.0f, 5.0f, 1u, ask);
		h.size(1e9f, 1e9f); h.at(5.0f, 5.0f, 1u, ask);
		h.forget(); asked = 0; h.at(5.0f, 5.0f, 4294967000u, ask); h.at(5.0f, 5.0f, 10u, ask); CHECK(asked == 4);	// across the clock's wrap
	}
	// a big group: lines side by side to one spot are one line, another order or spot is its own, a few units all have theirs
	{
		Drawn few(12), many(80);
		int a = 0, b = 0;
		for (int i = 0; i < 12; ++i) a += few.isNew(ORDER_MOVE, point(0, (float)i, 0), point(500, (float)i, 0));
		for (int i = 0; i < 80; ++i) b += many.isNew(ORDER_MOVE, point((float)(i % 10) * 20, (float)(i / 10) * 20, 0), point(900 + (float)(i % 10) * 20, (float)(i / 10) * 20, 0));
		CHECK(a == 12); CHECK(b >= 6 && b <= 16);
		CHECK(many.isNew(ORDER_ATTACK, point(0, 0, 0), point(900, 0, 0)));
		CHECK(many.isNew(ORDER_MOVE, point(0, 0, 0), point(0, 900, 0)));
		CHECK(many.isNew(ORDER_MOVE, point(2000, 0, 0), point(900, 0, 0)));
	}
	// an aircraft's marks: every look draws, lies on the ground at its foot and stays near it; an unknown number is the arrow
	CHECK(airLook(0) == LOOK_PLAIN); CHECK(airLook(3) == LOOK_ARROW); CHECK(airLook(-1) == LOOK_ARROW); CHECK(airLook(99) == LOOK_ARROW);
	for (int look = 0; look < LOOKS; ++look)
		for (float high = 15.0f; high < 3000.0f; high *= 3.0f)
		{
			Verts v;
			const auto slope = [](float x, float) { return x * 0.2f; };
			Builder(v, point(0, -300, 300)).aircraft(look, point(100, 50, 20 + high), point(100, 50, 20), 12.0f, 1.0f, 2.0f, 0xFF00FF00u, slope);
			CHECK(!v.empty() && v.size() % 8 == 0 && v.size() < 1200);
			int low = 0;
			for (const Vert &p : v)
			{
				CHECK(p.x == p.x && fabsf(p.x - 100) < 60 && fabsf(p.y - 50) < 60 && p.z < high + 30);
				if (fabsf(p.z - p.x * 0.2f) < 3.0f) ++low;
			}
			CHECK(low >= 40);
		}
	// dashes: cover their part at every moment, over the corners too, and never run past the end
	for (int parts = 1; parts <= 9; parts += 4)
		for (int f = 0; f < 10; ++f)
		{
			std::vector<Point> way;
			for (int i = 0; i <= parts; ++i) way.push_back(point(200.0f * (float)i / (float)parts, 0, 0));
			Verts v;
			Builder(v, point(100, -300, 300)).dashes(way, 20.0f, (float)f / 10.0f, 0xFFFF0000u);
			CHECK(!v.empty() && v.size() % 8 == 0);
			float last = 0;
			const float part = covered(v, &last);
			CHECK(part > 200.0f * DASH_PART - 13.0f && part < 200.0f * DASH_PART + 13.0f);
			CHECK(last <= 200.01f);
		}
	// they move forward
	{
		std::vector<Point> way; way.push_back(point(0, 0, 0)); way.push_back(point(100, 0, 0));
		Verts a, b;
		Builder(a, point(50, 0, 300)).dashes(way, 20.0f, 0.1f, 0xFFFF0000u);
		Builder(b, point(50, 0, 300)).dashes(way, 20.0f, 0.3f, 0xFFFF0000u);
		CHECK(a[a.size() / 2].x < b[b.size() / 2].x || a[a.size() / 2].x < 1.0f);
	}
	CHECK(flowAt(0) == 0.0f); for (unsigned ms = 0; ms < 5000; ms += 7) CHECK(flowAt(ms) >= 0.0f && flowAt(ms) < 1.0f);
	CHECK(flowAt(4294967295u) < 1.0f);
	// a plumb line can be seen from the side, and right from above it does no harm
	{
		std::vector<Point> way; way.push_back(point(0, 0, 100)); way.push_back(point(0, 0, 0));
		Verts v;
		Builder(v, point(0, -300, 300)).line(way, 0xFF00FF00u);
		CHECK(v.size() == 8); CHECK(v[4].x != v[5].x); CHECK(v[4].colour == 0xFF00FF00u); CHECK((v[0].colour & 0xFFFFFFu) == 0u);
		Verts w;
		Builder(w, point(0, 0, 300)).line(way, 0xFF00FF00u);
		for (const Vert &p : w) CHECK(p.x == p.x);
	}
	// the width follows the zoom, between its ends
	CHECK(halfWidth(1.0f) == 0.3f); CHECK(halfWidth(99999.0f) == 2.4f); CHECK(halfWidth(600.0f) > halfWidth(300.0f));
	CHECK(dashStep(1.0f) == 10.0f); CHECK(dashStep(99999.0f) == 40.0f);
	printf(s_failed ? "%d FAILED\n" : "all right\n", s_failed);
	return s_failed != 0;
}
