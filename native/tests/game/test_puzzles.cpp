// The puzzles (GAME_SPEC §13.7 Puzzles; puzzle system 1, Stage 1174): their own catalogue, in sections, each puzzle's
// kind, hints and walk-through; each puzzle solved on its bench by the walkthrough's steps, its goals on bench vessels.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <optional>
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

nlohmann::json pour(const char *from, const char *to, double ml = 0.0) {
	nlohmann::json c{ { "do", "pour" }, { "from", from }, { "to", to } };
	if (ml > 0.0) {
		c["ml"] = ml;
	} else {
		c["all"] = true;
	}
	return c;
}

// every goal met; where one is not, each vessel's contents told (what to change in the bench's bounds)
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	const bool met = !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
	if (!met) {
		for (const lab::ItemView &it : l.view().items) {
			std::string said;
			for (const lab::SubstanceView &c : it.contents) {
				if (!c.wall) {
					said += " " + c.species + " " + std::to_string(c.g) + " g (" + std::to_string(c.mol) + " mol)";
				}
			}
			const std::string line = it.id + ":" + said;
			MESSAGE(line.c_str());
		}
		for (const lab::Goal &x : g) {
			const std::string said = x.id + (x.met ? " met" : " not met");
			MESSAGE(said.c_str());
		}
	}
	return met;
}

std::optional<std::string> data_file(const std::string &path) {
	return pupil::read("data/" + path);
}

} // namespace

TEST_CASE("puzzles: the game's catalogue opens: every puzzle of a kind in one of its sections, its hints and walk-through read; one without is refused (Stage 1174)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/puzzles/pour_apart.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const std::string text = pupil::read("data/puzzles.json");
	REQUIRE_MESSAGE(ui->puzzles(text, why, data_file), why);
	REQUIRE_FALSE(ui->sections().empty());
	const std::vector<lab::PuzzleView> list = ui->puzzle_list();
	REQUIRE(list.size() >= 2);
	CHECK(list[0].id == "pour_apart");
	CHECK(list[0].kind == "I");
	CHECK(list[1].kind == "R");
	for (const lab::PuzzleView &p : list) {
		CHECK(std::any_of(ui->sections().begin(), ui->sections().end(), [&](const lab::SectionView &s) { return s.id == p.section; }));
		CHECK_FALSE(p.solved);
	}
	REQUIRE(ui->set_progress(R"({"format": "chem-progress/1", "done": ["pour_apart"]})", why));
	CHECK(ui->puzzle_list()[0].solved);
	const std::vector<lab::PuzzleView> solved = ui->puzzle_list();
	// a puzzle with no kind, a section the catalogue lacks, a kind not of the four, or no sections: refused whole
	for (const char *bad : { "no kind", "no section", "a kind", "no sections" }) {
		nlohmann::json doc = nlohmann::json::parse(text);
		const std::string b = bad;
		if (b == "no kind") {
			doc["experiments"][0].erase("kind");
		} else if (b == "no section") {
			doc["experiments"][0]["section"] = "nowhere";
		} else if (b == "a kind") {
			doc["experiments"][0]["kind"] = "X";
		} else {
			doc.erase("sections");
		}
		CHECK_FALSE_MESSAGE(ui->puzzles(doc.dump(), why, data_file), bad);
		CHECK(why.find("puzzles") != std::string::npos);
	}
	CHECK(ui->puzzle_list() == solved); // a refused catalogue changes nothing
}

TEST_CASE("puzzles: 1, three liquids, three cups: the acid all at once, the oil poured off the water to the line, the water after (Stage 1174)") {
	auto l = bench_of("data/puzzles/pour_apart.json");
	CHECK_FALSE(all_met(*l));
	must(*l, pour("acid", "cup_a"));
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("layers", "cup_c", 28.0)); // the oil lies on top: it reaches the lip first
	must(*l, pour("layers", "cup_b"));
	must(*l, { { "do", "wait" }, { "seconds", 5 } });
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 2, one cup short: the oil waits on the acid and then on the water; water and acid never touch (Stage 1174)") {
	auto l = bench_of("data/puzzles/one_cup_short.json");
	must(*l, pour("cup_b", "cup_c")); // the oil onto the acid: it floats
	must(*l, pour("cup_a", "cup_b")); // the water into B
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("cup_c", "cup_b", 38.0)); // the oil off the acid, onto the water
	must(*l, { { "do", "wait" }, { "seconds", 60 } });
	must(*l, pour("cup_c", "cup_a")); // the acid into A
	must(*l, pour("cup_b", "cup_c", 37.0)); // the oil off the water, into C
	must(*l, { { "do", "wait" }, { "seconds", 5 } });
	CHECK(all_met(*l));
	// the tempting wrong idea: the acid straight into A, onto the water: never parted again
	auto wrong = bench_of("data/puzzles/one_cup_short.json");
	must(*wrong, pour("cup_c", "cup_a"));
	must(*wrong, { { "do", "wait" }, { "seconds", 5 } });
	CHECK_FALSE(wrong->view().goals[0].met);
}
