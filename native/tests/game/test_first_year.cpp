// The first year's experiments (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1; Stage 673 on): each played through
// the screen with its own gestures, strict and free, at once and at a person's pace, and its report checked: what a
// student works out from the readings, held to the truth. (Nernst's equation's is in test_circuit_lab.cpp.)
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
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
}

double value_of(Pupil &p, const std::string &expression) {
	double v = 0.0;
	std::string why;
	REQUIRE_MESSAGE(lab::evaluate(expression, p.ui->lab().view(), v, why), why);
	return v;
}

// what the pupil's own readings work out to, for each number of the report, and each within its tolerance of the truth
std::vector<double> worked_out(Pupil &p) {
	std::vector<double> all;
	for (const auto &item : p.ui->tutorial()->report()) {
		if (!item.choices.empty()) {
			all.push_back(std::nan(""));
			continue;
		}
		const double truth = value_of(p, item.truth), mine = value_of(p, item.answer);
		MESSAGE(item.label, ": ", mine, " against ", truth);
		CHECK(std::abs(mine - truth) <= item.tolerance * (item.relative ? std::abs(truth) : 1.0));
		all.push_back(mine);
	}
	return all;
}

// typed on the card, the choices left, and checked
void report(Pupil &p, const std::vector<double> &typed) {
	for (size_t k = 0; k < typed.size(); ++k) {
		if (std::isnan(typed[k])) {
			continue;
		}
		p.click("report:" + std::to_string(k));
		for (int b = 0; b < 20; ++b) {
			p.ui->key(lab::Ui::KeyBackspace);
		}
		char number[32];
		std::snprintf(number, sizeof number, "%.4g", typed[k]);
		p.type(number);
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
}

} // namespace

TEST_CASE("experiment entropy: followed with its own gestures, strict, four last crystals give a heat and an entropy of solution, both positive, and a free energy below nought (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json");
	CHECK(pupil::follow_through(p, 3600) > 40);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	CHECK(mine[1] > 0.0);
	CHECK(mine[2] > 0.0);
	CHECK(mine[3] < 0.0);
	// each beaker just full a little after its solution could have held it: hotter than the one before
	const double t4 = value_of(p, "first(k4.celsius)"), t5 = value_of(p, "first(k5.celsius)"), t6 = value_of(p, "first(k6.celsius)"), t8 = value_of(p, "first(k8.celsius)");
	MESSAGE(t4, " ", t5, " ", t6, " ", t8, " C");
	CHECK(t4 < t5);
	CHECK(t5 < t6);
	CHECK(t6 < t8);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
	CHECK(p.drawn("you predicted 30"));
}

TEST_CASE("experiment entropy: played as a person plays it, strict, it completes (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment entropy: followed with its own gestures, free, it completes (Stage 673)") {
	Pupil p("data/benches/entropy.json", "data/tutorials/entropy.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}

TEST_CASE("experiment solution_heat: the white salt's heat of solution less the blue one's is the hydration's, by Hess's law, from the pupil's own readings (Stage 673)") {
	Pupil p("data/benches/solution_heat.json", "data/tutorials/solution_heat.json");
	pupil::follow_through(p, 1800);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	CHECK(mine[2] == doctest::Approx(mine[0] - mine[1]));
	CHECK(value_of(p, p.ui->tutorial()->report()[2].truth) == doctest::Approx(-64.59 - 14.56));
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment nernst: its report, worked out from the pupil's own voltages, is within its tolerances (Stage 673)") {
	Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	pupil::follow_through(p, 600);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("a strict tutorial: a laid tubing is chosen by a click only in a step that asks for it, and its menu's button is named where it is (Stage 673)") {
	Pupil p("data/benches/nernst.json", "data/tutorials/nernst.json");
	const auto chosen = [&] {
		float x = 0.0f, y = 0.0f;
		REQUIRE(p.ui->locate("tubing:bridge", x, y));
		for (const bool down : { false, true, false }) {
			p.ui->pointer(x, y, down);
			p.ui->frame(1.0 / 60.0);
		}
		return p.ui->locate("tubing:bridge:off", x, y);
	};
	const auto to = [&](int step) {
		for (int guard = 0; guard < 50 && p.tutorial().step < step; ++guard) {
			const int at = p.tutorial().step;
			for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
				p.play(g);
			}
			p.watch([&] { return p.tutorial().step != at; }, 60.0);
		}
		REQUIRE(p.tutorial().step == step);
	};
	to(3); // "Record it": the bridge is laid, and the step asks for the meter alone
	CHECK_FALSE(chosen());
	// its menu's button is found back where it is (name_at, the recorder's): over a clip it stands on too
	const auto found_back = [&] {
		float x = 0.0f, y = 0.0f;
		REQUIRE(p.ui->locate("tubing:bridge:off", x, y));
		return p.ui->name_at(x, y);
	};
	to(4); // "Ten times weaker": it asks for the bridge to be taken off
	CHECK(chosen());
	CHECK(found_back() == "tubing:bridge:off");
	for (const int step : { 6, 8, 10, 12 }) { // each next cell's: in step 11, over the clip on copper2 (the train's run 50899484891)
		CAPTURE(step);
		to(step);
		for (const lab::TutorialGesture &g : std::vector<lab::TutorialGesture>(p.ui->tutorial()->gestures())) {
			p.play(g);
			if (g.what == "tubing:bridge") {
				break;
			}
		}
		CHECK(found_back() == "tubing:bridge:off");
	}
}

TEST_CASE("experiment glassware: followed strict, the burette's and the pipette's errors are within their classes and the pipette's density within 1 % of the meter's (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json");
	pupil::follow_through(p, 3600);
	completed(p);
	const double pipette = value_of(p, "10 - entry(scale.reads_g, 4) / 0.9972");
	const double burette = value_of(p, "(entry(burette.scale_ml, 2) - entry(burette.scale_ml, 1)) - entry(scale.reads_g, 3) / 0.9972");
	MESSAGE("errors, mL: beaker ", value_of(p, "entry(graduated.liquid_ml, 1) - entry(scale.reads_g, 1) / 0.9972"),
			", cylinder ", value_of(p, "entry(cylinder.liquid_ml, 1) - entry(scale.reads_g, 2) / 0.9972"), ", burette ", burette, ", pipette ", pipette);
	MESSAGE("read, mL: beaker ", value_of(p, "entry(graduated.liquid_ml, 1)"), ", cylinder ", value_of(p, "entry(cylinder.liquid_ml, 1)"),
			", burette ", value_of(p, "entry(burette.scale_ml, 1)"), " to ", value_of(p, "entry(burette.scale_ml, 2)"));
	MESSAGE("weighed, g: ", value_of(p, "entry(scale.reads_g, 1)"), " ", value_of(p, "entry(scale.reads_g, 2)"), " ", value_of(p, "entry(scale.reads_g, 3)"), " ",
			value_of(p, "entry(scale.reads_g, 4)"), " ", value_of(p, "entry(scale.reads_g, 5)"), "; meter ", value_of(p, "last(meter.g_cm3)"));
	CHECK(std::abs(burette) <= 0.05);
	CHECK(std::abs(pipette) <= 0.02);
	const double meter = value_of(p, "last(meter.g_cm3)");
	CHECK(std::abs(value_of(p, "entry(scale.reads_g, 5) / 10") - meter) <= 0.01 * meter);
}

TEST_CASE("experiment glassware: played as a person plays it, strict, it completes (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment glassware: followed with its own gestures, free, it completes (Stage 719)") {
	Pupil p("data/benches/glassware.json", "data/tutorials/glassware.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}

namespace {

// Stage 784: MgO's reaction with acid (magnesium_oxide_in_acid) is not in the kernel yet, so the tutorial stops at
// its last step, the second cup's warming. Everything before it is held; what needs the reaction only WARNs.
constexpr int HESS_MGO_LAST_STEP = 8;

void hess_mgo_reached(Pupil &p, bool ran, const std::string &why) {
	CHECK(p.tutorial().step >= HESS_MGO_LAST_STEP);
	CHECK(p.ui->lab().view().conserved);
	// WAITS FOR magnesium_oxide_in_acid: make this REQUIRE_MESSAGE(ran, why) and completed(p)
	WARN_MESSAGE(ran, why);
}

} // namespace

TEST_CASE("experiment hess_mgo: followed with its own gestures, strict, the magnesium's heat for each mole is the tables', and magnesium oxide's and MgO's heat of formation follow (Stage 784)") {
	Pupil p("data/benches/hess_mgo.json", "data/tutorials/hess_mgo.json");
	std::string why;
	const bool ran = lab::follow_through(p, 1800, why);
	hess_mgo_reached(p, ran, why);
	const auto &rows = p.ui->tutorial()->report();
	REQUIRE(rows.size() == 3);
	const double start = value_of(p, "first(mg_cup.celsius)"), top = value_of(p, "most(mg_cup.celsius)");
	const double h1 = value_of(p, rows[0].answer), truth1 = value_of(p, rows[0].truth);
	MESSAGE("cup 1: ", start, " to ", top, " C; dH1 ", h1, " against ", truth1, " kJ/mol");
	CHECK(std::abs(h1 - truth1) <= rows[0].tolerance * std::abs(truth1));
	// WAITS FOR magnesium_oxide_in_acid: worked_out(p) for all three rows, and report(p, mine) within them
	const double mg2 = value_of(p, "mgo_cup.magnesium_ion.mol");
	WARN(mg2 > 0.012);
	if (mg2 > 0.012) {
		const std::vector<double> mine = worked_out(p);
		report(p, mine);
		CHECK(p.drawn("yours is within it"));
	}
}

TEST_CASE("experiment hess_mgo: played as a person plays it, strict, it reaches the magnesium oxide's warming (Stage 784)") {
	Pupil p("data/benches/hess_mgo.json", "data/tutorials/hess_mgo.json");
	std::string why;
	const bool ran = lab::play_as_person(p, 1800, why);
	hess_mgo_reached(p, ran, why);
}

TEST_CASE("experiment hess_mgo: followed with its own gestures, free, it reaches the magnesium oxide's warming (Stage 784)") {
	Pupil p("data/benches/hess_mgo.json", "data/tutorials/hess_mgo.json", false);
	std::string why;
	const bool ran = lab::follow_through(p, 1800, why);
	hess_mgo_reached(p, ran, why);
}
