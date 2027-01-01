// A vessel in the hand is a place of its own (GAME_SPEC §13.24; Stage 1803, rows heldnested and heldoff). The user,
// 2026-12-31T19:22:24Z: "When picking up a vessel which was placed in another vessel, it should be treated as if it's
// just in the hand. So pouring should be possible, as well as rigging it into something else before placing it on the
// grid first. The only situation where it should go back is if the player lets go without placing it anywhere valid."
// And 2026-12-29T18:42:50Z: a vessel in the hand is cut off from the burner and from all it was rigged to.
//
// These cases are written BEFORE the mend, and each says what the lab does today, so a reader can see what changed.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace {

using json = nlohmann::json;

// puzzle 22, "Cooling for a change": the cup, the ice bath, the funnel and the flask, without its goals
std::string cold_back() {
	json b = json::parse(pupil::read("data/puzzles/cold_back.json"));
	b.erase("goals");
	return b.dump();
}

std::unique_ptr<lab::Lab> bench(const std::string &text) {
	std::string why;
	std::unique_ptr<lab::Lab> lab = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	return lab;
}

void command(lab::Lab &lab, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(lab.command(c, why), c << ": " << why);
}

const lab::ItemView *thing(const lab::LabView &v, const std::string &id) {
	for (const lab::ItemView &i : v.items) {
		if (i.id == id) {
			return &i;
		}
	}
	return nullptr;
}

// every species of every vessel, in 1e-12 mol: what a lift and a return must not move by a single unit. The view gives
// moles as float64, so they are taken to the kernel's own integer of 1e-12 mol and compared as integers.
std::map<std::string, long long> all_matter(const lab::Lab &lab) {
	std::map<std::string, long long> by;
	for (const lab::ItemView &i : lab.view().items) {
		for (const lab::SubstanceView &a : i.contents) {
			by[a.species] += static_cast<long long>(std::llround(a.mol * 1e12));
		}
	}
	return by;
}

} // namespace

TEST_CASE("in hand: puzzle 22's cup is lifted out of the ice bath and poured into the funnel, by the hand's own presses (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	REQUIRE(thing(lab->view(), "cup")->stands_in == "bath");

	// TODAY: "not_lifted_from_bench" -- a vessel standing in another is not a thing on the bench a hand lifts. The
	// user's wish is that it IS, and that the bath lets go of it.
	std::string why;
	const bool lifted = lab->command(R"({"do": "lift", "item": "cup"})", why);
	CHECK_MESSAGE(lifted, "the cup standing in the bath could not be lifted: " << why);
	if (!lifted) {
		return; // (the rest says nothing until it can be)
	}
	const lab::ItemView *cup = thing(lab->view(), "cup");
	CHECK_MESSAGE(cup->in_hand, "the cup was lifted and is not in the hand");
	CHECK_MESSAGE(cup->stands_in.empty(), "the cup is in the hand and still stands in \"" << cup->stands_in << "\"");

	// and it pours, where a standing vessel may not ("take_out_first")
	const double was_ml = cup->liquid_ml;
	REQUIRE(was_ml > 1.0);
	std::string pour_why;
	const bool poured = lab->command(R"({"do": "pour", "from": "cup", "to": "funnel", "ml": 5})", pour_why);
	CHECK_MESSAGE(poured, "the cup in the hand would not pour into the funnel: " << pour_why);
	if (poured) {
		std::string ran;
		REQUIRE_MESSAGE(lab->advance(120, ran), ran); // two seconds of pouring
		MESSAGE("the cup: " << was_ml << " mL before the pour, " << thing(lab->view(), "cup")->liquid_ml << " mL after");
		CHECK(thing(lab->view(), "cup")->liquid_ml < was_ml);
	}
}

TEST_CASE("in hand: a lift and a return move no matter at all, to the integer (Stage 1803)") {
	std::unique_ptr<lab::Lab> lab = bench(cold_back());
	command(*lab, R"({"do": "stand", "item": "cup", "in": "bath"})");
	const std::map<std::string, long long> before = all_matter(*lab);
	std::string why;
	if (!lab->command(R"({"do": "lift", "item": "cup"})", why)) {
		MESSAGE("the cup could not be lifted from the bath yet: " << why);
		return;
	}
	REQUIRE(lab->command(R"({"do": "set_down", "item": "cup"})", why));
	const std::map<std::string, long long> after = all_matter(*lab);
	CHECK_MESSAGE(before == after, "a lift and a return moved matter");
	// and it is back where it was, as it was
	CHECK(thing(lab->view(), "cup")->stands_in == "bath");
}
