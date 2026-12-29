// The helper pool of the drawing (GXParallel.h): every item runs exactly once, whichever hand-off is used and however the two
// follow each other; a dispatch is over when gxParallelFor returns; and what a hand-off costs with nothing to do.
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include "W3DDevice/GameClient/GXParallel.h"

static int s_failed = 0;
static void check(bool ok, const char *what)
{
	if (!ok) { ++s_failed; std::printf("FAILED: %s\n", what); }
}

struct Work
{
	std::vector<std::atomic<int>> hits;
	std::atomic<int> running{ 0 };
	explicit Work(int n) : hits(n) {}
};

static void job(void *ctx, int begin, int end)
{
	Work &w = *static_cast<Work *>(ctx);
	w.running.fetch_add(1);
	for (int i = begin; i < end; ++i)
	{
		volatile double x = i;
		for (int k = 0; k < 40; ++k) x = x * 1.0000001 + k;
		w.hits[i].fetch_add(1);
	}
	w.running.fetch_sub(1);
}

static void nested(void *ctx, int begin, int end)	// a dispatch inside a job runs on the job's own thread
{
	for (int i = begin; i < end; ++i)
		gxParallelFor(8, 1, job, static_cast<std::unique_ptr<Work> *>(ctx)[i].get());
}

static void nothing(void *, int, int) {}

static bool once(int n, int chunk)
{
	Work w(n);
	gxParallelFor(n, chunk, job, &w);
	if (w.running.load() != 0) return false;	// somebody still works on memory that goes away now
	for (auto &h : w.hits)
		if (h.load() != 1) return false;
	return true;
}

static double cost(bool quick, int n, int chunk)
{
	gxParallelQuick(quick);
	std::vector<double> us;
	for (int i = 0; i < 4000; ++i)
	{
		const auto t = std::chrono::steady_clock::now();
		gxParallelFor(n, chunk, nothing, nullptr);
		us.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count());
	}
	std::sort(us.begin(), us.end());
	return us[us.size() / 2];
}

int main()
{
	std::printf("helpers: %d\n", gxParallelWorkers());
	for (int quick = 0; quick < 2; ++quick)
	{
		gxParallelQuick(quick != 0);
		bool ok = true;
		for (int round = 0; round < 3000 && ok; ++round)
			ok = once(1 + round % 700, 1 + round % 17);
		check(ok, quick ? "quick: every item once" : "classic: every item once");
	}
	bool ok = true;
	for (int round = 0; round < 20000 && ok; ++round)	// the two in every order, small jobs so late workers are common
	{
		gxParallelQuick(((round * 7919) >> 3) & 1);
		ok = once(2 + round % 60, 1 + round % 5);
	}
	check(ok, "both hand-offs mixed: every item once");
	for (int quick = 0; quick < 2; ++quick)
	{
		gxParallelQuick(quick != 0);
		std::vector<std::unique_ptr<Work>> inner;
		for (int i = 0; i < 40; ++i) inner.push_back(std::make_unique<Work>(8));
		gxParallelFor(40, 1, nested, inner.data());
		bool all = true;
		for (auto &w : inner) for (auto &h : w->hits) all = all && h.load() == 1;
		check(all, "a dispatch inside a job");
		gxParallelFor(0, 4, job, nullptr);	// nothing to do: the job is not called
	}
	for (int chunks : { 2, 4, 12 })
		std::printf("empty hand-off, %d chunks: classic %.1f us, quick %.1f us\n", chunks, cost(false, chunks, 1), cost(true, chunks, 1));
	std::printf(s_failed ? "%d FAILED\n" : "all good\n", s_failed);
	return s_failed ? 1 : 0;
}
