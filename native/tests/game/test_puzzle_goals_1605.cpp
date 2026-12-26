// (Stage 1605) The goals review (PZ1; the Inbox's, 2026-12-26): a goal an exploit meets is mended in a stage. Puzzle 30's cold cup
// is the water below 12 C: the water must still be in the cup (docs/roadmap/PUZZLE_WALKTHROUGHS.md, 30).
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
nlohmann::json tip_all(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
}

} // namespace

TEST_CASE("goals review: 30, the cold cup counts only with its water in it, and the saltpetre in the water still meets it (Stage 1605)") {
	const std::string path = "data/puzzles/cold_without_ice.json";
	{ // the way: the saltpetre into the water, stirred
		auto l = bench_of(path);
		must(*l, nlohmann::json{ { "do", "stir" }, { "vessel", "cup" }, { "on", true } });
		must(*l, tip_all("saltpetre", "cup", "potassium_nitrate"));
		must(*l, wait_s(120));
		CHECK(all_met(*l));
	}
	{ // the exploit: the water poured away into the salt's beaker, then the saltpetre on the bare glass: whatever the cup reads, no water is in it
		auto l = bench_of(path);
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "cup" }, { "to", "salt" }, { "all", true } });
		must(*l, tip_all("saltpetre", "cup", "potassium_nitrate"));
		must(*l, wait_s(120));
		CHECK_FALSE(all_met(*l));
	}
	{ // the bench as opened: the water is there but not cold
		auto l = bench_of(path);
		CHECK_FALSE(all_met(*l));
	}
}
