#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

// A test case made several ctest entries (`// ctest: parts N` before it, native/CMakeLists.txt): LAB_PART=i/N,
// the i-th of them, does the i-th share of its heaviest loop; alone (no LAB_PART), the whole.
struct Part {
	int index = 0, count = 1;
	// the i-th of the loop's items is this part's: by a hash of i (splitmix64), so that a run of dear items
	// next to each other (a vessel's pixels) is shared among the parts
	bool mine(size_t i) const {
		uint64_t z = static_cast<uint64_t>(i) + 0x9e3779b97f4a7c15ull;
		z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ull;
		z = (z ^ (z >> 27)) * 0x94d049bb133111ebull;
		z ^= z >> 31;
		return static_cast<int>(z % static_cast<uint64_t>(count)) == index;
	}
};
inline Part part() {
	static const Part p = [] {
		Part q;
		const char *env = std::getenv("LAB_PART");
		int i = 0, n = 1;
		if (env != nullptr && std::sscanf(env, "%d/%d", &i, &n) == 2 && n >= 1 && i >= 0 && i < n) {
			q.index = i;
			q.count = n;
		}
		return q;
	}();
	return p;
}

// the threads a test's own loop may run on: LAB_THREADS where ctest runs cases side by side, else all
inline unsigned test_threads() {
	const char *env = std::getenv("LAB_THREADS");
	const int asked = env != nullptr ? std::atoi(env) : static_cast<int>(std::thread::hardware_concurrency());
	return asked < 1 ? 1u : static_cast<unsigned>(asked);
}

// (Stage 1676) a test's own loop dealt among its threads (test_threads): does(i) for each i below n, the next one to
// whichever thread is free. For a loop whose items share nothing (a screen each). doctest takes a CHECK from any thread;
// a REQUIRE's throw ends the loop and is thrown again here, on the case's own thread.
template <typename Does>
void dealt(size_t n, const Does &does) {
	std::atomic<size_t> next{ 0 };
	std::exception_ptr thrown;
	std::mutex held;
	const auto deal = [&] {
		for (size_t i = next++; i < n; i = next++) {
			try {
				does(i);
			} catch (...) {
				const std::lock_guard<std::mutex> lock(held);
				if (!thrown) {
					thrown = std::current_exception();
				}
				next = n;
				return;
			}
		}
	};
	std::vector<std::thread> threads;
	for (size_t t = 1; t < std::min<size_t>(test_threads(), n); ++t) {
		threads.emplace_back(deal);
	}
	deal();
	for (std::thread &t : threads) {
		t.join();
	}
	if (thrown) {
		std::rethrow_exception(thrown);
	}
}
