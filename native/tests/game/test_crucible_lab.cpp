// Magnesium burned in a crucible (GAME_SPEC §13, the crucible; §7; Stage 111): a porcelain crucible and its lid over a
// gas burner, magnesium ribbon in it burning to its oxide where air reaches it and to its nitride where it does not.
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// a crucible of 0.25 g of magnesium ribbon (its area as 3900 grains: spheres of three times its 0.15 mm), its lid, a
// burner, a balance
std::string bench() {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "crucible", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [12, 7],
				"contents": {"magnesium": {"g": 0.25, "particles": 3900}}},
			{"id": "lid", "kind": "stopper", "lid_mm": 52, "bore_mm": 10, "bore_length_mm": 3, "wall": "porcelain", "wall_g": 8, "hold_n": 0.08, "at": [18, 13]},
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25},
			{"id": "scale", "kind": "balance", "model": "top_loading", "at": [1, 12]}
		]})";
}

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

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double mol_in(const lab::ItemView &v, const char *species) {
	double m = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		m += s.species == species ? s.mol : 0.0;
	}
	return m;
}

void report(const lab::Lab &l, const char *when) {
	const lab::ItemView c = item(l, "crucible");
	std::printf("%-26s %7.1f C (floor %7.1f C)  Mg %.5f  MgO %.5f  Mg3N2 %.6f  O2 %.2e mol\n", when, c.celsius, c.wall_c.empty() ? 0.0 : c.wall_c[0], mol_in(c, "magnesium"), mol_in(c, "magnesium_oxide"),
			mol_in(c, "magnesium_nitride"), mol_in(c, "oxygen"));
}

} // namespace

TEST_CASE("probe: magnesium in a crucible over a burner, its lid on, lifted now and then (scratch)" * doctest::skip()) {
	const bool lift = std::getenv("PROBE_LIFT") != nullptr;
	auto l = open(bench());
	must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "crucible"})");
	must(*l, R"({"do": "valve", "burner": "burner", "to": 1.0})");
	for (int minute = 1; minute <= 15; ++minute) {
		for (int k = 0; k < 6; ++k) {
			if (lift && k == 0 && minute > 2) {
				must(*l, R"({"do": "detach", "item": "lid"})");
				run(*l, 5.0);
				must(*l, R"({"do": "attach", "item": "lid", "to": "crucible"})");
				run(*l, 5.0);
			} else {
				run(*l, 10.0);
			}
		}
		char when[32];
		std::snprintf(when, sizeof when, "%d min", minute);
		report(*l, when);
	}
}

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

void type_report(pupil::Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		if (!p.ui->tutorial()->report()[k].choices.empty()) {
			continue;
		}
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed[k]);
		p.type(number);
	}
}

} // namespace

TEST_CASE("experiment magnesium_oxide: followed with its own gestures, strict, the crucible's gain gives Mg : O one to one, and the report holds (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json");
	pupil::follow_through(p, 3600);
	completed(p);
	std::vector<double> grams;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		}
	}
	REQUIRE(grams.size() >= 3);
	const double mg = grams[1] - grams[0], o = grams[2] - grams[1], ratio = (mg / 24.305) / (o / 15.999);
	MESSAGE("magnesium " << mg << " g, oxygen " << o << " g: Mg : O " << ratio);
	CHECK(ratio == doctest::Approx(1.0).epsilon(0.05));
	type_report(p, { mg, o, ratio });
	p.click("report:3:0"); // MgO
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
}

TEST_CASE("experiment magnesium_oxide: played as a person plays it, strict, it completes (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment magnesium_oxide: followed with its own gestures, free, it completes (Stage 111)") {
	pupil::Pupil p("data/benches/magnesium_oxide.json", "data/tutorials/magnesium_oxide.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
