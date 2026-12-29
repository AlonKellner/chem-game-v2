// Nothing on the bench changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1; lab/smooth.hpp): the walk and its
// measure, held on plays made by hand whose scene is a closed form of the time.
#include "lab/smooth.hpp"

#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace {

constexpr double TICK_S = 1.0 / 6.0e7;
// (a small screen: what a change of the room itself is read over)
constexpr int SCREEN_W = 512, SCREEN_H = 192;

// copper sulfate solution in a small beaker: its strength and its volume
lab::ItemView blue(double molar, double ml) {
	lab::ItemView v;
	v.id = "beaker";
	v.kind = "vessel";
	v.glassware = "beaker";
	v.nominal_ml = 250.0;
	v.volume_ml = 250.0;
	v.celsius = 20.0;
	v.liquid_ml = v.condensed_ml = ml;
	v.wall_mm = 1.1;
	lab::SubstanceView water, salt, glass;
	water.species = "water";
	water.phase = 'l';
	water.mol = ml / 18.0;
	water.g = ml;
	salt.species = "copper_sulfate_aq";
	salt.phase = 'a';
	salt.mol = molar * ml / 1000.0;
	salt.g = salt.mol * 159.6;
	glass.species = "glass";
	glass.phase = 's';
	glass.mol = 0.83;
	glass.g = 50.0;
	glass.wall = true;
	v.contents = { water, salt, glass };
	return v;
}

// What a play made by hand shows at a time: the solution's strength, where the beaker stands, the room's lights
struct Shown {
	double molar = 0.0, x = 32.0, lights = 1.0;
	bool lit = false; // (Stage 1466) a monitor's alarm lamp lit, where the play has one
};

// A play whose picture is a closed form of its time (and, for a fault, of how many frames it was given).
struct Made : lab::SmoothTimeline {
	std::function<Shown(double t, int frames)> shown;
	double t = 0.0;
	int frames = 0, next = 0, composed = 0;
	std::map<int, std::pair<double, int>> marks;
	lab::OpticsScene now;
	int keep() override {
		marks[next] = { t, frames };
		return next++;
	}
	bool nowhere = false; // (a play that cannot be put back anywhere but where it stands)
	int asked_lost = 0;
	bool lost = false;
	bool back(int mark) override {
		lost = nowhere && (marks.at(mark).first != t || marks.at(mark).second != frames);
		if (lost) {
			return false;
		}
		t = marks.at(mark).first;
		frames = marks.at(mark).second;
		return true;
	}
	void drop(int mark) override { marks.erase(mark); }
	void frame(double seconds) override {
		if (lost) {
			++asked_lost; // (nothing is played where it stands nowhere)
			return;
		}
		t += seconds;
		++frames;
	}
	double least_s() const override { return TICK_S; }
	std::function<bool(double t)> acts; // (whether the hand acts in the frame that begins at t)
	bool hand_acts() override { return acts && acts(t); }
	double lab_s() const override { return t; }
	Shown was;
	bool rod = false; // (Stage 579) a rod laid across the beaker
	bool lamp = false; // (Stage 1466) a monitor's alarm lamp beside it, drawn as ui_compose draws a part's: "monitor1/lamp"
	std::vector<std::string> things() override { return lamp ? std::vector<std::string>{ "beaker", "monitor1" } : std::vector<std::string>{ "beaker" }; }
	const lab::OpticsScene &scene() override {
		const Shown s = shown(t, frames);
		if (composed > 0 && s.molar == was.molar && s.x == was.x && s.lights == was.lights && s.lit == was.lit) {
			return now; // (as a screen: what did not change is the scene it was, its revision with it)
		}
		was = s;
		lab::OpticsRoom room;
		room.w = SCREEN_W;
		room.h = SCREEN_H;
		room.level = s.lights;
		const lab::ItemView v = blue(s.molar, 120.0);
		std::vector<lab::OpticsBody> bodies{ lab::OpticsBody{ &v, static_cast<float>(s.x), 32.0f, 96.0f, 128.0f } };
		if (rod) {
			// (Stage 579) a rod across the beaker, corner to corner: its rectangle the most of the beaker's
			lab::OpticsBody bar;
			bar.shape = lab::OpticsBody::Bar;
			bar.x0 = static_cast<float>(s.x) + 8.0f;
			bar.y0 = 40.0f;
			bar.x1 = static_cast<float>(s.x) + 88.0f;
			bar.y1 = 156.0f;
			bar.size = 4.0f;
			bar.surface = "wire";
			bodies.push_back(bar);
		}
		if (lamp) {
			lab::OpticsBody l;
			l.shape = lab::OpticsBody::Slab;
			l.x = 300.0f;
			l.y = 60.0f;
			l.w = 24.0f;
			l.h = 24.0f;
			l.size = 12.0f;
			l.surface = "lamp_glass";
			l.light = s.lit ? "lamp_green" : nullptr;
			l.id = std::hash<std::string>{}("monitor1/lamp");
			bodies.push_back(l);
		}
		lab::optics_compose(now, room, bodies);
		++composed;
		return now;
	}
};

lab::SmoothReport walked(Made &made, double seconds, int frames, std::vector<std::string> excluded = {}, int budget = 4096, lab::SmoothMeasure measure = {}) {
	measure.screen_w = SCREEN_W;
	measure.screen_h = SCREEN_H;
	lab::SmoothWalk walk(made, measure, std::move(excluded));
	walk.set_budget(budget);
	for (int f = 0; f < frames; ++f) {
		walk.frame(seconds);
	}
	walk.finish();
	return walk.report();
}

} // namespace

TEST_CASE("smooth: a line of pixels along the grid meets two samples of a tile, wherever it lies (Stage 526)") {
	// the measure's own lattice, as smooth_move lays it: one sample a cell, across by (i - j) and down by (i + j + 1)
	const lab::SmoothMeasure m;
	const int cells = m.tile_px / m.cell_px;
	std::vector<int> in_column(static_cast<size_t>(m.tile_px), 0), in_row(static_cast<size_t>(m.tile_px), 0);
	for (int j = 0; j < cells; ++j) {
		for (int i = 0; i < cells; ++i) {
			++in_column[static_cast<size_t>(i * m.cell_px + ((i - j) % m.cell_px + m.cell_px) % m.cell_px)];
			++in_row[static_cast<size_t>(j * m.cell_px + (i + j + 1) % m.cell_px)];
		}
	}
	for (int k = 0; k < m.tile_px; ++k) {
		CHECK(in_column[static_cast<size_t>(k)] == cells / m.cell_px);
		CHECK(in_row[static_cast<size_t>(k)] == cells / m.cell_px);
	}
	CHECK(cells / m.cell_px * 2 <= m.most); // (two lines' worth at once is no jump)
}

// (Stage 1738) A scene with a number that is none is said and not read (by the pass on an x86 it is read past the wall's
// table), wherever in it the number is, and for the frames it is there alone
TEST_CASE("smooth: a play whose scene holds no number for two frames is refused by SM1, which names the first; the same play without it passes (Stage 1738)") {
	const auto none = std::numeric_limits<double>::quiet_NaN();
	for (const int where : { 0, 1, 2, 3 }) { // (0: nowhere)
		CAPTURE(where);
		struct Faulty : Made {
			int where = 0;
			double none = 0.0;
			lab::OpticsScene bad;
			const lab::OpticsScene &scene() override {
				const lab::OpticsScene &good = Made::scene();
				if (where == 0 || t < 0.2 || t > 0.2 + 2.0 / 60.0) {
					return good;
				}
				bad = good;
				bad.revision = good.revision + 1000000;
				(where == 1 ? bad.table[5] : bad.rows[static_cast<size_t>(3 * lab::optics_layout::ROW + 7)]) = static_cast<float>(where == 2 ? std::numeric_limits<double>::infinity() : none);
				if (where == 3) {
					bad = good;
					bad.revision = good.revision + 1000000;
					bad.shapes_exact[9] = none;
				}
				return bad;
			}
		} made;
		made.where = where;
		made.none = none;
		made.shown = [](double, int) { return Shown{}; };
		CHECK(lab::scene_no_number(made.scene()).empty());
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 30);
		const std::string said = lab::check_SM1(r);
		MESSAGE(where << ": " << r.no_numbers << " pictures; " << said);
		CHECK((where == 0) == said.empty());
		CHECK((r.no_numbers > 0) == (where != 0));
		CHECK(r.no_numbers <= 3);
		CHECK(r.found.empty());
	}
}

TEST_CASE("smooth: SM1 fires on a colour shown at once and on a ramp counted in frames, and passes a ramp of a millisecond and a vessel swept across the screen (Stage 526)") {
	const auto clock = [] { return std::chrono::steady_clock::now(); };
	const auto began = clock();
	// a colour shown at once, 0.2137 s into the play
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ t < 0.2137 ? 0.0 : 0.5 }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 30);
		MESSAGE("at once: " << r.frames << " frames, " << r.refined << " of them the halvings', " << r.samples << " samples read, " << made.composed << " scenes; " << lab::check_SM1(r));
		REQUIRE(r.found.size() == 1);
		CHECK(r.violations() == 1);
		CHECK(r.unresolved == 0);
		CHECK(r.large == 1);
		CHECK(r.found[0].frame_s < 2.0 * TICK_S);
		CHECK(r.found[0].screen_s <= 0.2137);
		CHECK(r.found[0].screen_s + r.found[0].frame_s >= 0.2137 - 1e-12);
		CHECK(r.found[0].move.samples > 32); // (most of a tile through the liquid)
		CHECK(r.confirmed == 1);
		CHECK(r.found[0].move.body == 0);
		CHECK(lab::check_SM1(r).rfind("SM1", 0) == 0);
		CHECK(r.refined < 80); // (a frame of a 60th of a second halved to a tick: twenty halvings, two frames each)
		CHECK(made.marks.empty()); // (every mark dropped)
		CHECK(std::abs(made.t - 0.5) < 1e-9); // (the play left where its own frames left it)
	}
	// a ramp counted in frames: three frames long however long a frame is
	{
		Made made;
		made.shown = [](double t, int frames) {
			static int began_at = -1;
			if (frames == 0) {
				began_at = -1;
			}
			if (t >= 0.1 && began_at < 0) {
				began_at = frames;
			}
			return Shown{ t < 0.1 ? 0.0 : 0.5 * std::min(1.0, (frames - began_at + 1) / 3.0) };
		};
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 7, {}, 64);
		MESSAGE("in frames: " << r.frames << " frames, " << r.found.size() << " found; " << lab::check_SM1(r));
		CHECK(r.violations() >= 1);
	}
	// the same colour come over a millisecond
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ 0.5 * std::clamp((t - 0.2137) / 1.0e-3, 0.0, 1.0) }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 30);
		MESSAGE("over a millisecond: " << r.frames << " frames, " << r.refined << " of them the halvings', " << r.samples << " samples read");
		CHECK(r.found.empty());
		CHECK(r.unresolved == 0);
		CHECK(r.large == 1);
		CHECK(r.refined > 8); // (it was looked into)
		CHECK(lab::check_SM1(r).empty());
	}
	// the beaker carried across the screen, 240 pixels a second
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ 0.5, 32.0 + 240.0 * t }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 6);
		MESSAGE("carried: " << r.frames << " frames, " << r.refined << " of them the halvings', " << r.large << " large, " << r.samples << " samples read");
		CHECK(r.found.empty());
		CHECK(r.unresolved == 0);
		CHECK(lab::check_SM1(r).empty());
	}
	MESSAGE("in all " << std::chrono::duration<double>(clock() - began).count() << " s");
}

TEST_CASE("smooth: a change in a beaker a rod lies across is the beaker's, where the rod's rectangle holds the most of it (Stage 579)") {
	Made made;
	made.rod = true;
	made.shown = [](double t, int) { return Shown{ t < 0.2137 ? 0.0 : 0.5 }; };
	const lab::SmoothReport r = walked(made, 1.0 / 60.0, 30);
	REQUIRE(r.found.size() == 1);
	CHECK(r.found[0].move.samples > 32);
	CHECK(r.found[0].move.body == 0); // (the beaker; the rod is body 1, its rectangle 84 by 120 pixels of the beaker's 96 by 128)
	REQUIRE(made.now.table.size() > 0);
	CHECK(static_cast<int>(made.now.table[0]) == 2);
}

TEST_CASE("smooth: what is declared to change at once is excluded by name, and a budget spent is neither held nor broken (Stage 526)") {
	// the room's lights switched, 0.1 s into the play, and a colour with them
	// (the lights' own switch moves nothing lit: the picture is a share of the room's white. What changes with it, here a
	// colour, is what is excluded)
	const auto lights = [](double t, int) { return Shown{ t < 0.1 ? 0.0 : 0.5, 32.0, t < 0.1 ? 1.0 : 0.3 }; };
	{
		Made made;
		made.shown = lights;
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12);
		REQUIRE(r.found.size() == 1);
		CHECK(r.found[0].causes == std::vector<std::string>{ "room_lights" });
		CHECK(r.found[0].excluded.empty());
		CHECK(r.violations() == 1); // (not declared: a violation as any)
	}
	{
		Made made;
		made.shown = lights;
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12, { "room_lights" });
		REQUIRE(r.found.size() == 1);
		CHECK(r.found[0].excluded == "room_lights");
		CHECK(r.violations() == 0);
		CHECK(lab::check_SM1(r).empty());
	}
	// a colour shown at once while the lights stand is not the lights'
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ t < 0.1 ? 0.0 : 0.5 }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12, { "room_lights" });
		CHECK(r.violations() == 1);
	}
	// a budget of six frames for a frame's halving
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ t < 0.1 ? 0.0 : 0.5 }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12, {}, 6);
		CHECK(r.found.empty());
		CHECK(r.unresolved == 1);
		CHECK(lab::check_SM1(r).rfind("SM1", 0) == 0);
		CHECK(made.marks.empty());
	}
	// a play that cannot be put back before a frame: said, not passed, and the play itself goes on as it was played
	{
		Made made;
		made.nowhere = true;
		made.shown = [](double t, int) { return Shown{ t < 0.1 ? 0.0 : 0.5 }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12);
		CHECK(r.found.empty());
		CHECK(r.unplaced == 1);
		CHECK(r.unresolved == 1);
		CHECK(lab::check_SM1(r).rfind("SM1", 0) == 0);
		CHECK(made.frames == 12);
		CHECK(made.t == doctest::Approx(12.0 / 60.0));
		CHECK(made.marks.empty());
	}
	CHECK(lab::smooth_known_causes() == std::vector<std::string>{ "room_lights", "displays", "indicator_lamps" });
	// the game's own list: every cause one the game knows, each with what it is and why; a cause it does not know is
	// refused, so a name in the file cannot excuse nothing
	{
		std::ifstream in(std::filesystem::path(CHEM_REPO_ROOT) / "data" / "smooth.json", std::ios::binary);
		const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		std::vector<lab::SmoothExcluded> excluded;
		std::string refused;
		REQUIRE_MESSAGE(lab::smooth_excluded(text, excluded, refused), refused);
		REQUIRE(excluded.size() == lab::smooth_known_causes().size());
		for (const lab::SmoothExcluded &e : excluded) {
			CHECK(!e.what.empty());
			CHECK(!e.why.empty());
		}
		CHECK(!lab::smooth_excluded(R"({"format":"chem-smooth/1","excluded":[{"id":"a_precipitate","what":"x","why":"y"}]})", excluded, refused));
		CHECK(!refused.empty());
		CHECK(excluded.empty());
	}
}

// (Stage 1466; the user, 2026-12-25, through the inbox: "Recommendations approved", indicator lamps a named exception
// beside their "a light switch turning on ... rare and explicitly excluded") an indicator lamp lit at once is not judged
// where indicator lamps are declared, and nothing else is let through with it
TEST_CASE("smooth: an indicator lamp lit at once is excluded by name, its pixels alone, and a change beside it is still found (Stage 1466)") {
	const auto lamp_lit = [](double t, int) {
		Shown s;
		s.lit = t >= 0.1;
		return s;
	};
	{
		Made made;
		made.lamp = true;
		made.shown = lamp_lit;
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12);
		CHECK(r.violations() == 1); // (not declared: a violation as any)
	}
	{
		Made made;
		made.lamp = true;
		made.shown = lamp_lit;
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12, { "indicator_lamps" });
		CHECK(r.violations() == 0);
		CHECK(r.on_lamps > 0); // (counted, not judged)
		CHECK(lab::check_SM1(r).empty());
	}
	{
		Made made;
		made.lamp = true;
		made.shown = [](double t, int) {
			Shown s;
			s.lit = t >= 0.1;
			s.molar = t < 0.1 ? 0.0 : 0.5; // (the beaker's colour at once with it: not a lamp's)
			return s;
		};
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12, { "indicator_lamps" });
		CHECK(r.violations() == 1);
	}
}

TEST_CASE("smooth: a change at once is followed down in the tiles it moved most, and one frame like another is counted, not walked down (Stage 529)") {
	// a colour shown at once over the whole beaker: the same change found, in the same frame, as with every tile read in
	// every half, for a part of the samples
	{
		lab::SmoothMeasure all;
		all.follow = 0;
		const auto once = [](double t, int) { return Shown{ t < 0.2137 ? 0.0 : 0.5 }; };
		Made few, every;
		few.shown = every.shown = once;
		const lab::SmoothReport a = walked(few, 1.0 / 60.0, 20), b = walked(every, 1.0 / 60.0, 20, {}, 4096, all);
		MESSAGE("at once: " << a.samples << " samples read for " << b.samples << " with every tile followed; " << a.found[0].move.tiles << " tiles");
		REQUIRE(a.found.size() == 1);
		REQUIRE(b.found.size() == 1);
		CHECK(a.found[0].screen_s == b.found[0].screen_s);
		CHECK(a.found[0].frame_s == b.found[0].frame_s);
		CHECK(a.found[0].move.tiles == b.found[0].move.tiles);
		CHECK(a.found[0].move.tiles > 4); // (more than are followed at a time)
		CHECK(a.samples < b.samples);
		CHECK(a.samples < 30000); // (Stage 526's walk: 87,483)
		CHECK(few.marks.empty());
	}
	// a pixel's first frame is the same whether its sample was made for it or moved there from its neighbours
	{
		Made made;
		made.shown = [](double, int) { return Shown{ 0.5 }; };
		const lab::OpticsScene &scene = made.scene();
		lab::OpticsFrames moved(0, 0, 1, 1);
		for (int y = 60; y < 150; y += 3) {
			for (int x = 30; x < 132; x += x % 2 == 0 ? 1 : 4) {
				double a[3], b[3];
				lab::smooth_first(scene, x, y, a);
				moved.move(x, y);
				moved.frame(scene);
				moved.colour(scene, x, y, b);
				REQUIRE(a[0] == b[0]);
				REQUIRE(a[1] == b[1]);
				REQUIRE(a[2] == b[2]);
			}
		}
	}
	// what the first tiles followed come out smooth in, the rest do not: a beaker's colour come over a hundredth of a
	// second, and the beaker three pixels aside at once within the same frame
	{
		Made made;
		made.shown = [](double t, int) { return Shown{ 0.5 * std::clamp((t - 0.1001) / 0.01, 0.0, 1.0), t < 0.1093 ? 32.0 : 35.0 }; };
		const lab::SmoothReport r = walked(made, 1.0 / 60.0, 12);
		REQUIRE(r.found.size() == 1);
		CHECK(r.found[0].screen_s == doctest::Approx(0.1093).epsilon(1.0e-6));
		CHECK(made.marks.empty());
	}
	// carried in hops of three pixels, one a frame, for forty frames; at the thirty-first its colour changes too
	const auto hops = [](double t, int) { return Shown{ t < 30.5 / 60.0 ? 0.2 : 0.8, 32.0 + 3.0 * std::floor(t * 60.0 + 0.4) }; };
	lab::SmoothMeasure every;
	every.alike = false;
	Made made, whole;
	made.shown = whole.shown = hops;
	const lab::SmoothReport r = walked(made, 1.0 / 60.0, 40), all = walked(whole, 1.0 / 60.0, 40, {}, 4096, every);
	MESSAGE("hops: " << r.found.size() << " found and " << r.alike << " alike, " << r.refined << " frames of halvings, " << r.samples << " samples; every one walked: " << all.found.size() << " found, " << all.refined
					 << " frames, " << all.samples << " samples");
	CHECK(all.alike == 0);
	CHECK(all.found.size() >= 38);
	CHECK(r.alike + static_cast<int64_t>(r.found.size()) == static_cast<int64_t>(all.found.size())); // (each is one or the other)
	CHECK(r.found.size() <= 8); // (the first, second, fourth, eighth, sixteenth, thirty-second; the colour's)
	CHECK(r.found[0].screen_s == all.found[0].screen_s);
	int64_t counted = 0;
	for (const lab::SmoothFound &f : r.found) {
		counted += f.alike;
	}
	CHECK(counted == r.alike);
	const auto at = [](const lab::SmoothReport &of, int frame) {
		for (const lab::SmoothFound &f : of.found) {
			if (static_cast<int>(f.screen_s * 60.0 + 1.0e-9) == frame) {
				return true;
			}
		}
		return false;
	};
	CHECK(!at(r, 29));
	CHECK(at(r, 30)); // (a change of another kind is not taken for more of the first)
	CHECK(lab::check_SM1(r).rfind("SM1", 0) == 0);
	CHECK(made.marks.empty());
	// what the hand begins is looked at afresh: an act at the twentieth frame walks it and the one after it
	Made acted;
	acted.shown = hops;
	acted.acts = [](double t) { return std::abs(t * 60.0 - 20.0) < 0.5; };
	const lab::SmoothReport h = walked(acted, 1.0 / 60.0, 40);
	CHECK(!at(r, 20));
	CHECK(at(h, 20));
	CHECK(at(h, 21));
}

TEST_CASE("smooth: a play that shows nothing is not held to be smooth (Stage 545)") {
	struct Dark : Made {
		lab::OpticsScene none;
		const lab::OpticsScene &scene() override { return none; }
	} dark;
	dark.shown = [](double, int) { return Shown{}; };
	const lab::SmoothReport r = walked(dark, 1.0 / 60.0, 20);
	CHECK(r.found.empty());
	CHECK(r.shown == 0);
	CHECK(lab::check_SM1(r).rfind("SM1", 0) == 0);
	Made made;
	made.shown = [](double, int) { return Shown{ 0.3 }; };
	const lab::SmoothReport m = walked(made, 1.0 / 60.0, 20);
	CHECK(m.shown == 20);
	CHECK(lab::check_SM1(m).empty());
}

TEST_CASE("smooth: a play is looked at several frames in one, and the frame that changed at once is found among them (Stage 529)") {
	lab::SmoothMeasure each;
	each.stride = 1;
	// a colour that drifts for a second and a half, and one that jumps on its way
	const auto drift = [](double t, int) { return Shown{ 0.2 + 0.02 * t }; };
	const auto jump = [](double t, int) { return Shown{ 0.2 + 0.02 * t + (t < 61.5 / 60.0 ? 0.0 : 0.5) }; };
	Made a, b, c, d;
	a.shown = b.shown = drift;
	c.shown = d.shown = jump;
	const lab::SmoothReport some = walked(a, 1.0 / 60.0, 90), all = walked(b, 1.0 / 60.0, 90, {}, 4096, each);
	MESSAGE("a drift: " << some.samples << " samples for " << all.samples);
	CHECK(some.found.empty());
	CHECK(all.found.empty());
	CHECK(some.samples * 3 < all.samples);
	CHECK(some.frames == all.frames);
	const lab::SmoothReport s = walked(c, 1.0 / 60.0, 90), w = walked(d, 1.0 / 60.0, 90, {}, 4096, each);
	REQUIRE(s.found.size() == 1);
	REQUIRE(w.found.size() == 1);
	CHECK(s.found[0].screen_s == w.found[0].screen_s);
	CHECK(s.found[0].move.samples == w.found[0].move.samples);
	CHECK(c.marks.empty());
	// the room's light turned down for two frames and up again, a colour with it (the light alone moves nothing: the
	// picture is a share of the room's white): the frames it changes in are never looked past
	Made lit;
	lit.shown = [](double t, int) {
		const bool down = t > 40.5 / 60.0 && t < 42.5 / 60.0;
		return Shown{ down ? 0.8 : 0.2, 32.0, down ? 0.5 : 1.0 };
	};
	CHECK(walked(lit, 1.0 / 60.0, 60).found.size() == 2);
}
