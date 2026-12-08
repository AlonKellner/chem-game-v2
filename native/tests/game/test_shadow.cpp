// The shadow lab (GAME_SPEC §13.20, §18 D32, Stage 300; docs/TDD_300_SHADOW_LAB.md): a pair of labs, the real one and
// its ideal one (a preset's knobs off), one input and one clock; saved, copied, digested and journalled as one.
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/shadow.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

// a hot beaker of water, a beaker at the room's, a bottle of water and a burner (test_knobs.cpp's)
std::string bench(const std::string &bench_extra = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},)" + bench_extra + R"(
		"items": [
			{"id": "hot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [4, 7], "celsius": 80,
				"contents": {"water": {"g": 100}}},
			{"id": "cold", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7],
				"contents": {"water": {"g": 100}}},
			{"id": "bottle", "kind": "vessel", "volume_ml": 500, "wall": "glass", "glassware": "bottle", "wall_g": 250, "at": [16, 6],
				"contents": {"water": {"g": 200}}},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

// a frame's run, as the screen asks it: whole steps, no longer than 1/60 s, stopped by a ring
void frames(lab::Lab &l, int n) {
	lab::Lab::RunOptions o;
	o.stop_on_ring = true;
	o.longest = 1'000'000;
	o.whole = true;
	for (int k = 0; k < n; ++k) {
		std::string why;
		REQUIRE_MESSAGE(l.run(1'000'000, why, o), why);
		REQUIRE(l.ideal() != nullptr);
		REQUIRE(l.ideal()->ticks() == l.ticks());
	}
}

} // namespace

TEST_CASE("shadow: D32 holds a pair to one clock and one input: its self-test fires on an ideal lab that ran alone, and on one given a command alone (Stage 300)") {
	CHECK(lab::check_D32({ 600, 600, 4, 4, false }).empty());
	CHECK_FALSE(lab::check_D32({ 600, 601, 4, 4, false }).empty()); // the ideal lab ran a tick alone
	CHECK_FALSE(lab::check_D32({ 600, 600, 4, 5, false }).empty()); // the ideal lab was given a command alone
	CHECK_FALSE(lab::check_D32({ 600, 600, 5, 4, false }).empty()); // one given it never reached it
	CHECK(lab::check_D32({ 600, 601, 4, 5, true }).empty()); // a lab that failed: held to nothing
}

TEST_CASE("shadow: `shadow` makes a pair of the lab as it stands; the ideal lab under no_losses keeps its beaker hot while the real one's cools, on one clock, frame by frame and through waits (Stage 300)") {
	auto l = open(bench());
	CHECK(l->ideal() == nullptr);
	ok(*l, R"({"do": "wait", "seconds": 5})");
	ok(*l, R"({"do": "shadow", "preset": "no_losses"})");
	REQUIRE(l->ideal() != nullptr);
	CHECK(l->ideal()->ticks() == l->ticks());
	CHECK(l->ideal()->ideal() == nullptr);
	CHECK(item(*l->ideal(), "hot").celsius == item(*l, "hot").celsius); // the lab as it stood
	frames(*l, 30);
	ok(*l, R"({"do": "wait", "seconds": 600})");
	CHECK(l->ideal()->ticks() == l->ticks());
	const double real = item(*l, "hot").celsius, ideal = item(*l->ideal(), "hot").celsius;
	MESSAGE("after ten minutes, the real beaker at " << real << " C, the ideal one at " << ideal << " C");
	CHECK(real < 70.0);
	CHECK(ideal > 78.0);
	CHECK_FALSE(l->failed());
	CHECK_FALSE(l->ideal()->failed());
}

TEST_CASE("shadow: every command goes to both labs (a copy taken, a vessel moved); `wait_until` is the real lab's, the ideal lab following its clock; knobs addressed to one lab are its alone (Stage 300)") {
	auto l = open(bench());
	ok(*l, R"({"do": "shadow", "preset": "no_losses"})");
	ok(*l, R"({"do": "move", "items": ["cold"], "by": [2, 0]})");
	CHECK(item(*l->ideal(), "cold").col == item(*l, "cold").col);
	ok(*l, R"({"do": "wait_until", "item": "hot", "below_c": 75})");
	CHECK(l->ideal()->ticks() == l->ticks());
	CHECK(item(*l, "hot").celsius < 75.01);
	CHECK(item(*l->ideal(), "hot").celsius > 79.0);
	// a knob addressed: the ideal lab's alone, or the real lab's alone
	ok(*l, R"({"do": "knob", "id": "stir.heat", "on": false, "lab": "ideal"})");
	CHECK(l->ideal()->view().knobs.count("stir.heat") == 1);
	CHECK(l->view().knobs.count("stir.heat") == 0);
	ok(*l, R"({"do": "knob", "id": "loss.room", "on": false, "lab": "real"})");
	CHECK(l->view().knobs.count("loss.room") == 1);
	// addressed to an ideal lab where there is none: refused
	auto alone = open(bench());
	std::string why;
	CHECK_FALSE(alone->command(R"({"do": "knob", "id": "loss.room", "on": false, "lab": "ideal"})", why));
	REQUIRE(alone->refusal());
	CHECK(alone->refusal()->id == "no_ideal_lab");
	CHECK(alone->command(R"({"do": "knob", "id": "loss.room", "on": false, "lab": "real"})", why));
}

TEST_CASE("shadow: a preset or a knob unknown is refused; `shadow` again makes the ideal lab again from here; off ends the pair, the lab saved and digested as one never paired (Stage 300)") {
	auto l = open(bench());
	std::string why;
	CHECK_FALSE(l->command(R"({"do": "shadow", "preset": "no_such"})", why));
	CHECK(l->refusal()->id == "no_such_preset");
	CHECK_FALSE(l->command(R"({"do": "shadow", "knobs": {"no.such": false}})", why));
	CHECK(l->refusal()->id == "shadow_knobs");
	CHECK(l->ideal() == nullptr);
	auto alone = open(bench());
	for (lab::Lab *x : { l.get(), alone.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 30})");
	}
	ok(*l, R"({"do": "shadow", "knobs": {"loss.room": false}})");
	CHECK(l->ideal()->view().knobs.count("loss.room") == 1);
	CHECK(l->digest() != alone->digest()); // a pair's digest reads its ideal lab's
	for (lab::Lab *x : { l.get(), alone.get() }) {
		ok(*x, R"({"do": "wait", "seconds": 60})");
	}
	ok(*l, R"({"do": "shadow", "preset": "isothermal"})"); // the ideal lab from here: the real lab as it stands
	CHECK(item(*l->ideal(), "hot").celsius == item(*l, "hot").celsius);
	CHECK(l->ideal()->view().knobs.count("loss.room") == 0);
	ok(*l, R"({"do": "shadow", "off": true})");
	CHECK(l->ideal() == nullptr);
	CHECK(l->digest() == alone->digest());
	const json a = json::parse(l->save()), b = json::parse(alone->save());
	CHECK_MESSAGE(a == b, json::diff(a, b).dump());
}

TEST_CASE("shadow: a pair saved and loaded, or copied, goes on as the pair it was, digest for digest (D2); a bench's `shadow` begins as one (Stage 300)") {
	auto l = open(bench(R"("shadow": {"preset": "no_losses"},)"));
	REQUIRE(l->ideal() != nullptr);
	CHECK(l->ideal()->view().knobs.count("loss.room") == 1);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "cold"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	frames(*l, 20);
	std::string why;
	auto loaded = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(loaded != nullptr, why);
	auto copied = l->copy();
	CHECK(loaded->digest() == l->digest());
	CHECK(copied->digest() == l->digest());
	REQUIRE(loaded->ideal() != nullptr);
	CHECK(loaded->ideal()->digest() == l->ideal()->digest());
	for (lab::Lab *x : { l.get(), loaded.get(), copied.get() }) {
		frames(*x, 20);
		ok(*x, R"({"do": "wait", "seconds": 120})");
		ok(*x, R"({"do": "stir", "vessel": "hot", "on": true})");
		frames(*x, 10);
	}
	CHECK(loaded->digest() == l->digest());
	CHECK(copied->digest() == l->digest());
	CHECK(item(*l->ideal(), "cold").celsius > item(*l, "cold").celsius); // no losses: warmer by the same flame
}

TEST_CASE("shadow: where only one lab refuses a command, the other takes it, and the pair says which refused (a bottle burst in the real lab, held in the ideal one) (Stage 300)") {
	auto l = open(bench());
	ok(*l, R"({"do": "shadow", "knobs": {"safety.burst": false}})");
	ok(*l, R"({"do": "cap", "item": "bottle", "to": 0})");
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "bottle"})");
	ok(*l, R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int s = 0; s < 120 && !item(*l, "bottle").burst; ++s) {
		ok(*l, R"({"do": "wait", "seconds": 15})");
	}
	REQUIRE(item(*l, "bottle").burst);
	CHECK_FALSE(item(*l->ideal(), "bottle").burst);
	// the burner taken from under the bottle: in the real lab, the burst bottle let it go; in the ideal one, it is there
	std::string why;
	const bool real = l->command(R"({"do": "unheat", "burner": "burner"})", why);
	MESSAGE("the real lab: " << (real ? "took it" : why) << "; the ideal lab: " << (l->ideal_refusal() ? l->ideal_refusal()->id : "took it"));
	CHECK_FALSE(real);
	CHECK_FALSE(l->ideal_refusal());
	CHECK(l->ideal()->ticks() == l->ticks());
}

TEST_CASE("shadow: a journal of a pair replays to its marks: the pair made, commands, frames and a wait, each digest the pair's (D5) (Stage 300)") {
	auto l = open(bench());
	lab::Journal journal("test", *l);
	journal.opened(*l, "open");
	l->set_journal(&journal);
	ok(*l, R"({"do": "shadow", "preset": "no_losses"})");
	frames(*l, 10);
	ok(*l, R"({"do": "stir", "vessel": "hot", "on": true})");
	ok(*l, R"({"do": "wait", "seconds": 30})");
	frames(*l, 10);
	journal.mark(*l);
	const std::string digest = l->digest();
	std::string why;
	auto r = lab::Replay::open(journal.take(), why);
	REQUIRE_MESSAGE(r != nullptr, why);
	r->set_checking(true);
	CHECK_MESSAGE(r->verify(), r->difference());
	REQUIRE(r->lab() != nullptr);
	CHECK(r->lab()->digest() == digest);
	REQUIRE(r->lab()->ideal() != nullptr);
}
