// Alum and the copper-ammonia salt (GAME_SPEC §9, §10, §13.7, Stage 130; docs/CURRICULUM.md, experiment 51): potassium
// alum made from aluminium foil, tetraamminecopper(II) sulfate brought out of its solution by ethanol; each filtered on a
// sintered crucible, washed with ethanol, dried by the air its suction flask's pump draws through it, and weighed.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {

void completed(pupil::Pupil &p) {
	REQUIRE(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

// what the balance read, as the notebook has it: the empty crucible, then the crucible with its crystals
std::vector<double> readings(pupil::Pupil &p) {
	std::vector<double> grams;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.item == "scale" && e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		}
	}
	return grams;
}

void type_report(pupil::Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.6g", typed[k]);
		p.type(number);
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
}

} // namespace

TEST_CASE("a drained cake on its suction flask dries by the room's air the pump draws through it; off the flask, by its mouth's diffusion alone (Stage 130)") {
	// two crucibles of the same crystals wet with ethanol, one on its suction flask: Darcy's law through the frit at the
	// pump's 0.85 bar, water's 3 mL/min/cm2/bar scaled by water's viscosity over air's, some 1.8 L of air a minute
	const auto bench = R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "on", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [3, 1],
				"contents": {"potassium_alum": {"g": 2.0, "particles": 2000}, "ethanol": {"g": 1.0}}},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [3, 8]},
			{"id": "off", "kind": "vessel", "glassware": "filter_crucible", "volume_ml": 30, "wall": "glass", "wall_g": 25, "at": [12, 8],
				"contents": {"potassium_alum": {"g": 2.0, "particles": 2000}, "ethanol": {"g": 1.0}}}
		]})";
	std::string why;
	auto l = lab::Lab::open(bench, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "attach", "item": "on", "to": "flask"})", why), why);
	REQUIRE_MESSAGE(l->advance(20 * 60 * 60, why), why); // 20 minutes
	REQUIRE(!l->failed());
	double on = 0.0, off = 0.0;
	for (const lab::ItemView &i : l->view().items) {
		if (i.id == "on" || i.id == "off") {
			(i.id == "on" ? on : off) = lab::grams(i, "ethanol");
		}
	}
	MESSAGE("after 20 minutes: " << on << " g of ethanol left on the flask, " << off << " g off it");
	CHECK(on < 0.5);
	CHECK(off > 0.9);
	CHECK(l->view().conserved);
}

TEST_CASE("acid poured on hot aluminate in portions brings the hydroxide down and takes it up again, every invariant held (Stage 130)") {
	// (the fast equilibria through traces alone took over 1,024 rounds a step: P1 stopped the lab; acid on aluminate is
	// its own equilibrium)
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/benches/alum.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : { R"({"do": "pour", "from": "base", "to": "beaker", "ml": 25})", R"({"do": "stir", "vessel": "beaker", "on": true})", R"({"do": "wait", "seconds": 900})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	for (int k = 0; k < 4; ++k) {
		REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "acid", "to": "beaker", "ml": 4})", why), why);
		REQUIRE_MESSAGE(l->command(R"({"do": "wait", "seconds": 20})", why), why);
		REQUIRE(!l->failed());
	}
	CHECK(l->view().conserved);
}

TEST_CASE("experiment alum: followed with its own gestures, strict, the foil makes alum, most of it collected, and the report holds (Stage 130)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json");
	pupil::follow_through(p, 20000);
	completed(p);
	const std::vector<double> grams = readings(p);
	REQUIRE(grams.size() >= 2);
	const double alum = grams.back() - grams.front();
	MESSAGE("alum collected: " << alum << " g (the crucible holds " << p.grams("crucible", "potassium_alum") << " g), " << 100.0 * alum / 8.791 << " % of 8.791 g");
	CHECK(p.grams("crucible", "potassium_alum") > 0.8 * 8.791);
	CHECK(alum > p.grams("crucible", "potassium_alum") - 0.01); // dry: the balance weighs the alum, and the liquor's salts dried on it
	CHECK(alum < p.grams("crucible", "potassium_alum") + 0.15);
	type_report(p, { alum, 100.0 * alum / 8.791 });
}

TEST_CASE("experiment alum: played as a person plays it, strict, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json");
	pupil::play_as_person(p, 20000);
	completed(p);
}

TEST_CASE("experiment alum: followed with its own gestures, free, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/alum.json", "data/tutorials/alum.json", false);
	pupil::follow_through(p, 20000);
	completed(p);
}

TEST_CASE("experiment ammine: followed with its own gestures, strict, ethanol brings the salt out, most of it collected, and the report holds (Stage 130)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	pupil::follow_through(p, 20000);
	completed(p);
	const std::vector<double> grams = readings(p);
	REQUIRE(grams.size() >= 2);
	const double salt = grams.back() - grams.front();
	MESSAGE("the ammine salt collected: " << salt << " g (the crucible holds " << p.grams("crucible", "tetraamminecopper_sulfate") << " g), " << 100.0 * salt / 2.4605 << " % of 2.4605 g");
	CHECK(p.grams("crucible", "tetraamminecopper_sulfate") > 0.8 * 2.4605);
	CHECK(salt > p.grams("crucible", "tetraamminecopper_sulfate") - 0.005);
	CHECK(salt < p.grams("crucible", "tetraamminecopper_sulfate") + 0.05);
	type_report(p, { salt, 100.0 * salt / 2.4605 });
}

TEST_CASE("experiment ammine: played as a person plays it, strict, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json");
	pupil::play_as_person(p, 20000);
	completed(p);
}

TEST_CASE("experiment ammine: followed with its own gestures, free, it completes (Stage 130)") {
	pupil::Pupil p("data/benches/ammine.json", "data/tutorials/ammine.json", false);
	pupil::follow_through(p, 20000);
	completed(p);
}
