// The shadow lab (GAME_SPEC §13.20, §18 D32, Stage 300; docs/TDD_300_SHADOW_LAB.md): a pair of labs, the real one and
// its ideal one (a preset's knobs off), one input and one clock; saved, copied, digested and journalled as one.
#include "lab/a11y.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/shadow.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdio>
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
	ok(*l, R"({"do": "knob", "id": "kinetics.nucleation", "on": false, "lab": "ideal"})");
	CHECK(l->ideal()->view().knobs.count("kinetics.nucleation") == 1);
	CHECK(l->view().knobs.count("kinetics.nucleation") == 0);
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

namespace {

// a screen on a bench, with no tutorial
lab::Pupil screen_on(const std::string &text) {
	lab::Pupil p;
	std::string why;
	p.ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(p.ui != nullptr, why);
	p.frames(2);
	return p;
}

// the readout's temperature of a vessel, as the screen draws it ("79.9 C"), found among what it drew
bool reads(lab::Pupil &p, double celsius) {
	char t[32];
	std::snprintf(t, sizeof t, "%.1f", celsius);
	return p.drawn(t);
}

} // namespace

TEST_CASE("shadow: on a pair's screen the room's corner shows real | ideal; the one pressed is the one drawn, the other running on in step; the screen's work holds the choice (Stage 300)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	float x = 0.0f, y = 0.0f;
	CHECK(p.ui->locate("shadow:real", x, y));
	CHECK(p.ui->locate("shadow:ideal", x, y));
	ok(p.ui->lab(), R"({"do": "wait", "seconds": 300})");
	p.frames(30);
	const lab::Lab &l = p.ui->lab();
	REQUIRE(l.ideal() != nullptr);
	CHECK(l.ideal()->ticks() == l.ticks());
	std::string why;
	REQUIRE_MESSAGE(p.click("item:hot", why), why);
	p.frames(2);
	const double real = item(l, "hot").celsius, ideal = item(*l.ideal(), "hot").celsius;
	MESSAGE("the real beaker at " << real << " C, the ideal one at " << ideal << " C");
	CHECK(reads(p, real));
	CHECK_FALSE(reads(p, ideal));
	REQUIRE_MESSAGE(p.click("shadow:ideal", why), why);
	p.frames(2);
	CHECK(p.drawn("ideal: no losses"));
	CHECK(reads(p, item(*l.ideal(), "hot").celsius));
	CHECK(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	// the pair runs on as one, the ideal lab drawn
	p.frames(60);
	CHECK(l.ideal()->ticks() == l.ticks());
	// a resume point opens on the ideal lab drawn
	auto again = lab::Ui::open(p.ui->resume_point(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(json::parse(again->screen_work()).value("ideal_shown", false));
	REQUIRE_MESSAGE(p.click("shadow:real", why), why);
	p.frames(2);
	CHECK_FALSE(p.drawn("ideal: no losses"));
	CHECK(reads(p, item(l, "hot").celsius));
	CHECK_FALSE(json::parse(p.ui->screen_work()).contains("ideal_shown"));
}

TEST_CASE("shadow: the settings' presets make the pair (\"ideal\") and end it; a reset keeps it; a knob set while the ideal lab is drawn is its alone (Stage 300)") {
	lab::Pupil p = screen_on(bench());
	float x = 0.0f, y = 0.0f;
	CHECK_FALSE(p.ui->locate("shadow:ideal", x, y));
	std::string why;
	REQUIRE_MESSAGE(p.ui->experiments(R"({"format":"chem-experiments/1","experiments":[{"id":"tubes","title":"Glass tubing","summary":"optics","scene":"tubes"}]})", why,
				[](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }),
			why);
	REQUIRE_MESSAGE(p.click("menu:experiments", why), why);
	p.frames(5);
	REQUIRE_MESSAGE(p.click("menu:settings", why), why);
	p.frames(5);
	REQUIRE_MESSAGE(p.click("settings:knobs:presets", why), why);
	p.frames(2);
	REQUIRE_MESSAGE(p.click("settings:ideal:no_losses", why), why);
	p.frames(2);
	REQUIRE(p.ui->lab().ideal() != nullptr);
	CHECK(p.ui->lab().ideal()->view().knobs.count("loss.room") == 1);
	CHECK(p.ui->lab().view().knobs.empty());
	CHECK(p.drawn("ideal: on"));
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	REQUIRE_MESSAGE(p.click("shadow:ideal", why), why);
	p.frames(2);
	// a knob from the settings, the ideal lab drawn: its alone
	REQUIRE_MESSAGE(p.click("menu:experiments", why), why);
	p.frames(5);
	REQUIRE_MESSAGE(p.click("menu:settings", why), why);
	p.frames(5);
	CHECK(p.drawn("the ideal lab's knobs"));
	REQUIRE_MESSAGE(p.click("settings:knobs:kinetics", why), why);
	p.frames(2);
	REQUIRE_MESSAGE(p.click("settings:knob:kinetics.nucleation", why), why);
	p.frames(2);
	CHECK(p.ui->lab().ideal()->view().knobs.count("kinetics.nucleation") == 1);
	CHECK(p.ui->lab().view().knobs.count("kinetics.nucleation") == 0);
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	// a reset: the pair again, from the bench
	REQUIRE_MESSAGE(p.click("reset", why), why);
	p.frames(2);
	REQUIRE(p.ui->lab().ideal() != nullptr);
	CHECK(p.ui->lab().ideal()->ticks() == p.ui->lab().ticks());
	CHECK(p.ui->lab().ticks() < 10'000'000); // (the bench again: a few frames' time)
	CHECK(p.ui->lab().ideal()->view().knobs.count("loss.room") == 1);
	// pressed again, the pair's own preset ends it
	REQUIRE_MESSAGE(p.click("menu:experiments", why), why);
	p.frames(5);
	REQUIRE_MESSAGE(p.click("menu:settings", why), why);
	p.frames(5);
	REQUIRE_MESSAGE(p.click("settings:knobs:presets", why), why);
	p.frames(2);
	REQUIRE_MESSAGE(p.click("settings:ideal:no_losses", why), why);
	p.frames(2);
	CHECK(p.ui->lab().ideal() == nullptr);
	p.ui->key(lab::Ui::KeyEscape);
	p.frames(3);
	CHECK_FALSE(p.ui->locate("shadow:ideal", x, y));
}

TEST_CASE("shadow: where one lab refuses a gesture's command, it is said on that lab's screen alone, the gesture going on as the lab drawn took it (Stage 300)") {
	lab::Pupil p = screen_on(bench());
	lab::Lab &l = p.ui->lab();
	ok(l, R"({"do": "shadow", "knobs": {"safety.burst": false}})");
	ok(l, R"({"do": "cap", "item": "bottle", "to": 0})");
	ok(l, R"({"do": "heat", "burner": "burner", "vessel": "bottle"})");
	ok(l, R"({"do": "valve", "burner": "burner", "to": 1})");
	for (int s = 0; s < 120 && !item(l, "bottle").burst; ++s) {
		ok(l, R"({"do": "wait", "seconds": 15})");
	}
	REQUIRE(item(l, "bottle").burst);
	ok(l, R"({"do": "valve", "burner": "burner", "to": 0})");
	std::string no;
	CHECK_FALSE(l.command(R"({"do": "unheat", "burner": "burner"})", no)); // (the real lab's burst bottle let it go; the ideal lab's takes it)
	CHECK_FALSE(l.ideal_refusal());
	p.frames(2);
	std::string why;
	REQUIRE_MESSAGE(p.click("shadow:ideal", why), why);
	p.frames(2);
	// the ideal lab's bottle, whole, dragged along the bench: the real lab's, burst, is not on it
	REQUIRE_MESSAGE(p.drag("item:bottle", "square:20,6", why), why);
	p.frames(2);
	MESSAGE("the ideal lab's screen says \"" << p.ui->message() << "\"");
	CHECK(item(*l.ideal(), "bottle").col != 16);
	CHECK(p.ui->message().empty());
	REQUIRE_MESSAGE(p.click("shadow:real", why), why);
	p.frames(2);
	MESSAGE("the real lab's screen says \"" << p.ui->message() << "\"");
	CHECK_FALSE(p.ui->message().empty());
	CHECK(l.ideal()->ticks() == l.ticks());
}

TEST_CASE("shadow: a pair's toggle is the keyboard's as any button's: its two in the element tree, each found where it is, pressed by Enter (D28, D30) (Stage 300)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	int found = 0;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (e.name == "shadow:real" || e.name == "shadow:ideal") {
			++found;
			CHECK(e.label == (e.name == "shadow:real" ? "real" : "ideal"));
		}
	}
	CHECK(found == 2);
	p.ui->focus("shadow:ideal");
	CHECK(p.ui->focused() == "shadow:ideal");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	p.ui->focus("shadow:real");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK_FALSE(json::parse(p.ui->screen_work()).value("ideal_shown", false));
}
