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
	double lab_s() const override { return t; }
	Shown was;
	const lab::OpticsScene &scene() override {
		const Shown s = shown(t, frames);
		if (composed > 0 && s.molar == was.molar && s.x == was.x && s.lights == was.lights) {
			return now; // (as a screen: what did not change is the scene it was, its revision with it)
		}
		was = s;
		lab::OpticsRoom room;
		room.w = SCREEN_W;
		room.h = SCREEN_H;
		room.level = s.lights;
		const lab::ItemView v = blue(s.molar, 120.0);
		lab::optics_compose(now, room, { lab::OpticsBody{ &v, static_cast<float>(s.x), 32.0f, 96.0f, 128.0f } });
		++composed;
		return now;
	}
};

lab::SmoothReport walked(Made &made, double seconds, int frames, std::vector<std::string> excluded = {}, int budget = 4096) {
	lab::SmoothMeasure measure;
	measure.screen_w = SCREEN_W;
	measure.screen_h = SCREEN_H;
	lab::SmoothWalk walk(made, measure, std::move(excluded));
	walk.set_budget(budget);
	for (int f = 0; f < frames; ++f) {
		walk.frame(seconds);
	}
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
	CHECK(lab::smooth_known_causes() == std::vector<std::string>{ "room_lights", "displays" });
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
