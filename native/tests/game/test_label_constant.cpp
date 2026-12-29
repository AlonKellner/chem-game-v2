// Stage 1558: a label's text stays as its author wrote it (the user, 2026-12-26: most labels are pre-written and constant;
// they do not change when the contents change, so a puzzle controls exactly what a label says; only a very specific label
// updates by itself, and none is declared that way yet). GAME_SPEC §13.10; docs/TDD_1558_LABELS_CONSTANT.md.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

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
// every item's declared labels by type and text (a mystery's hidden "right" is not a text)
std::map<std::string, std::vector<std::string>> words_of(const lab::Lab &l) {
	std::map<std::string, std::vector<std::string>> out;
	for (const lab::ItemView &it : l.view().items) {
		for (const lab::VesselLabel &v : it.labels) {
			out[it.id].push_back(v.type + ":" + v.text);
		}
	}
	return out;
}

} // namespace

TEST_CASE("labels: a given label keeps its words through a pour, the contents changing (puzzle 2, Stage 1558)") {
	auto l = bench_of("data/puzzles/one_cup_short.json");
	const auto before = words_of(*l);
	REQUIRE_FALSE(before.empty()); // its three cups wear given labels
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "cup_c" }, { "to", "cup_a" }, { "ml", 2.0 } });
	must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 60 } });
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "cup_a" }, { "to", "cup_b" }, { "all", true } });
	must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 60 } });
	CHECK(words_of(*l) == before); // "water" still reads water over cup_a, which now holds acid water
}

TEST_CASE("labels: a mystery label keeps its words through a pour (puzzle 37, Stage 1558)") {
	auto l = bench_of("data/puzzles/acid_or_water.json");
	const auto before = words_of(*l);
	REQUIRE_FALSE(before.empty());
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "c1" }, { "to", "t1" }, { "ml", 2.0 } });
	must(*l, nlohmann::json{ { "do", "tip" }, { "from", "chalk" }, { "to", "t1" }, { "species", "calcium_carbonate" }, { "g", 0.05 } });
	must(*l, nlohmann::json{ { "do", "wait" }, { "seconds", 300 } });
	CHECK(words_of(*l) == before);
}

TEST_CASE("labels: the self-test: a label whose words differ is told apart (Stage 1558)") {
	auto a = bench_of("data/puzzles/one_cup_short.json");
	auto b = bench_of("data/puzzles/acid_or_water.json");
	CHECK(words_of(*a) != words_of(*b)); // the comparison fires on different words
}
