// (Stage 1966, docs/TDD_1966_PALE_TOGETHER.md) puzzle 45a: a violet fades more slowly in the cold, so the tube in the ice is begun first. The
// two are pale at the same moment only by a head start: begun together they never are.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

namespace {

using json = nlohmann::json;

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/pale_together.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void pour(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
bool both(const lab::Lab &l) {
	const lab::LabView seen = l.view();
	return seen.goals.size() == 2 && std::all_of(seen.goals.begin(), seen.goals.end(), [](const lab::Goal &g) { return g.met; });
}
// whether the two are ever pale together in the next SECONDS, looked at every STEP of the lab's seconds
bool won(lab::Lab &l, double seconds, double step = 5.0) {
	for (double t = 0.0; t < seconds; t += step) {
		wait(l, step);
		if (both(l)) {
			return true;
		}
	}
	return false;
}
double celsius(const lab::Lab &l, const std::string &id) {
	const lab::LabView seen = l.view();
	for (const lab::ItemView &v : seen.items) {
		if (v.id == id) {
			return v.celsius;
		}
	}
	FAIL("no " << id);
	return 0.0;
}

} // namespace

TEST_CASE("pale together: the soda into both tubes at once never has them pale together, nor two lots of it in the cold one (Stage 1966)") {
	auto once = bench();
	pour(*once, "b1", "warm");
	pour(*once, "b2", "cold");
	CHECK_FALSE(won(*once, 600));

	auto twice = bench();
	pour(*twice, "b1", "warm");
	pour(*twice, "b2", "cold");
	pour(*twice, "b3", "cold");
	CHECK_FALSE(won(*twice, 600));
}

TEST_CASE("pale together: the cold one begun some two to six minutes ahead wins, and one minute or eight does not (Stage 1966)") {
	for (const auto &[ahead, wins] : { std::pair{ 60.0, false }, std::pair{ 140.0, true }, std::pair{ 250.0, true }, std::pair{ 370.0, true }, std::pair{ 480.0, false } }) {
		CAPTURE(ahead);
		auto l = bench();
		pour(*l, "b1", "cold");
		wait(*l, ahead);
		pour(*l, "b2", "warm");
		CHECK(won(*l, 400) == wins);
	}
}

TEST_CASE("pale together: at a fast clock, 15 of the lab's seconds a frame, the moment is not stepped over (Stage 1966)") {
	auto l = bench();
	pour(*l, "b1", "cold");
	wait(*l, 250);
	pour(*l, "b2", "warm");
	CHECK(won(*l, 400, 15.0));
}

TEST_CASE("pale together: the cold tube taken out to fade is warm no sooner for it, and the warm one chilled stays cold too long (Stage 1966)") {
	auto out = bench();
	must(*out, { { "do", "place" }, { "item", "cold" }, { "at", { 14, 23 } } });
	pour(*out, "b1", "warm");
	pour(*out, "b2", "cold");
	wait(*out, 60);
	CHECK(celsius(*out, "cold") < 6.0);
	CHECK_FALSE(won(*out, 600));

	auto chilled = bench();
	must(*chilled, { { "do", "stand" }, { "item", "warm" }, { "in", "bath" } });
	wait(*chilled, 300);
	pour(*chilled, "b1", "warm");
	pour(*chilled, "b2", "cold");
	wait(*chilled, 200);
	must(*chilled, { { "do", "place" }, { "item", "warm" }, { "at", { 19, 23 } } });
	CHECK(celsius(*chilled, "warm") < 10.0);
	CHECK_FALSE(won(*chilled, 600));
}

TEST_CASE("pale together: with no violet left in any tube the bench says so, and not before (Stage 1966)") {
	const auto spoilt = [](const lab::Lab &l) {
		const lab::LabView seen = l.view();
		return std::any_of(seen.spoils.begin(), seen.spoils.end(), [](const lab::Goal &g) { return g.spoilt; });
	};
	auto l = bench();
	pour(*l, "b1", "warm");
	pour(*l, "b2", "warm_try");
	wait(*l, 900);
	CHECK_FALSE(spoilt(*l));
	pour(*l, "b3", "cold");
	pour(*l, "b4", "cold_try");
	wait(*l, 3000);
	CHECK(spoilt(*l));
}
