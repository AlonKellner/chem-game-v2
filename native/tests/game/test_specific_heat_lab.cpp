// A calorimeter's constant and a metal's specific heat (GAME_SPEC §13.7, Stage 111; docs/CURRICULUM.md, experiment 21):
// the foam cup's constant by warm and cold water, then an unknown metal lump heated in a boiling bath and dropped into
// the cup; played through the screen with its own gestures, strict and free and at a person's pace, its report held to
// what was measured.
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cstdio>
#include <string>
#include <vector>

using lab::TutorialView;
using pupil::Pupil;

namespace {

void completed(Pupil &p) {
	REQUIRE(p.tutorial().state == TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	CHECK(p.drawn("Tutorial complete"));
	for (const std::string &r : p.tutorial().results) {
		MESSAGE(r);
	}
}

void report(Pupil &p, const std::vector<double> &typed) {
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

TEST_CASE("experiment specific_heat: followed with its own gestures, strict, the cup's constant and the lump's warming give its specific heat, Dulong and Petit name it, and the report holds (Stage 111)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json");
	pupil::follow_through(p, 1800);
	completed(p);
	// the notebook: the cup's start, the mixture, its water before the lump, its highest; the warm water; the bath; the
	// dish full and empty
	std::vector<double> cup, grams;
	double warm = 0.0, bath = 0.0;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		} else if (e.quantity.what == "celsius" && e.quantity.item == "cup") {
			cup.push_back(e.value);
		} else if (e.quantity.what == "celsius" && e.quantity.item == "cylinder") {
			warm = e.value;
		} else if (e.quantity.what == "celsius" && e.quantity.item == "bath") {
			bath = e.value;
		}
	}
	REQUIRE(cup.size() >= 4);
	REQUIRE(grams.size() >= 2);
	constexpr double C_W = 4.184; // J/g K
	// the cup's constant: 50 g of warm water gave what 50 g of cold and the cup took
	const double mixed = cup[1], constant = (50.0 * C_W * (warm - mixed) - 50.0 * C_W * (mixed - cup[0])) / (mixed - cup[0]);
	const double m = grams[0] - grams[1], rise = cup[3] - cup[2];
	const double c = (100.0 * C_W + constant) * rise / (m * (bath - cup[3]));
	MESSAGE("the cup's constant " << constant << " J/K; the lump " << m << " g, the water from " << cup[2] << " to " << cup[3] << " C, the bath " << bath << " C: c " << c << " J/g K, its molar mass by Dulong and Petit " << 25.0 / c << " g/mol");
	const char *metal = c > 0.7 ? "aluminium" : c > 0.42 ? "iron" : c > 0.25 ? "copper" : "lead";
	report(p, { m, c });
	p.click(std::string(metal) == "aluminium" ? "report:2:0" : std::string(metal) == "iron" ? "report:2:1" : std::string(metal) == "copper" ? "report:2:2" : "report:2:3");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment specific_heat: played as a person plays it, strict, it completes (Stage 111)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}

TEST_CASE("experiment specific_heat: followed with its own gestures, free, it completes (Stage 111)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json", false);
	pupil::follow_through(p, 1800);
	completed(p);
}
