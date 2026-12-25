// A calorimeter's constant and a metal's specific heat (GAME_SPEC §13.7, Stage 111; docs/CURRICULUM.md, experiment 21):
// the foam cup's constant by warm and cold water, then an unknown metal lump heated in a boiling bath and dropped into
// the cup; played through the screen with its own gestures, strict and free and at a person's pace, its report held to
// what was measured.
#include "lab/converge.hpp"
#include "lab/instruments.hpp"
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <cstdio>
#include <memory>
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

// (Stage 712) The guide holds a liquid trace against the larger of its cell's matter and the liquid its room would hold:
// at "Speed up time" dew forming in the empty cylinder cut every step under 0.1 s at 100x. Ten lab seconds from there, at
// the 10x and the 100x step's cap: the 100x run takes fewer steps than the 10x run's cap allows, and the cylinder's water
// agrees within the balance's readability (0.01 g; 10x 0.75 mg, 100x 0.47 mg, as before Stage 692).
TEST_CASE("experiment specific_heat: at Speed up time, dew in the empty cylinder no longer cuts 100x's steps, and its water agrees with 10x's (Stage 712)") {
	Pupil p("data/benches/specific_heat.json", "data/tutorials/specific_heat.json");
	p.last_step = 10; // follow_through ends once step 11 (from 1) has passed: the current step is then "Speed up time"
	std::string why;
	REQUIRE_MESSAGE(lab::follow_through(p, 1800, why), why);
	REQUIRE(p.tutorial().step == 11);
	REQUIRE(p.tutorial().title == "Speed up time");
	int64_t steps[2] = {0, 0};
	double grams[2] = {0.0, 0.0};
	const double speeds[2] = {10.0, 100.0};
	for (int k = 0; k < 2; ++k) {
		std::unique_ptr<lab::Lab> copy = p.ui->lab().copy();
		REQUIRE_MESSAGE(copy != nullptr, "the copy did not load");
		const int64_t want = 10 * lab::TICKS_PER_SECOND, cap = static_cast<int64_t>(speeds[k] * static_cast<double>(lab::STEP_TICKS));
		lab::Lab::RunOptions o;
		o.longest = cap;
		o.whole = false;
		o.most_steps = 1;
		int64_t done = 0;
		while (done < want) {
			int64_t ran = 0;
			REQUIRE_MESSAGE(copy->run(want - done, why, o, &ran), why);
			REQUIRE(ran > 0);
			done += ran;
			++steps[k];
		}
		const lab::ConvergeReadings read = lab::converge_readings(copy->view());
		const auto it = read.find("cylinder water l g");
		REQUIRE(it != read.end());
		grams[k] = it->second.value;
	}
	MESSAGE("10x: " << steps[0] << " steps, the cylinder's liquid water " << grams[0] << " g; 100x: " << steps[1] << " steps, " << grams[1] << " g");
	CHECK(std::abs(grams[0] - grams[1]) < lab::instruments::Balance{}.readability_g);
	CHECK(steps[1] < steps[0]);
}
