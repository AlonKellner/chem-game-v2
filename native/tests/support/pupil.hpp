#pragma once
// A pupil (GAME_SPEC §13.2): a tutorial played through the screen with the pointer and nothing but its own
// gestures, instantly or as a person plays; shared by the tutorial's tests and the experiments' (Stage 41). Since
// Stage 199 the game's own (lab/verify.hpp, what `chem_tool verify` plays): this is its doctest face, each failure a
// test's.
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/play.hpp"
#include "lab/tutorial.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include <algorithm>
#include <cmath>
#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace pupil {

using lab::ItemView;
using lab::LabView;
using lab::TutorialView;

inline std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

// (Stage 1615) the puzzles' catalogue as it was before puzzle 2a, "Carry it safely", became the game's first: the tests of puzzles
// 1 onward read their list from its first row; 2a, its section and its place in the list are held by test_puzzle_2a.cpp
inline std::string puzzles_from_one() {
	nlohmann::json catalogue = nlohmann::json::parse(read("data/puzzles.json"));
	auto &sections = catalogue.at("sections");
	sections.erase(std::remove_if(sections.begin(), sections.end(), [](const nlohmann::json &x) { return x.at("id") == "safety"; }), sections.end());
	auto &experiments = catalogue.at("experiments");
	experiments.erase(std::remove_if(experiments.begin(), experiments.end(), [](const nlohmann::json &x) { return x.at("section") == "safety"; }), experiments.end());
	return catalogue.dump();
}

struct Pupil : lab::Pupil {
	explicit Pupil(const std::string &bench = "data/benches/lab.json", const std::string &tutorial = "data/tutorials/demo.json", bool strict = true) {
		std::string why;
		std::unique_ptr<lab::Pupil> made = lab::Pupil::open(read(bench), read(tutorial), strict, why);
		REQUIRE_MESSAGE(made != nullptr, why);
		ui = std::move(made->ui);
	}

	void at(const std::string &what, float &x, float &y) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::at(what, x, y, why), why);
	}
	void click(const std::string &what) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::click(what, why), why);
	}
	void drag(const std::string &what, const std::string &to) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::drag(what, to, why), why);
	}
	void resume() {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::resume(why), why);
	}
	void play(const lab::TutorialGesture &g) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::play(g, why), why);
	}
	void person(const lab::TutorialGesture &g) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::person(g, why), why);
	}
	ItemView item(const std::string &id) {
		const std::optional<ItemView> v = lab::Pupil::item(id);
		if (!v) {
			FAIL("no item " << id);
			return ItemView{};
		}
		return *v;
	}
	double grams(const std::string &id, const std::string &species) {
		return lab::grams(item(id), species); // (Stage 63: a retired salt as its ions make it)
	}
	double mol(const std::string &id, const std::string &species) {
		return lab::mol_of(item(id).contents, species); // (Stage 138; a retired salt as its ions make it)
	}
	// frames of `frame` s (1/60: a screen's) until `done`, at most `seconds` of the lab's time
	template <typename Done>
	void watch(Done done, double seconds, double frame = 1.0 / 60.0) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::watch(done, seconds, frame, why), why);
	}
	void target(const std::string &what, float &x, float &y) {
		std::string why;
		REQUIRE_MESSAGE(lab::Pupil::target(what, x, y, why), why);
	}
};

// The whole run, each step's gestures played at once and then the lab waited on (at most `wait_s` of the lab's time
// a step); returns the gestures played. Strict or free, as the screen is (lab::follow_through).
inline int follow_through(Pupil &p, double wait_s) {
	std::string why;
	int played = 0;
	if (!lab::follow_through(p, wait_s, why, &played)) {
		FAIL(why);
	}
	return played;
}

// The whole run as a person plays it (lab::play_as_person).
inline void play_as_person(Pupil &p, double wait_s) {
	std::string why;
	if (!lab::play_as_person(p, wait_s, why)) {
		FAIL(why);
	}
}

} // namespace pupil
