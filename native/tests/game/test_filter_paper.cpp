// The filter paper as a thing of its own (GAME_SPEC §13 The filter paper, Stage 1858): a supply of papers, one set in a
// funnel, taken out with the solid on it, poured from and into; a funnel with none lets its solid through.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <optional>
#include <fstream>
#include <sstream>
#include <string>

namespace {

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

std::string refused(lab::Lab &l, const std::string &command) {
	std::string why;
	CHECK_FALSE(l.command(command, why));
	return why;
}

lab::ItemView at(lab::Lab &l, const std::string &id) {
	const lab::LabView view = l.view();
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}

double grams(lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::ItemView v = at(l, id);
	for (const lab::SubstanceView &s : v.contents) {
		if (s.species == species) {
			return s.g;
		}
	}
	return 0.0;
}

// a funnel of `kind` on a flask, a supply of papers, and 1 g of copper oxide in 30 g of water
std::string bench(const std::string &kind) {
	return R"({"format": "chem-bench/2", "grid": [32, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "paper", "kind": "vessel", "glassware": "filter_paper", "volume_ml": 35, "wall": "cellulose", "wall_g": 0.827, "label": "filter paper"},
		{"id": "funnel", "kind": "vessel", "glassware": ")" +
			kind + R"(", "volume_ml": 100, "wall": "glass", "wall_g": 40, "at": [3, 2]},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [10, 7]},
		{"id": "dish", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [22, 7]},
		{"id": "mix", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [16, 7],
			"contents": {"water": {"g": 30}, "copper_oxide": {"g": 1.0, "particles": 700000}}}]})";
}

void pour_mix(lab::Lab &l) {
	must(l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
	must(l, R"({"do": "pour", "from": "mix", "to": "funnel", "all": true})");
	must(l, R"({"do": "tip", "from": "mix", "to": "funnel", "species": "copper_oxide", "all": true})");
}

void conserves(const lab::Lab &l) {
	CHECK(l.view().conserved);
}

} // namespace

TEST_CASE("paper: a supply's paper set in an empty funnel filters as the funnel a bench sets one in does (Stage 1858)") {
	auto placed = open(bench("funnel"));
	auto built = open(bench("filter_funnel"));
	must(*placed, R"({"do": "line", "item": "paper", "in": "funnel"})");
	CHECK(at(*placed, "funnel").glassware == "filter_funnel");
	CHECK(at(*placed, "paper").place == "retired"); // (drawn with its funnel)
	for (lab::Lab *l : { placed.get(), built.get() }) {
		pour_mix(*l);
		must(*l, R"({"do": "wait", "seconds": 600})");
	}
	CHECK(grams(*placed, "flask", "water") == doctest::Approx(grams(*built, "flask", "water")).epsilon(0.005));
	CHECK(grams(*placed, "flask", "water") > 27.0);
	CHECK(grams(*placed, "flask", "copper_oxide") == 0.0);
	// (all of it but what 30 g of water dissolves, 2 ug: as much as the built one's)
	CHECK(grams(*placed, "funnel", "copper_oxide") == doctest::Approx(grams(*built, "funnel", "copper_oxide")).epsilon(1e-9));
	CHECK(grams(*placed, "funnel", "copper_oxide") > 0.99999);
	CHECK(grams(*placed, "mix", "copper_oxide") == 0.0); // (none of it left behind: what is gone is dissolved)
	conserves(*placed);
}

TEST_CASE("paper: taken out of its funnel it is a vessel with the solid on it, wet as it was, and pours it out (Stage 1858)") {
	for (const std::string kind : { "funnel", "filter_funnel" }) {
		CAPTURE(kind);
		auto l = open(bench(kind));
		if (kind == "funnel") {
			must(*l, R"({"do": "line", "item": "paper", "in": "funnel"})");
		}
		pour_mix(*l);
		must(*l, R"({"do": "wait", "seconds": 600})");
		const double water = grams(*l, "funnel", "water"), solid = grams(*l, "funnel", "copper_oxide");
		CHECK(solid > 0.99999);
		must(*l, R"({"do": "unline", "item": "funnel", "at": [6, 12]})");
		CHECK(at(*l, "funnel").glassware == "funnel");
		CHECK(grams(*l, "funnel", "copper_oxide") == 0.0);
		const lab::ItemView paper = at(*l, "paper");
		CHECK(paper.place == "bench");
		CHECK(paper.glassware == "filter_paper");
		CHECK(grams(*l, "paper", "copper_oxide") == doctest::Approx(solid).epsilon(1e-9)); // every grain, at once
		CHECK(grams(*l, "paper", "water") == doctest::Approx(water).epsilon(0.1));
		CHECK(grams(*l, "paper", "water") > 1.0); // its pores' 1.16 mL
		must(*l, R"({"do": "wait", "seconds": 30})");
		CHECK(grams(*l, "paper", "water") > 1.0); // (none of it runs off)
		must(*l, R"({"do": "tip", "from": "paper", "to": "dish", "g": 0.9, "about": true})");
		CHECK(grams(*l, "dish", "copper_oxide") > 0.7);
		CHECK(grams(*l, "dish", "copper_oxide") + grams(*l, "paper", "copper_oxide") == doctest::Approx(solid).epsilon(1e-6));
		must(*l, R"({"do": "wait", "seconds": 5})");
		conserves(*l);
	}
}

TEST_CASE("paper: a used paper goes back in the funnel with what is on it, and another is always there (Stage 1858)") {
	auto l = open(bench("funnel"));
	must(*l, R"({"do": "line", "item": "paper", "in": "funnel"})");
	pour_mix(*l);
	must(*l, R"({"do": "wait", "seconds": 600})");
	const double solid = grams(*l, "funnel", "copper_oxide");
	CHECK(solid > 0.99999);
	must(*l, R"({"do": "unline", "item": "funnel", "at": [6, 12]})");
	must(*l, R"({"do": "take", "supply": "paper", "at": [6, 9]})");
	CHECK(at(*l, "paper2").glassware == "filter_paper");
	must(*l, R"({"do": "line", "item": "paper2", "in": "funnel"})");
	CHECK(grams(*l, "funnel", "copper_oxide") == 0.0);
	must(*l, R"({"do": "unline", "item": "funnel", "at": [6, 9]})");
	must(*l, R"({"do": "line", "item": "paper", "in": "funnel"})");
	CHECK(grams(*l, "funnel", "copper_oxide") == doctest::Approx(solid).epsilon(1e-6));
	CHECK(grams(*l, "paper", "copper_oxide") == 0.0);
	must(*l, R"({"do": "wait", "seconds": 5})");
	conserves(*l);
}

TEST_CASE("paper: a funnel with no paper lets its solid through with its liquid, and says so (Stage 1858)") {
	auto l = open(bench("funnel"));
	pour_mix(*l);
	must(*l, R"({"do": "wait", "seconds": 60})");
	CHECK(grams(*l, "flask", "copper_oxide") == doctest::Approx(1.0).epsilon(0.02));
	CHECK(grams(*l, "flask", "water") > 29.0);
	bool said = false;
	const lab::LabView seen = l->view();
	for (const lab::Notice &n : seen.notices) {
		said = said || n.says.find("no paper in funnel") != std::string::npos;
	}
	CHECK(said);
	conserves(*l);
}

TEST_CASE("paper: a second paper over the first is warned, not refused: it runs half as fast, and the upper one comes out first (Stage 1858)") {
	auto one = open(bench("funnel")), two = open(bench("funnel"));
	must(*one, R"({"do": "line", "item": "paper", "in": "funnel"})");
	must(*two, R"({"do": "line", "item": "paper", "in": "funnel"})");
	must(*two, R"({"do": "take", "supply": "paper", "at": [6, 9]})");
	must(*two, R"({"do": "line", "item": "paper2", "in": "funnel"})");
	bool warned = false;
	const lab::LabView seen = two->view();
	for (const lab::Notice &n : seen.notices) {
		warned = warned || n.says.find("a paper in it already") != std::string::npos;
	}
	CHECK(warned);
	for (lab::Lab *l : { one.get(), two.get() }) {
		must(*l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
		must(*l, R"({"do": "pour", "from": "mix", "to": "funnel", "all": true})");
		must(*l, R"({"do": "wait", "seconds": 8})");
	}
	const double fast = grams(*one, "flask", "water"), slow = grams(*two, "flask", "water");
	MESSAGE("in 8 s: " << fast << " g through one paper, " << slow << " g through two");
	CHECK(slow < 0.75 * fast);
	CHECK(slow > 0.35 * fast);
	must(*two, R"({"do": "unline", "item": "funnel", "at": [6, 12]})");
	CHECK(at(*two, "paper2").place == "bench");
	CHECK(at(*two, "funnel").glassware == "filter_funnel");
	must(*two, R"({"do": "unline", "item": "funnel", "at": [6, 9]})");
	CHECK(at(*two, "paper").place == "bench");
	CHECK(at(*two, "funnel").glassware == "funnel");
	CHECK(refused(*two, R"({"do": "unline", "item": "funnel"})").find("no paper") != std::string::npos);
}

TEST_CASE("paper: liquid poured into a paper on its own seeps through it, all but what wets it (Stage 1858)") {
	auto l = open(bench("funnel"));
	must(*l, R"({"do": "take", "supply": "paper", "at": [6, 12]})");
	must(*l, R"({"do": "pour", "from": "mix", "to": "paper", "ml": 20})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	const double early = grams(*l, "paper", "water");
	CHECK(early > 10.0); // (slowly)
	must(*l, R"({"do": "wait", "seconds": 1200})");
	const double late = grams(*l, "paper", "water");
	MESSAGE("20 mL in the paper: " << early << " g after 2 s, " << late << " g after 20 min");
	CHECK(late < 2.0);
	conserves(*l);
}

TEST_CASE("paper: taken out into the hand and then set down, it keeps what wets it and seeps no faster for it (Stage 1858)") {
	// by hand it comes out to Storage and is placed from there, moved within a step: its seep, begun within that step, had no rate
	auto l = open(bench("filter_funnel"));
	pour_mix(*l);
	must(*l, R"({"do": "wait", "seconds": 600})");
	const double wet = grams(*l, "funnel", "water");
	REQUIRE(wet > 1.0);
	must(*l, R"({"do": "unline", "item": "funnel"})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(grams(*l, "paper", "water") == doctest::Approx(wet).epsilon(0.1));
	must(*l, R"({"do": "place", "item": "paper", "at": [6, 12]})");
	must(*l, R"({"do": "wait", "seconds": 1})");
	CHECK(grams(*l, "paper", "water") == doctest::Approx(wet).epsilon(0.1));
	must(*l, R"({"do": "detach", "item": "funnel"})");
	const double in_flask = grams(*l, "flask", "water");
	must(*l, R"({"do": "pour", "from": "flask", "to": "paper", "ml": 15})");
	must(*l, R"({"do": "wait", "seconds": 2})");
	CHECK(grams(*l, "paper", "water") > 12.0);
	CHECK(grams(*l, "flask", "water") == doctest::Approx(in_flask - 15.0).epsilon(0.05)); // (and no more than was poured has left the flask)
	conserves(*l);
}

TEST_CASE("paper: a paper in a funnel is in its save, and is weighed with it (Stage 1858)") {
	auto l = open(bench("funnel"));
	must(*l, R"({"do": "line", "item": "paper", "in": "funnel"})");
	pour_mix(*l);
	must(*l, R"({"do": "wait", "seconds": 5})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	for (lab::Lab *each : { l.get(), again.get() }) {
		must(*each, R"({"do": "wait", "seconds": 20})");
		must(*each, R"({"do": "unline", "item": "funnel", "at": [6, 12]})");
		must(*each, R"({"do": "wait", "seconds": 5})");
	}
	CHECK(again->digest() == l->digest());
	CHECK(refused(*l, R"({"do": "line", "item": "dish", "in": "funnel"})").find("no filter paper") != std::string::npos);
	CHECK(refused(*l, R"({"do": "line", "item": "paper", "in": "dish"})").find("goes in a funnel") != std::string::npos);
}

TEST_CASE("measured: a paper is cellulose, 1.337 J/(g K) as Goldberg measured it, and 0.17 W/(m K) as Guerin did (Stage 1858)") {
	auto l = open(bench("funnel"));
	const chem::SpeciesTable &table = *l->view().table;
	const chem::SpeciesId id = table.find("cellulose");
	REQUIRE(table.has(id));
	CHECK(table.species(id).cp / (static_cast<double>(table.molar_mass_ug(id)) * 1e-6) == doctest::Approx(1.337).epsilon(0.002));
	CHECK(table.species(id).conductivity == doctest::Approx(0.17));
}

// ---- by hand, at a person's pace (the mouse outline's test's hand: test_mouse_outline_1808.cpp)

namespace {

struct Hand {
	std::unique_ptr<lab::Ui> ui;
	float x = 960.0f, y = 40.0f;
	void frame(bool down = false, int mods = 0) {
		ui->pointer(x, y, down, mods);
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	void rest(int frames) {
		for (int k = 0; k < frames; ++k) {
			frame();
		}
	}
	void reach(float tx, float ty, double seconds = 0.7) {
		const float ax = x, ay = y;
		const int n = static_cast<int>(std::lround(seconds * 60.0));
		for (int k = 1; k <= n; ++k) {
			const double t = static_cast<double>(k) / n, s = t * t * t * (10.0 - 15.0 * t + 6.0 * t * t);
			x = ax + (tx - ax) * static_cast<float>(s);
			y = ay + (ty - ay) * static_cast<float>(s);
			frame();
		}
		rest(30);
	}
	void reach(const std::string &name) {
		float tx = 0.0f, ty = 0.0f;
		REQUIRE_MESSAGE(ui->locate(name, tx, ty), "no " << name);
		reach(tx, ty);
	}
	void click(int mods = 0) {
		for (int k = 0; k < 5; ++k) {
			frame(true, mods);
		}
		frame(false, mods);
		rest(30);
	}
	lab::ItemView item(const std::string &id) const {
		const lab::LabView v = ui->lab().view();
		for (const lab::ItemView &i : v.items) {
			if (i.id == id) {
				return i;
			}
		}
		FAIL("no item " << id);
		return {};
	}
};

} // namespace

TEST_CASE("paper: at a person's pace, in a puzzle the right button takes the paper out of its funnel into the hand, a click sets it down, another sets it back (Stage 1858)") {
	Hand h;
	std::string why;
	h.ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(h.ui != nullptr, why);
	const auto read = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };
	REQUIRE_MESSAGE(h.ui->experiments(pupil::read("data/experiments.json"), why, read), why);
	REQUIRE_MESSAGE(h.ui->puzzles(pupil::puzzles_from_one(), why, read), why);
	REQUIRE_MESSAGE(h.ui->choose("nothing_takes", why), why);
	h.rest(60);
	// (Stage 1926: its funnel starts bare, a paper beside it: a click takes the paper, a click over the funnel sets it in)
	CHECK(h.item("funnel").glassware == "funnel");
	h.reach("item:paper");
	h.click();
	h.reach("item:funnel");
	h.click();
	REQUIRE(h.item("funnel").glassware == "filter_funnel");
	h.reach("item:funnel");
	float px = 0.0f, py = 0.0f;
	CHECK_MESSAGE(h.ui->locate("hand:plate", px, py), "at rest on the funnel the mouse outline stands");
	h.click(lab::Ui::ModRight);
	CHECK(h.item("funnel").glassware == "funnel");
	CHECK(h.item("paper").glassware == "filter_paper");
	float hx = 0.0f, hy = 0.0f;
	h.reach("square:22,18");
	h.ui->locate("square:22,18", px, py);
	REQUIRE(h.ui->locate("held:paper", hx, hy)); // (taken by the funnel's middle, its stem: the hand has it at the pointer)
	CHECK(std::abs(hx - px) < 80.0f);
	CHECK(std::abs(hy - py) < 80.0f);
	h.click();
	CHECK(h.item("paper").place == "bench");
	CHECK(h.item("paper").col < 26);
	// and back: a click takes it, a click over the funnel sets it in
	h.reach("item:paper");
	h.click();
	h.reach("item:funnel");
	h.click();
	CHECK(h.item("funnel").glassware == "filter_funnel");
	CHECK(h.item("paper").place == "retired");
	CHECK_MESSAGE(!h.ui->locate("item:paper", px, py), "in its funnel it is no thing of its own on the screen");
	CHECK_MESSAGE(h.ui->selected() == "funnel", "chosen: " << h.ui->selected());
}

TEST_CASE("paper: at a person's pace, on any bench a funnel's readout has its button, and the paper it takes out comes to the hand (Stage 1858)") {
	Hand h;
	std::string why;
	h.ui = lab::Ui::open(bench("filter_funnel"), why);
	REQUIRE_MESSAGE(h.ui != nullptr, why);
	h.rest(30);
	h.reach("item:funnel");
	h.click(lab::Ui::ModRight); // (outside a puzzle the right button opens its details)
	h.reach("paper:funnel");
	h.click();
	CHECK(h.item("funnel").glassware == "funnel");
	h.reach("square:12,3");
	h.click();
	CHECK(h.item("paper").place == "bench");
}

TEST_CASE("paper: sand on a funnel's paper is seen in its cone, and none of it down the stem under it (Stage 1858)") {
	// (sand is seen through, a bed of grains: a ray under its floor was read at its floor, as through a beaker's base)
	std::ifstream file(std::string(CHEM_REPO_ROOT) + "/data/puzzles/nothing_takes.json");
	std::stringstream text;
	text << file.rdbuf();
	Hand h;
	std::string why;
	h.ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(h.ui != nullptr, why);
	h.rest(20);
	lab::Lab &l = h.ui->lab();
	must(l, R"({"do": "line", "item": "paper", "in": "funnel"})");
	must(l, R"({"do": "attach", "item": "funnel", "to": "flask"})");
	h.rest(120);
	float x = 0.0f, y = 0.0f;
	REQUIRE(h.ui->locate("item:funnel", x, y)); // (its middle: in its stem, under its cone's foot)
	const auto light = [&](float down) {
		double rgba[4] = { 0.0, 0.0, 0.0, 0.0 };
		lab::optics_pixel(h.ui->optics(), static_cast<int>(x), static_cast<int>(y + down), rgba);
		return rgba[0];
	};
	const double stem = light(40.0f), lower = light(80.0f), cone = light(-14.0f);
	must(l, R"({"do": "tip", "from": "salty", "to": "funnel", "species": "quartz", "all": true})");
	h.rest(120);
	MESSAGE("the stem's light " << stem << ", " << lower << " -> " << light(40.0f) << ", " << light(80.0f) << "; the cone's foot " << cone << " -> " << light(-14.0f));
	CHECK(light(40.0f) == doctest::Approx(stem).epsilon(0.02));
	CHECK(light(80.0f) == doctest::Approx(lower).epsilon(0.02));
	CHECK(light(-14.0f) < 0.95 * cone);
}

TEST_CASE("paper: a funnel without a paper, and a second paper in one, are told on the screen as they happen, the notices' list shut (Stage 1858)") {
	for (const bool second : { false, true }) {
		CAPTURE(second);
		Hand h;
		std::string why;
		h.ui = lab::Ui::open(bench("funnel"), why);
		REQUIRE_MESSAGE(h.ui != nullptr, why);
		h.rest(30);
		lab::Lab &l = h.ui->lab();
		if (second) {
			must(l, R"({"do": "line", "item": "paper", "in": "funnel"})");
			must(l, R"({"do": "take", "supply": "paper", "at": [6, 9]})");
			h.rest(30);
			must(l, R"({"do": "line", "item": "paper2", "in": "funnel"})");
		} else {
			pour_mix(l);
		}
		const std::string words = second ? "a paper in it already" : "no paper in funnel";
		bool read = false;
		for (int k = 0; k < 120 && !read; ++k) {
			h.rest(1);
			read = std::string(h.ui->message()).find(words) != std::string::npos;
		}
		CHECK_MESSAGE(read, "the notice line: " << h.ui->message());
	}
}
