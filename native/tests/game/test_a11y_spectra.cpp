// Stage 288 (GAME_SPEC §13.18, its fourth part; §18 D31): a colour beyond its name: a liquid's absorbance curve, its
// peak and its lightness, the lab's; colour as a quantity; every tutorial by keys
#include "lab/a11y.hpp"
#include "lab/colour.hpp"
#include "lab/colour_names.hpp"
#include "lab/conditions.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/spectro.hpp"
#include "lab/ui.hpp"
#include "lab/verify.hpp"

#include "chem/math.hpp"
#include "chem/optics.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace optics = chem::optics;

std::vector<std::string> benches() {
	std::vector<std::string> out;
	for (const auto &f : std::filesystem::directory_iterator(std::string(CHEM_REPO_ROOT) + "/data/benches")) {
		if (f.path().extension() == ".json") {
			out.push_back(f.path().string());
		}
	}
	std::sort(out.begin(), out.end());
	return out;
}

std::string read(const std::string &path) {
	std::ifstream in(path);
	std::stringstream s;
	s << in.rdbuf();
	return s.str();
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

// D31's curve, worked out by hand from the view: a vessel's liquid (one cell, nothing solid in it; its volume the
// liquid's own, `liquid_ml`, as the spectrophotometer's, Stage 55) across the glass at
// the middle of what it holds, Beer and Lambert at each nanometre; `path_off` cm added to the path and the peak read
// `peak_off` nm along (the self-test's). Its faults, "" none.
// The view's contents are its speciation (Stage 161), what light crosses the cell's own amounts: the curve within 1 %
// (a centimetre off a beaker's path is some 15 %), its lightness within 0.05, its peak exact.
std::string curve_faults(const lab::ItemView &v, double path_off = 0.0, int peak_off = 0) {
	const lab::glass::Vessel *g = lab::glass::find(v.glassware, v.nominal_ml);
	if (g == nullptr) {
		return v.spectrum.empty() ? std::string() : v.id + ": a curve without glassware; ";
	}
	lab::spectro::Sample sample;
	const double y = g->level(0.5 * v.condensed_ml);
	sample.path_cm = 2.0 * g->radius_inside(y) + path_off;
	for (const lab::SubstanceView &s : v.contents) {
		if (!s.wall && (s.phase == 'l' || s.phase == 'a') && s.mol > 0.0) {
			sample.molar.emplace_back(v.table->find(s.species), s.mol / (v.liquid_ml / 1000.0));
		}
	}
	if (v.spectrum.size() != static_cast<size_t>(optics::COUNT)) {
		return v.id + ": no curve; ";
	}
	const optics::Spectrum a = lab::spectro::absorbance(sample);
	std::string out;
	double most = -1.0;
	int peak = 0;
	optics::Spectrum through{};
	for (int i = 0; i < optics::COUNT; ++i) {
		const double want = lab::spectro::absorbance_at(sample, a, optics::FIRST_NM + i);
		through[static_cast<size_t>(i)] = chem::portable::pow(10.0, -want);
		if (want > most) {
			most = want;
			peak = optics::FIRST_NM + i;
		}
		if (std::fabs(v.spectrum[static_cast<size_t>(i)] - want) > 0.01 * want + 1e-9 && out.empty()) {
			out += v.id + ": at " + std::to_string(optics::FIRST_NM + i) + " nm " + std::to_string(v.spectrum[static_cast<size_t>(i)]) + ", not " + std::to_string(want) + "; ";
		}
	}
	if (v.peak_nm != peak + peak_off) {
		out += v.id + ": its peak " + std::to_string(v.peak_nm) + " nm, not " + std::to_string(peak + peak_off) + "; ";
	}
	const double l = lab::to_lab(optics::colour(through)).l;
	if (std::fabs(v.lightness - l) > 0.05) {
		out += v.id + ": lightness " + std::to_string(v.lightness) + ", not " + std::to_string(l) + "; ";
	}
	return out;
}

// what of a vessel D31 can work out by hand: one cell's liquid, nothing solid in it
bool plain(const lab::ItemView &v) {
	if (v.kind != "vessel" || !v.layers.empty() || !(v.liquid_ml > 0.0)) {
		return false;
	}
	for (const lab::SubstanceView &s : v.contents) {
		if (!s.wall && s.phase == 's' && s.mol > 0.0) {
			return false;
		}
	}
	return true;
}

std::string blue_bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "seed": 9,
		"items": [
			{"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7],
				"contents": {"water": {"g": 100}}},
			{"id": "blue", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [14, 7],
				"contents": {"water": {"g": 100}, "copper_sulfate_aq": {"mol": 0.005}}},
			{"id": "empty", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [18, 7]}
		]})";
}

const lab::ItemView &item(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return view.items.front();
}

} // namespace

TEST_CASE("D31's curve: a liquid's absorbance across its path at the middle of what it holds, its peak, its lightness (Stage 288)") {
	auto l = open(blue_bench());
	const lab::LabView view = l->view();
	const lab::ItemView &blue = item(view, "blue"), &water = item(view, "water"), &empty = item(view, "empty");
	CHECK_MESSAGE(curve_faults(blue).empty(), curve_faults(blue));
	CHECK(blue.peak_nm > 750); // copper(II)'s band: its most in the near infrared, red taken out
	CHECK(blue.peak_a > 0.01);
	CHECK(blue.lightness < 99.0);
	CHECK(curve_faults(water).empty());
	CHECK(water.peak_nm > 700); // water's own band in the red (about 0.08 across a beaker)
	CHECK(water.peak_a < 0.2);
	CHECK(water.lightness > 99.0);
	CHECK(empty.spectrum.empty()); // no liquid, no curve
	// its self-test: a path a centimetre off, a peak a nanometre off, each found
	CHECK_FALSE(curve_faults(blue, 1.0).empty());
	CHECK_FALSE(curve_faults(blue, 0.0, 1).empty());
}

TEST_CASE("D31's curve on every bench: each vessel's liquid as worked out by hand (Stage 288)") {
	int curves = 0, by_hand = 0;
	std::string faults;
	for (const std::string &path : benches()) {
		std::string why;
		auto l = lab::Lab::open(read(path), why);
		if (l == nullptr) {
			continue; // (a bench of a table of its own: opened by its experiment's tests)
		}
		const lab::LabView view = l->view();
		for (const lab::ItemView &v : view.items) {
			if (v.spectrum.empty()) {
				continue;
			}
			++curves;
			if (v.spectrum.size() != static_cast<size_t>(optics::COUNT) || !(v.path_cm > 0.0) || v.lightness < 0.0 || v.lightness > 100.0 + 1e-9 ||
					*std::max_element(v.spectrum.begin(), v.spectrum.end()) != v.peak_a || v.spectrum[static_cast<size_t>(v.peak_nm - optics::FIRST_NM)] != v.peak_a) {
				faults += path + ": " + v.id + "'s curve, peak or lightness; ";
			}
			if (plain(v)) {
				++by_hand;
				const std::string f = curve_faults(v);
				faults += f.empty() ? std::string() : path + ": " + f;
			}
		}
	}
	CHECK_MESSAGE(faults.empty(), faults);
	CHECK(curves > 20);
	CHECK(by_hand > 10);
}

namespace {

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string pour_bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "seed": 9,
		"items": [
			{"id": "water", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 7],
				"contents": {"water": {"g": 100}}},
			{"id": "blue", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [14, 7],
				"contents": {"water": {"g": 100}, "copper_sulfate_aq": {"mol": 0.05}}}
		]})";
}

} // namespace

TEST_CASE("D31's quantities: a monitor on a liquid's lightness rings as a colour comes; the notebook records its absorbance at a wavelength (Stage 288)") {
	auto l = open(pour_bench());
	const lab::LabView start = l->view(); // (held: an item's view is read by reference)
	const lab::ItemView &w0 = item(start, "water");
	const std::vector<lab::Quantity> qs = lab::quantities_of(w0);
	const auto has = [&](const std::string &what) {
		return std::any_of(qs.begin(), qs.end(), [&](const lab::Quantity &q) { return q.what == what; });
	};
	CHECK(has("lightness"));
	CHECK(has("absorbance_at"));
	CHECK(lab::label(start, lab::Quantity{ "water", "absorbance_at", "600" }) == "water: absorbance at 600 nm");
	std::string why;
	CHECK_FALSE(lab::valid(*w0.table, lab::Quantity{ "water", "absorbance_at", "900" }, why));
	CHECK(why.find("380 to 780") != std::string::npos);
	must(*l, R"({"do": "part", "kind": "monitor", "at": [0, 0]})");
	must(*l, R"({"do": "part", "kind": "alarm", "at": [1, 0]})");
	must(*l, R"({"do": "wire", "from": "monitor1", "to": "alarm1"})");
	must(*l, R"({"do": "set", "part": "monitor1", "item": "water", "what": "lightness", "compare": "below", "value": 95})");
	must(*l, R"({"do": "record", "item": "water", "what": "absorbance_at", "measure": "780", "label": "A780, before"})");
	must(*l, R"({"do": "wait", "seconds": 5})");
	CHECK(l->view().ringing.empty()); // water: L* over 99
	must(*l, R"({"do": "pour", "from": "blue", "to": "water", "ml": 60})");
	must(*l, R"({"do": "wait", "seconds": 30})");
	const lab::LabView poured = l->view();
	const lab::ItemView &w1 = item(poured, "water");
	CHECK(w1.lightness < 95.0);
	const std::vector<std::string> &ringing = poured.ringing;
	CHECK(std::find(ringing.begin(), ringing.end(), "alarm1") != ringing.end());
	must(*l, R"({"do": "record", "item": "water", "what": "absorbance_at", "measure": "780", "label": "A780, after"})");
	const std::vector<lab::NoteEntry> notes = l->view().notebook;
	REQUIRE(notes.size() >= 2);
	const lab::NoteEntry &before = notes[notes.size() - 2], &after = notes.back();
	CHECK(before.quantity.measure == "780");
	CHECK(after.value > before.value + 0.1); // copper(II)'s band, a jump on a curve
	CHECK(after.value == doctest::Approx(w1.spectrum.back()).epsilon(0.002)); // to the colorimeter's 0.001
}

TEST_CASE("D31's readout: a liquid's curve and its peak's words drawn under its colour, in the tree's value and said once its colour has settled (Stage 288)") {
	CHECK(lab::peak_words(510, 0.4234) == "absorbs most at 510 nm, absorbance 0.42");
	CHECK(lab::peak_words(510, 0.005) == "absorbs little");
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(std::string(CHEM_REPO_ROOT) + "/data/benches/beer.json"), why); // (its bench alone: no tutorial's predictions in the readout's place)
	REQUIRE_MESSAGE(ui != nullptr, why);
	struct {
		lab::Ui *ui;
		void frames(int n) {
			for (int i = 0; i < n; ++i) {
				ui->frame(1.0 / 30.0);
			}
		}
	} p{ ui.get() };
	p.frames(2);
	const lab::LabView view = p.ui->lab().view();
	int read = 0;
	std::string faults;
	for (const lab::ItemView &v : view.items) {
		float x = 0, y = 0;
		if (v.kind != "vessel" || v.place != "bench" || v.spectrum.empty() || !p.ui->locate("item:" + v.id, x, y)) {
			continue;
		}
		p.ui->pointer(x, y, false);
		lab::Ui::ColourRead got;
		for (int f = 0; f < 400; ++f) {
			p.frames(1);
			(void)p.ui->optics(); // (as a host does each frame)
			if ((got = p.ui->colour_read()).settled && got.item == v.id) {
				break;
			}
		}
		if (!got.settled) {
			faults += v.id + ": its colour never settled; ";
			continue;
		}
		++read;
		const std::string words = lab::peak_words(v.peak_nm, v.peak_a);
		const lab::DrawList &list = p.ui->draw();
		if (list.text.find(words) == std::string::npos) {
			std::string drawn = list.text;
			std::replace(drawn.begin(), drawn.end(), '\0', '|');
			const size_t at = drawn.find("colour:");
			faults += v.id + ": \"" + words + "\" not drawn (" + (at == std::string::npos ? std::string("no colour line") : drawn.substr(at, 200)) + "); ";
		}
		bool told = false;
		for (const lab::a11y::Element &e : p.ui->elements()) {
			told = told || (e.name == "item:" + v.id && e.value.size() >= words.size() && e.value.compare(e.value.size() - words.size(), words.size(), words) == 0);
		}
		faults += told ? std::string() : v.id + ": its value does not end with its peak; ";
	}
	CHECK_MESSAGE(faults.empty(), faults);
	CHECK(read >= 3);
}

TEST_CASE("D31's keys way: the fizz experiment played to its end by keys alone at a person's pace; its self-test: a pointer pressed in it is found (Stage 288)") {
	const std::string bench = read(std::string(CHEM_REPO_ROOT) + "/data/benches/fizz.json"), tutorial = read(std::string(CHEM_REPO_ROOT) + "/data/tutorials/fizz.json");
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	int played = 0;
	CHECK_MESSAGE(lab::play_by_keys(*p, 21600.0, why, &played), why);
	CHECK(p->tutorial().state == lab::TutorialView::Complete);
	CHECK(played == 3);
	CHECK(p->ui->pointer_presses() == 0);
	// its self-test: a press of the pointer's, as a twin that clicked would make
	std::unique_ptr<lab::Pupil> q = lab::Pupil::open(bench, tutorial, true, why);
	REQUIRE(q != nullptr);
	q->ui->pointer(5.0f, 5.0f, true);
	q->ui->pointer(5.0f, 5.0f, false);
	CHECK_FALSE(lab::play_by_keys(*q, 21600.0, why));
	CHECK(why.find("a pointer pressed in the keys way") != std::string::npos);
}

// what the keys way found on the screen (GAME_SPEC §13.18, its fourth part), each on the bench it was found on
namespace {

std::unique_ptr<lab::Ui> bench_alone(const std::string &name) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read(std::string(CHEM_REPO_ROOT) + "/data/benches/" + name + ".json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int i = 0; i < 2; ++i) {
		ui->frame(1.0 / 30.0);
	}
	return ui;
}

// the demo with its tutorial, as the keys way opens it (its supplies in the cabinet), not strict
std::unique_ptr<lab::Pupil> demo_pupil() {
	std::string why;
	std::unique_ptr<lab::Pupil> p = lab::Pupil::open(read(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json"), read(std::string(CHEM_REPO_ROOT) + "/data/tutorials/demo.json"), false, why);
	REQUIRE_MESSAGE(p != nullptr, why);
	p->frames(2);
	return p;
}

// what the hand holds ("" nothing)
std::string held(lab::Ui &ui) {
	for (const lab::a11y::Element &e : ui.elements()) {
		if ((e.state & lab::a11y::Held) != 0) {
			return e.name;
		}
	}
	return std::string();
}

} // namespace

TEST_CASE("D31's keys way, the screen's part: the cabinet scrolled by its arrows, its region no neighbour; Tab past a field with a hand full; a thin item by its square; glass tubing's fine point (Stage 288)") {
	SUBCASE("the cabinet: Left from the acid is the jar beside it, not the cabinet round them; Down past its last row in sight scrolls it") {
		std::unique_ptr<lab::Pupil> p = demo_pupil();
		lab::Ui *ui = p->ui.get();
		ui->focus("item:acid");
		ui->key(lab::Ui::KeyLeft);
		CHECK(ui->focused() == "item:jar");
		bool scrolled = false;
		for (int k = 0; k < 40 && !scrolled; ++k) {
			std::vector<std::string> before;
			for (const lab::a11y::Element &e : ui->elements()) {
				before.push_back(e.group == "cabinet" ? e.name : std::string());
			}
			ui->key(lab::Ui::KeyDown);
			CHECK(ui->focused() != "cabinet");
			std::vector<std::string> after;
			for (const lab::a11y::Element &e : ui->elements()) {
				after.push_back(e.group == "cabinet" ? e.name : std::string());
			}
			scrolled = after != before;
		}
		CHECK(scrolled);
	}
	SUBCASE("a hand full: Tab over the cabinet's search field does not put down what it holds") {
		std::unique_ptr<lab::Pupil> p = demo_pupil();
		lab::Ui *ui = p->ui.get();
		ui->focus("item:flask");
		ui->key(lab::Ui::KeyEnter); // taken up
		REQUIRE(held(*ui) == "item:flask");
		bool passed = false;
		for (int k = 0; k < 40 && !passed; ++k) {
			ui->key(lab::Ui::KeyTab);
			passed = ui->focused() == "search:supplies";
		}
		CHECK(passed);
		CHECK(held(*ui) == "item:flask");
	}
	SUBCASE("a burette 3 px wide at its square's edge: its square stands for it, Enter there takes it up") {
		std::unique_ptr<lab::Ui> ui = bench_alone("redox_titration");
		ui->focus("square:9,23");
		CHECK(ui->focus_means() == "item:burette1");
		ui->key(lab::Ui::KeyEnter);
		CHECK(held(*ui) == "item:burette1"); // (taken up by Enter on its square)
	}
	SUBCASE("glass tubing laid: the arrows move its point a quarter of a square, said in cm; Enter lays it there") {
		std::unique_ptr<lab::Ui> ui = bench_alone("siphon");
		REQUIRE(ui->press("tubing:new"));
		ui->focus("square:23,12"); // (over the bench's air)
		ui->key(lab::Ui::KeyRight);
		const std::string a = ui->focus_means();
		REQUIRE(a.rfind("tubing-point:", 0) == 0);
		ui->key(lab::Ui::KeyRight);
		const std::string b = ui->focus_means();
		const double step = std::atof(b.c_str() + 13) - std::atof(a.c_str() + 13);
		CHECK(step > 0.5);
		CHECK(step < 1.5); // (a quarter of a square: some 0.85 cm)
		CHECK(ui->take_spoken().find("cm across") != std::string::npos);
	}
	SUBCASE("glass tubing laid in a vessel's hollow: the arrows move its point an eighth of a square, on the bench's centimetres (Stage 265)") {
		std::unique_ptr<lab::Ui> ui = bench_alone("siphon");
		REQUIRE(ui->press("tubing:new"));
		ui->focus("square:23,26"); // (in the higher beaker)
		ui->key(lab::Ui::KeyRight);
		const std::string a = ui->focus_means();
		REQUIRE(a.rfind("tubing-point:", 0) == 0);
		ui->key(lab::Ui::KeyDown);
		const std::string b = ui->focus_means();
		const double z_a = std::atof(a.c_str() + a.find(',') + 1), z_b = std::atof(b.c_str() + b.find(',') + 1);
		CHECK(z_a - z_b == doctest::Approx(0.425).epsilon(0.05)); // (an eighth of 3.4 cm)
		CHECK(std::fabs(z_b / 0.425 - std::round(z_b / 0.425)) < 0.05); // (on the bench's eighths, the floor's line no offset)
	}
}
