// The shadow lab (GAME_SPEC §13.20, §18 D32, Stage 300; docs/TDD_300_SHADOW_LAB.md): a pair of labs, the real one and
// its ideal one (a preset's knobs off), one input and one clock; saved, copied, digested and journalled as one.
// (Stage 301) And side by side: the two at once, each half a face of one screen.
#include "lab/a11y.hpp"
#include "lab/journal.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/optics_scene.hpp"
#include "lab/screen_replay.hpp"
#include "lab/shadow.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "pupil.hpp"
#include "reach.hpp"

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

// the readout's temperature of a vessel, as the screen draws it ("79.94 C": ui_readout.cpp), found among what it drew
// (Stage 441: to its two decimals; at one, "70.1" is not in "70.06 C")
bool reads(lab::Pupil &p, double celsius) {
	char t[32];
	std::snprintf(t, sizeof t, "%.2f C", celsius);
	return p.drawn(t);
}

} // namespace

TEST_CASE("shadow: on a pair's screen the room's corner shows real | ideal; the one pressed is the one drawn, the other running on in step; the screen's work holds the choice (Stage 300)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	float x = 0.0f, y = 0.0f;
	CHECK(reach::locate(*p.ui, "shadow:real", x, y));
	CHECK(reach::locate(*p.ui, "shadow:ideal", x, y));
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
	CHECK(p.drawn("the ideal bench")); // (Stage 360: the knobs' scope)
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
	// (Stage 1883) this hand took a bottle straight off the flame, in free play: that, and no refusal, is what it says
	CHECK(p.ui->message().find("is hot and burns your bare hands") != std::string::npos);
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

// ---- (Stage 301, GAME_SPEC §13.20 Side by side; docs/TDD_301_SHADOW_SIDES.md) the pair's two labs at once

namespace {

const lab::DrawList &half_list(lab::Pupil &p, int k) {
	lab::Ui *half = p.ui->side_screen(k);
	REQUIRE(half != nullptr);
	return half->draw();
}

bool half_drawn(lab::Pupil &p, int k, const std::string &text) {
	return half_list(p, k).text.find(text) != std::string::npos;
}

bool half_reads(lab::Pupil &p, int k, double celsius) {
	char t[32];
	std::snprintf(t, sizeof t, "%.2f C", celsius); // (as reads())
	return half_drawn(p, k, t);
}

// the pointer over a point of a half's screen, as the window has it
void over(lab::Pupil &p, int k, float x, float y) {
	float ox = 0, oy = 0, s = 1;
	lab::Ui::side_place(k, ox, oy, s);
	p.ui->pointer(ox + x * s, oy + y * s, false);
	p.frames(1);
}

// what a draw list paints of a kind and colour (a polygon's, a rectangle `w` wide)
int painted(const lab::DrawList &list, int32_t type, uint32_t colour, float w = -1.0f) {
	int n = 0;
	for (const lab::DrawCommand &c : list.commands) {
		n += c.type == type && c.color == colour && (w < 0.0f || c.w == w) ? 1 : 0;
	}
	return n;
}

constexpr uint32_t GHOST = 0xffffffcc, REAL_RUN = 0xe0a040ff, IDEAL_RUN = 0x64a8f0ff;

bool same_scene(const lab::OpticsScene &a, const lab::OpticsScene &b) {
	return a.table == b.table && a.rows == b.rows && a.lines == b.lines && a.wall == b.wall && a.drawn == b.drawn && a.drawn_glass == b.drawn_glass;
}

} // namespace

TEST_CASE("shadow sides: \"both\" shows the pair's two labs at once, each half a face of the screen drawing its own lab with its own pass at half the pixels; the frame says where they differ; \"both\" again shows one (Stage 301)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	ok(p.ui->lab(), R"({"do": "wait", "seconds": 300})");
	p.frames(30);
	const lab::Lab &l = p.ui->lab();
	CHECK(p.ui->side_screen(0) == nullptr);
	std::string why;
	REQUIRE_MESSAGE(p.click("item:hot", why), why);
	p.frames(2);
	REQUIRE_MESSAGE(p.click("shadow:both", why), why);
	p.frames(2);
	lab::Ui *real = p.ui->side_screen(0), *ideal = p.ui->side_screen(1);
	REQUIRE(real != nullptr);
	REQUIRE(ideal != nullptr);
	CHECK(real != ideal);
	CHECK(p.ui->optics().table.empty()); // (the halves' passes are theirs)
	CHECK(real->pass_scale() == doctest::Approx(0.5));
	CHECK(ideal->pass_scale() == doctest::Approx(0.5));
	CHECK_FALSE(real->optics().table.empty());
	CHECK_FALSE(ideal->optics().table.empty());
	CHECK_FALSE(same_scene(real->optics(), ideal->optics())); // (a cooler beaker of water, and a hot one)
	// each half reads its own lab's beaker, chosen in both
	const double tr = item(l, "hot").celsius, ti = item(*l.ideal(), "hot").celsius;
	MESSAGE("the real beaker at " << tr << " C, the ideal one at " << ti << " C");
	CHECK(half_reads(p, 0, tr));
	CHECK_FALSE(half_reads(p, 0, ti));
	CHECK(half_reads(p, 1, ti));
	CHECK_FALSE(half_reads(p, 1, tr));
	CHECK(half_drawn(p, 0, "both"));
	// the frame: each half named, and where they differ, both values
	CHECK(p.drawn("ideal: no losses"));
	CHECK(p.drawn("where they differ"));
	CHECK(p.drawn("hot: temperature"));
	char t[32];
	std::snprintf(t, sizeof t, "%.1f °C", ti);
	CHECK(p.drawn(t));
	std::snprintf(t, sizeof t, "%.1f °C", tr);
	CHECK(p.drawn(t));
	CHECK(json::parse(p.ui->screen_work()).value("sides_shown", false));
	// the pair runs on as one, side by side
	p.frames(60);
	CHECK(l.ideal()->ticks() == l.ticks());
	// a resume point opens side by side
	auto again = lab::Ui::open(p.ui->resume_point(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->side_screen(1) != nullptr);
	// a reset: the pair again, side by side again
	REQUIRE_MESSAGE(p.click("reset", why), why);
	p.frames(2);
	REQUIRE(p.ui->lab().ideal() != nullptr);
	CHECK(p.ui->side_screen(0) != nullptr);
	// "both" again: one screen, its own pass at its own pixels
	REQUIRE_MESSAGE(p.click("shadow:both", why), why);
	p.frames(2);
	CHECK(p.ui->side_screen(0) == nullptr);
	CHECK(p.ui->pass_scale() == doctest::Approx(1.0));
	CHECK_FALSE(p.ui->optics().table.empty());
	CHECK_FALSE(json::parse(p.ui->screen_work()).contains("sides_shown"));
}

TEST_CASE("shadow sides: a half draws what one screen draws of its lab at the same pass's scale, its scene and its readout, however the halves are drawn in turn (Stage 301)") {
	const std::string text = bench(R"("shadow": {"preset": "no_losses"},)");
	lab::Pupil both = screen_on(text), real = screen_on(text), ideal = screen_on(text);
	std::string why;
	REQUIRE_MESSAGE(both.click("shadow:both", why), why);
	REQUIRE_MESSAGE(real.click("shadow:real", why), why);
	REQUIRE_MESSAGE(ideal.click("shadow:ideal", why), why);
	real.ui->set_pass_scale(0.5f);
	ideal.ui->set_pass_scale(0.5f);
	for (lab::Pupil *p : { &both, &real, &ideal }) {
		ok(p->ui->lab(), R"({"do": "heat", "burner": "burner", "vessel": "cold"})");
		ok(p->ui->lab(), R"({"do": "valve", "burner": "burner", "to": 1})");
	}
	for (int f = 0; f < 4; ++f) {
		for (lab::Pupil *p : { &both, &real, &ideal }) {
			ok(p->ui->lab(), R"({"do": "wait", "seconds": 60})");
			p->frames(3);
		}
		// the halves drawn in either order, each as its one screen is
		const int first = f % 2;
		for (const int k : { first, 1 - first }) {
			lab::Pupil &one = k == 0 ? real : ideal;
			CHECK(same_scene(both.ui->side_screen(k)->optics(), one.ui->optics()));
			std::string a = both.ui->side_screen(k)->draw().text, b = one.ui->draw().text;
			std::replace(a.begin(), a.end(), '\0', '|');
			std::replace(b.begin(), b.end(), '\0', '|');
			if (const size_t named = b.find("|ideal: no losses|"); named != std::string::npos) {
				b.erase(named, std::string("|ideal: no losses").size()); // (side by side, the frame names the half)
			}
			size_t at = 0;
			while (at < a.size() && at < b.size() && a[at] == b[at]) {
				++at;
			}
			CHECK_MESSAGE(a == b, "half " << k << " from " << at << ": " << a.substr(at > 40 ? at - 40 : 0, 160) << "\n  one screen: " << b.substr(at > 40 ? at - 40 : 0, 160));
		}
	}
	CHECK_FALSE(same_scene(real.ui->optics(), ideal.ui->optics()));
}

TEST_CASE("shadow sides: one pointer: over either half it is the pointer of both, a ghost of it in the other; a gesture made in a half goes to both labs; a drag keeps its half; the frame takes nothing (Stage 301)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	const lab::Lab &l = p.ui->lab();
	std::string why;
	REQUIRE_MESSAGE(p.click("shadow:both", why), why);
	p.frames(2);
	// over the ideal lab's half: its lab the one shown, the real lab's half drawing a ghost of the pointer
	over(p, 1, 1200, 600);
	CHECK(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	CHECK(painted(half_list(p, 0), lab::DrawCommand::Polygon, GHOST) == 1);
	CHECK(painted(half_list(p, 1), lab::DrawCommand::Polygon, GHOST) == 0);
	// a drag made in the ideal lab's half: the beaker moved in both labs
	REQUIRE_MESSAGE(p.drag("item:cold", "square:12,7", why), why);
	p.frames(2);
	CHECK(item(l, "cold").col != 10);
	CHECK(item(*l.ideal(), "cold").col == item(l, "cold").col);
	// over the real lab's half: the ghost in the ideal lab's
	over(p, 0, 1200, 600);
	CHECK_FALSE(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	CHECK(painted(half_list(p, 1), lab::DrawCommand::Polygon, GHOST) == 1);
	CHECK(painted(half_list(p, 0), lab::DrawCommand::Polygon, GHOST) == 0);
	// a drag begun in the real lab's half keeps it while it crosses into the other
	float x0 = 0, y0 = 0;
	REQUIRE(reach::locate(*p.ui, "item:hot", x0, y0));
	p.ui->pointer(x0, y0, false);
	p.ui->pointer(x0, y0, true);
	p.frames(1);
	p.ui->pointer(x0 + 700, y0, true); // (past the half's right edge: the real lab's half still)
	p.frames(1);
	CHECK_FALSE(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	p.ui->pointer(x0, y0, true);
	p.ui->pointer(x0, y0, false);
	p.frames(2);
	// over the frame: neither half's, no ghost; a click there chooses nothing and lets go of nothing
	REQUIRE_MESSAGE(p.click("item:hot", why), why);
	p.frames(1);
	const std::string chosen = p.ui->screen_work();
	p.ui->pointer(960, 1050, false);
	p.ui->pointer(960, 1050, true);
	p.ui->pointer(960, 1050, false);
	p.frames(2);
	CHECK(painted(half_list(p, 0), lab::DrawCommand::Polygon, GHOST) == 0);
	CHECK(painted(half_list(p, 1), lab::DrawCommand::Polygon, GHOST) == 0);
	CHECK(json::parse(p.ui->screen_work()).value("selection", json::array()) == json::parse(chosen).value("selection", json::array()));
	CHECK(l.ideal()->ticks() == l.ticks());
}

TEST_CASE("shadow sides: the notebook's plot shows both labs' points of its columns while a pair stands, each lab's in its colour (Stage 301)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	ok(p.ui->lab(), R"({"do": "log", "item": "hot", "what": "celsius", "every": 1, "label": "T"})");
	ok(p.ui->lab(), R"({"do": "wait", "seconds": 5})");
	p.frames(2);
	REQUIRE(p.ui->lab().view().notebook.size() >= 3);
	REQUIRE(p.ui->lab().ideal()->view().notebook.size() == p.ui->lab().view().notebook.size());
	std::string why;
	REQUIRE_MESSAGE(p.click("notebook", why), why);
	p.frames(2);
	REQUIRE_MESSAGE(p.click("notebook:y", why), why);
	p.frames(2);
	const size_t n = p.ui->lab().view().notebook.size();
	CHECK(painted(p.ui->draw(), lab::DrawCommand::Rect, REAL_RUN, 6.0f) == static_cast<int>(n));
	CHECK(painted(p.ui->draw(), lab::DrawCommand::Rect, IDEAL_RUN, 6.0f) == static_cast<int>(n));
	// side by side, each half's plot shows both
	REQUIRE_MESSAGE(p.click("shadow:both", why), why);
	p.frames(2);
	for (const int k : { 0, 1 }) {
		CHECK(painted(half_list(p, k), lab::DrawCommand::Rect, REAL_RUN, 6.0f) == static_cast<int>(n));
		CHECK(painted(half_list(p, k), lab::DrawCommand::Rect, IDEAL_RUN, 6.0f) == static_cast<int>(n));
	}
}

TEST_CASE("shadow sides: the keys act on the half last pointed at, or chosen by the toggle; the element tree is its half's on the window; a journal of it replays to its records (D28, D9) (Stage 301)") {
	lab::Pupil p = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	p.ui->record("test");
	std::string why;
	REQUIRE_MESSAGE(p.click("shadow:both", why), why);
	p.frames(2);
	over(p, 1, 1200, 600);
	// the tree: the ideal lab's half, on the window
	bool seen = false;
	for (const lab::a11y::Element &e : p.ui->elements()) {
		if (e.name == "shadow:both") {
			seen = true;
			CHECK(e.x >= 960.0f);
			CHECK(e.y >= 150.0f);
		}
	}
	CHECK(seen);
	// a gesture in the ideal lab's half, then the keys: "real" chosen, the cold beaker carried by them
	REQUIRE_MESSAGE(p.drag("item:cold", "square:12,7", why), why);
	p.frames(2);
	p.ui->focus("shadow:real");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK_FALSE(json::parse(p.ui->screen_work()).value("ideal_shown", false));
	p.ui->focus("shadow:both");
	p.ui->key(lab::Ui::KeyEnter);
	p.frames(2);
	CHECK(p.ui->side_screen(0) == nullptr);
	p.frames(30);
	p.ui->mark_journal();
	const std::string journal = p.ui->take_journal();
	auto replay = lab::ScreenReplay::open(journal, why);
	REQUIRE_MESSAGE(replay != nullptr, why);
	CHECK_MESSAGE(replay->verify(), replay->difference());
	CHECK(item(replay->ui().lab(), "cold").col != 10);
	CHECK(item(*replay->ui().lab().ideal(), "cold").col == item(replay->ui().lab(), "cold").col);
}

TEST_CASE("shadow reports: an expression reads the pair's ideal lab by \"ideal.\", a notebook function the ideal lab's notebook (one lab's a call); with no pair it has none now; a bench's shadow \"show\" opens the screen on the ideal lab, or both side by side (Stage 302)") {
	auto l = open(bench(R"("shadow": {"preset": "no_losses"},)"));
	ok(*l, R"({"do": "record", "item": "hot", "what": "celsius"})");
	ok(*l, R"({"do": "wait", "seconds": 300})");
	ok(*l, R"({"do": "record", "item": "hot", "what": "celsius"})");
	const lab::LabView view = l->view();
	REQUIRE(view.ideal != nullptr);
	const double real = item(*l, "hot").celsius, ideal = item(*l->ideal(), "hot").celsius;
	double v = 0.0;
	std::string why;
	REQUIRE_MESSAGE(lab::evaluate("ideal.hot.celsius", view, v, why), why);
	CHECK(v == ideal);
	REQUIRE_MESSAGE(lab::evaluate("ideal.hot.celsius - hot.celsius", view, v, why), why);
	MESSAGE("five minutes: the real beaker at " << real << " C, the ideal one at " << ideal << " C");
	CHECK(v == doctest::Approx(ideal - real));
	CHECK(v > 1.0);
	// the notebooks: each lab's own records (every record given to both)
	REQUIRE_MESSAGE(lab::evaluate("least(hot.celsius)", view, v, why), why);
	CHECK(v == doctest::Approx(real));
	REQUIRE_MESSAGE(lab::evaluate("least(ideal.hot.celsius)", view, v, why), why);
	CHECK(v == doctest::Approx(ideal));
	REQUIRE_MESSAGE(lab::evaluate("last(ideal.hot.celsius) - last(hot.celsius) + count(ideal.hot.celsius)", view, v, why), why);
	CHECK(v == doctest::Approx(ideal - real + 2.0));
	CHECK_FALSE(lab::evaluate("at(hot.celsius, ideal.hot.celsius, 50)", view, v, why));
	CHECK(why.find("one lab's notebook") != std::string::npos);
	// no pair: the ideal lab has none now
	auto alone = lab::Lab::open(bench(), why);
	REQUIRE(alone != nullptr);
	CHECK_FALSE(lab::evaluate("ideal.hot.celsius", alone->view(), v, why));
	CHECK(why.find("has none now") != std::string::npos);
	CHECK(alone->view().ideal == nullptr);
	// "show": the screen opens on it
	lab::Pupil both = screen_on(bench(R"("shadow": {"preset": "no_losses", "show": "both"},)"));
	CHECK(both.ui->side_screen(0) != nullptr);
	CHECK(json::parse(both.ui->screen_work()).value("sides_shown", false));
	std::string no;
	REQUIRE_MESSAGE(both.click("shadow:both", no), no); // (one screen again: a reset keeps it so)
	both.frames(2);
	REQUIRE_MESSAGE(both.click("reset", no), no);
	both.frames(2);
	CHECK(both.ui->side_screen(0) == nullptr);
	lab::Pupil shown = screen_on(bench(R"("shadow": {"preset": "no_losses", "show": "ideal"},)"));
	CHECK(shown.ui->side_screen(0) == nullptr);
	CHECK(json::parse(shown.ui->screen_work()).value("ideal_shown", false));
	lab::Pupil plain = screen_on(bench(R"("shadow": {"preset": "no_losses"},)"));
	CHECK(plain.ui->side_screen(0) == nullptr);
	CHECK_FALSE(json::parse(plain.ui->screen_work()).value("ideal_shown", false));
	CHECK_FALSE(lab::Lab::open(bench(R"("shadow": {"preset": "no_losses", "show": "sideways"},)"), why));
}
