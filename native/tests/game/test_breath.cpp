// What the air does to the person at the bench (GAME_SPEC §13.24, Stage 1220,
// docs/TDD_1220_WHAT_IS_BREATHED.md): the two bars, from the room's own air.
#include "lab/breath.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <memory>
#include <string>

namespace {

// a bench of one open beaker of ammonia solution over a burner, and the room's thousand moles of air
std::string boiling(double ammonia_mol, bool burner = true) {
	return R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "pot", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 100}, "ammonia_aq": {"mol": )" +
			std::to_string(ammonia_mol) + R"(}}})" + (burner ? R"(,
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25})" : "") +
			"]}";
}

std::unique_ptr<lab::Lab> open(const std::string &bench) {
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(60 * seconds), why), why);
}

// the room's ammonia now, ppm by volume
double ammonia_ppm(const lab::Lab &l) {
	const lab::LabView &v = l.view();
	double whole = 0.0, there = 0.0;
	for (const auto &[id, mol] : v.air_mol) {
		whole += mol;
		if (id == "ammonia") {
			there = mol;
		}
	}
	return whole > 0.0 ? 1e6 * there / whole : 0.0;
}

bool said(const lab::Lab &l, const std::string &part) {
	for (const lab::Notice &n : l.view().notices) {
		if (n.says.find(part) != std::string::npos) {
			return true;
		}
	}
	return false;
}

} // namespace

TEST_CASE("breath: a bench of clean air leaves the person's two bars full, and says nothing of them (Stage 1220)") {
	auto l = open(boiling(0.0, false));
	CHECK(l->view().lungs == doctest::Approx(1.0));
	CHECK(l->view().room_air == doctest::Approx(1.0));
	run(*l, 120.0);
	CHECK(l->view().lungs == doctest::Approx(1.0));
	CHECK(l->view().room_air == doctest::Approx(1.0));
	CHECK(!l->view().unsafe);
	CHECK(!said(*l, "lungs"));
	CHECK(!said(*l, "room's air"));
	CHECK(l->view().conserved);
}

// (Stage 1280, from Critic's triage of the approvals by way of the inbox) THE WARNING'S WORDS MUST FIT A ROOM WHERE
// NOTHING BOILS. The room-air warning advised "Keep what you boil out of it", but the case that raises it oftenest is
// ammine's, where nothing boils at all: a bottle of ammonia solution stands open and evaporates. The words now name
// what is actually giving the gas off. The room here is SEALED (`air_changes_per_h` 0), because vented at the lab's
// own rate this bench no longer reaches the bar -- which is this stage's other half.
TEST_CASE("breath: the room-air warning says what gives the gas off, in a room where nothing boils (Stage 1280)") {
	auto l = open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000, "air_changes_per_h": 0}, "items": [
		{"id": "bottle", "at": [8, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80,
			"contents": {"water": {"g": 100}, "ammonia_aq": {"mol": 1.0}}}
	]})");
	bool warned = false;
	for (int minute = 1; minute <= 90 && !warned; ++minute) {
		run(*l, 60.0);
		warned = said(*l, "The room's air is down to") || said(*l, "The room's air is gone");
	}
	REQUIRE_MESSAGE(warned, "a sealed room over an open bottle of ammonia reaches the bar");
	for (const lab::Notice &n : l->view().notices) {
		if (n.says.find("The room's air") != std::string::npos) {
			MESSAGE("the warning says: " << n.says);
			CHECK_MESSAGE(n.says.find("boil") == std::string::npos, "nothing boils here, so the warning must not say boil");
			CHECK(n.says.find("giving it off") != std::string::npos);
		}
	}
	// (nothing was heated: the bottle stands at the room's own temperature throughout, which is what "no boil" means)
	for (const lab::ItemView &it : l->view().items) {
		if (it.id == "bottle") {
			CHECK(it.celsius < 25.0);
		}
	}
}

TEST_CASE("breath: ammonia boiled in the open empties the room's air bar within a gram of it, and the lungs' with it; the warnings are said once each (Stage 1220)") {
	auto l = open(boiling(1.0));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	// the room's long-term limit for ammonia is 25 ppm: of a thousand moles of air, 0.025 mol, some 0.43 g
	const double rel = lab::breath::of("ammonia")->rel_ppm;
	double at_half = -1.0, at_none = -1.0;
	for (int minute = 1; minute <= 20 && at_none < 0.0; ++minute) {
		run(*l, 60.0);
		if (at_half < 0.0 && l->view().room_air <= 0.5) {
			at_half = static_cast<double>(minute);
		}
		if (l->view().room_air <= 0.0) {
			at_none = static_cast<double>(minute);
		}
	}
	MESSAGE("the room's ammonia " << ammonia_ppm(*l) << " ppm (its limit " << rel << "); its bar half at " << at_half << " min, empty at " << at_none
				      << " min; the lungs " << l->view().lungs);
	REQUIRE(at_none > 0.0);
	CHECK(ammonia_ppm(*l) >= rel);
	CHECK(l->view().room_air == doctest::Approx(0.0));
	// over the short-term limit too (35 ppm): the lungs fall with it
	CHECK(l->view().lungs < 1.0);
	CHECK(l->view().unsafe);
	CHECK(said(*l, "The room's air is down to"));
	CHECK(said(*l, "The room's air is gone"));
	CHECK(l->view().conserved);
	// said once as each share is passed, not every step
	int empties = 0;
	for (const lab::Notice &n : l->view().notices) {
		empties += n.says.find("The room's air is gone") != std::string::npos ? 1 : 0;
	}
	CHECK(empties == 1);
}

TEST_CASE("breath: with its knob off nobody at the bench breathes: the same boil leaves both bars full (Stage 1220)") {
	auto l = open(boiling(1.0));
	ok(*l, R"({"do": "knob", "id": "safety.air", "on": false})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	run(*l, 600.0);
	MESSAGE("the room's ammonia " << ammonia_ppm(*l) << " ppm with the knob off");
	CHECK(ammonia_ppm(*l) > 0.0);
	CHECK(l->view().lungs == doctest::Approx(1.0));
	CHECK(l->view().room_air == doctest::Approx(1.0));
	CHECK(!l->view().unsafe);
	CHECK(!said(*l, "The room's air"));
}

TEST_CASE("breath: the lungs' bar is what was breathed, and a bench saved part way through opens with it (Stage 1220)") {
	auto l = open(boiling(1.0));
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 0.5})");
	for (int minute = 0; minute < 20 && l->view().lungs > 0.7; ++minute) {
		run(*l, 60.0);
	}
	const double lungs = l->view().lungs;
	MESSAGE("the lungs at " << lungs << ", the room's air at " << l->view().room_air);
	REQUIRE(lungs < 1.0);
	std::string why;
	const std::string saved = l->save();
	REQUIRE(!saved.empty());
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->view().lungs == doctest::Approx(lungs));
	// and the room's own is the air's, worked out again from what it holds
	CHECK(again->view().room_air == doctest::Approx(l->view().room_air));
}
