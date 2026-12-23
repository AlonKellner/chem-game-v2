// (Stage 888) Short cases for the few lines only a long case ran. Main's sanitizers run a cover of the cases (Stage
// 398): a case stays while it runs a line no cheaper chosen case runs. Seven long cases (ghost.1, walls.5,
// cabinet_tabs.13, controller.4, resting_lab.6, knobs_rates.9, verify.10: 14,600 s under ASan) were each kept for a
// handful of branches. Each case here reaches those lines in seconds and checks what they do; the long cases still run
// in the sanitizers' backstop runs (daily, and Sundays) and in every release gate. Not here: walls.5's (an affinity
// probed at exactly zero) and resting_lab.6's (the rays its area truth sends through the cold flask's coat into a
// slab): no short case found reaches them, so those two stay in the cover.
#include "lab/a11y.hpp"
#include "lab/colour.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

void ok(lab::Lab &l, const std::string &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c, why), c << ": " << why);
}

const lab::ItemView &item(const lab::LabView &v, const std::string &id) {
	const auto at = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(at != v.items.end());
	return *at;
}

bool said(const lab::Lab &l, const std::string &what) {
	const lab::LabView v = l.view();
	return std::any_of(v.notices.begin(), v.notices.end(), [&](const lab::Notice &n) { return n.says.find(what) != std::string::npos; });
}

void wait(lab::Lab &l, double seconds) {
	ok(l, nlohmann::json{ { "do", "wait" }, { "seconds", seconds } }.dump());
}

const lab::a11y::Element *element(const std::vector<lab::a11y::Element> &tree, const std::string &name) {
	const auto at = std::find_if(tree.begin(), tree.end(), [&](const lab::a11y::Element &e) { return e.name == name; });
	return at == tree.end() ? nullptr : &*at;
}

double eye(const double a[3], const double b[3]) {
	const auto seen = [](const double c[3]) {
		return lab::shown(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2],
				0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(seen(a), seen(b));
}

} // namespace

TEST_CASE("held lines: a tuned controller tunes nothing while what it senses is poured into or poured from; held full on short of its target it says so (Stage 888; controller.4's)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
	"items": [{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [10, 6],
			"contents": {"water": {"g": 80}}},
		{"id": "jug", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [18, 6],
			"contents": {"water": {"g": 80}}},
		{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	ok(*l, R"({"do": "heat", "burner": "burner", "vessel": "flask"})");
	ok(*l, R"({"do": "part", "kind": "controller", "at": [1, 1]})");
	ok(*l, R"({"do": "sense", "part": "controller1", "item": "flask"})");
	ok(*l, R"({"do": "rig", "from": "controller1", "item": "burner", "control": "valve"})");
	ok(*l, R"({"do": "set", "part": "controller1", "what": "celsius", "target": 60, "speed": "normal"})");
	for (int k = 0; item(l->view(), "controller1").part.trying && k < 2000; ++k) {
		REQUIRE(l->advance(1, why));
	}
	REQUIRE(item(l->view(), "controller1").part.tuned);
	// poured into, then poured from: no trial starts while either pour runs (watch_controllers' pouring); as much
	// poured back out as in, what it controls is as it was: it goes on with the gains it found
	const double kc = item(l->view(), "controller1").part.kc;
	for (const char *pour : { R"({"do": "pour", "from": "jug", "to": "flask", "ml": 20})", R"({"do": "pour", "from": "flask", "to": "jug", "ml": 20})" }) {
		ok(*l, pour);
		REQUIRE(l->advance(1, why));
		CHECK_FALSE(item(l->view(), "controller1").part.trying);
	}
	REQUIRE(l->advance(30, why));
	CHECK_FALSE(item(l->view(), "controller1").part.trying);
	CHECK(item(l->view(), "controller1").part.kc == kc);
	// a target it cannot reach (water boils at 100 C): held full on an hour, it says so, once
	ok(*l, R"({"do": "set", "part": "controller1", "what": "celsius", "target": 150, "speed": "normal"})");
	for (int k = 0; !said(*l, "controller1 cannot hold") && k < 200; ++k) {
		REQUIRE(l->advance(60, why));
	}
	CHECK(said(*l, "controller1 cannot hold"));
	CHECK(said(*l, "what it controls is full on"));
	CHECK_FALSE(l->failed());
}

TEST_CASE("held lines: the sides bench's split beaker, its rejoining knob turned off, keeps its two sides; on again, they are one once alike (Stage 888; knobs_rates.9's)") {
	std::string why;
	auto l = lab::Lab::open(read("data/benches/sides.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_FALSE(item(l->view(), "split").layers_right.empty());
	ok(*l, R"({"do": "knob", "id": "mixing.sides", "on": false, "item": "split"})"); // its sides held apart (lab_knobs' hold_sides)
	wait(*l, 5);
	CHECK_FALSE(item(l->view(), "split").layers_right.empty());
	ok(*l, R"({"do": "knob", "id": "mixing.sides", "on": true, "item": "split"})");
	int waited = 0;
	for (; !item(l->view(), "split").layers_right.empty() && waited < 600; waited += 10) {
		wait(*l, 10);
	}
	MESSAGE("on again, one after " << waited << " s");
	CHECK(item(l->view(), "split").layers_right.empty());
}

TEST_CASE("held lines: salt poured by hand from its jar's lip into the bath, the jar set upright: its stream's tail falls from where it left, the renderer's frames over the bath the truth's (Stage 888; ghost.1's)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/ghost.json"), play, why), why);
	std::unique_ptr<lab::OpticsFrames> frames;
	int x0 = 0, y0 = 0;
	const int w = 16, h = 16;
	for (int k = 0; k < 2000 && play.next(*ui); ++k) {
		ui->frame(1.0 / 120.0);
		if (!frames && ui->experiment() == "freezing_point") {
			float bx = 0, by = 0;
			REQUIRE(reach::locate(*ui, "item:bath", bx, by));
			x0 = static_cast<int>(bx) - 8; // (the bath's middle, where the salt lands: a sample of ghost.1's band)
			y0 = static_cast<int>(by) - 40;
			frames = std::make_unique<lab::OpticsFrames>(x0, y0, w, h, 16.0, 1, true);
		}
		if (frames) {
			frames->frame(ui->optics());
		}
		if (play.shot() == "ghost-1-poured") {
			break; // back upright, the salt's tail fallen
		}
	}
	REQUIRE(frames);
	REQUIRE(play.mark() == "poured");
	const lab::OpticsScene &scene = ui->optics();
	int apart = 0, seen = 0;
	for (int j = 0; j < h; ++j) {
		for (int i = 0; i < w; ++i) {
			if (lab::optics_cover(scene, x0 + i, y0 + j) < lab::OPTICS_PARITY_COVER) {
				continue;
			}
			double a[3], t[3];
			frames->colour(scene, x0 + i, y0 + j, a);
			lab::optics_area_truth(scene, x0 + i, y0 + j, 3, t);
			apart += eye(a, t) > 8.0 ? 1 : 0;
			++seen;
		}
	}
	MESSAGE(apart << " of " << seen << " pixels of the bath visibly apart from the truth");
	CHECK(seen > 0);
	CHECK(apart <= 2);
}

TEST_CASE("held lines: a controller fresh out of the cabinet, sensing nothing, says so in its readout (Stage 888; cabinet_tabs.13's)") {
	std::string why;
	auto ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	ui->frame(1.0 / 60.0);
	const auto click = [&](const std::string &what) {
		float x = 0, y = 0;
		REQUIRE_MESSAGE(reach::locate(*ui, what, x, y), "not on the screen: " << what);
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		ui->frame(1.0 / 60.0);
	};
	click("booknote:supplies");
	click("pause");
	click("tab:parts");
	click("drawer:controller");
	click("square:16,17");
	click("item:controller1"); // chosen: its readout (ui_readout's controller rows, watching nothing)
	const lab::DrawList &d = ui->draw();
	CHECK(d.text.find("controller1: quiet") != std::string::npos);
	CHECK(d.text.find("holds nothing yet: sense an item, then edit it") != std::string::npos);
	CHECK(d.text.find("held at") == std::string::npos);
}

TEST_CASE("held lines: an experiment's own list of where to take its points is its, over the run's: empty, none taken; one place, its point there (Stage 888; verify.10's)") {
	const std::string id = "kc"; // (the catalogue's quickest strict run)
	const auto data = [](const std::string &relative) -> std::optional<std::string> {
		std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/" + relative);
		if (!in) {
			return std::nullopt;
		}
		std::ostringstream out;
		out << in.rdbuf();
		return out.str();
	};
	const auto run = [&](const lab::VerifyOptions &o) {
		std::vector<lab::Verified> out;
		std::string why;
		REQUIRE_MESSAGE(lab::verify(read("data/experiments.json"), data, { id }, o, out, why), why);
		REQUIRE(out.size() == 1);
		REQUIRE(out[0].ok);
		return out[0];
	};
	lab::VerifyOptions o;
	o.modes = { lab::VerifyMode::Strict };
	std::vector<lab::VerifyOptions::At> stood;
	o.on_at = [&](const std::string &, const lab::VerifyOptions::At &at) {
		if (stood.empty() || !(stood.back() == at)) {
			stood.push_back(at);
		}
	};
	run(o);
	REQUIRE(stood.size() > 2);
	const lab::VerifyOptions::At a = stood[stood.size() / 2];
	// the run's list names a place, the experiment's own is empty: none taken (verify's own take_at_of)
	int told = 0;
	o.on_at = [](const std::string &, const lab::VerifyOptions::At &) {};
	o.on_point = [&](const std::string &, int, int, const std::string &) { ++told; };
	o.take_at = { a };
	o.take_at_of[id] = {};
	run(o);
	CHECK(told == 0);
	// the run's list empty, the experiment's own names it: its point taken there
	o.take_at = {};
	o.take_at_of[id] = { a };
	run(o);
	CHECK(told == 1);
}
