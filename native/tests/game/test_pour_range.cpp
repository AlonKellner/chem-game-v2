// (Stage 1736) the pour bars' regions: one pure function (lab/pour_range.hpp), read by the rails, the line's colour and the words.
#include <doctest/doctest.h>

#include <random>

#include "lab/pour_range.hpp"

TEST_CASE("pour range: over random holdings the regions are ordered, green ends at the mark, red starts past the brim, and nothing outside least to most has a colour (Stage 1736)") {
	std::mt19937 rng(1736);
	const auto pick = [&](double lo, double hi) { return std::uniform_real_distribution<double>(lo, hi)(rng); };
	size_t green = 0, yellow = 0, red = 0, none = 0;
	for (int n = 0; n < 20000; ++n) {
		const double brim = pick(1.0, 500.0);
		const double mark = n % 5 == 0 ? 0.0 : pick(0.1, 1.0) * brim; // (a fifth has no print)
		const double into0 = n % 7 == 0 ? pick(0.0, 1.3 * brim) : pick(0.0, brim); // (some already past the brim)
		const double held = n % 11 == 0 ? pick(0.0, 0.2) : pick(0.0, 600.0);
		const lab::PourRange r = lab::pour_range(held, into0, mark, brim, 0.05);
		CHECK(r.green_end <= r.yellow_end + 1e-12);
		CHECK(r.yellow_end <= r.most + 1e-12);
		CHECK(r.at(r.least * 0.5) == lab::Region::None);
		CHECK(r.at(r.most + 1.0) == lab::Region::None);
		if (!r.any()) {
			continue;
		}
		for (int k = 0; k <= 40; ++k) {
			const double p = r.least + (r.most - r.least) * k / 40.0;
			const lab::Region at = r.at(p);
			const double level = into0 + p, top = mark > 0.0 ? std::min(mark, brim) : brim;
			// the colour says where the target's level ends up: within the mark, over it under the brim, or spilling
			const lab::Region want = level <= top + 1e-9 ? lab::Region::Green : level <= brim + 1e-9 ? lab::Region::Yellow : lab::Region::Red;
			CHECK_MESSAGE((at == want), "p ", p, " into ", into0, " mark ", mark, " brim ", brim, " held ", held);
			green += at == lab::Region::Green;
			yellow += at == lab::Region::Yellow;
			red += at == lab::Region::Red;
		}
		none += 1;
	}
	CHECK_MESSAGE((green > 100 && yellow > 100 && red > 100), "every region is met: ", green, ", ", yellow, ", ", red, " of ", none, " holdings");
}

TEST_CASE("pour range: the mockup's example, and the edges: a full target, an empty source, a target with no mark (Stage 1736)") {
	// 90 mL over 50 mL, mark 100, brim 120: green to 50 mL poured, yellow to 70, red from there to 90
	const lab::PourRange r = lab::pour_range(90.0, 50.0, 100.0, 120.0, 0.05);
	CHECK(r.green_end == doctest::Approx(50.0));
	CHECK(r.yellow_end == doctest::Approx(70.0));
	CHECK(r.at(30.0) == lab::Region::Green);
	CHECK(r.at(60.0) == lab::Region::Yellow);
	CHECK(r.at(80.0) == lab::Region::Red);
	CHECK(r.at(95.0) == lab::Region::None);
	CHECK(r.green());
	// a target already at its mark: no green, no icons; yellow starts at the least
	const lab::PourRange full = lab::pour_range(90.0, 100.0, 100.0, 120.0, 0.05);
	CHECK(!full.green());
	CHECK(full.at(0.05) == lab::Region::Yellow);
	// past the brim: red alone
	CHECK(lab::pour_range(90.0, 125.0, 100.0, 120.0, 0.05).at(1.0) == lab::Region::Red);
	// an empty source: nothing to read
	CHECK(!lab::pour_range(0.0, 50.0, 100.0, 120.0, 0.05).any());
	// no print: the brim stands for the mark, no yellow
	const lab::PourRange bare = lab::pour_range(90.0, 50.0, 0.0, 120.0, 0.05);
	CHECK(bare.green_end == doctest::Approx(70.0));
	CHECK(bare.green_end == doctest::Approx(bare.yellow_end));
}
