// The heat of burning ethanol (GAME_SPEC §13.7, Stage 124; docs/CURRICULUM.md, experiment 25): a spirit burner weighed,
// heating 100 g of water 20 K warmer under a conical flask, and weighed again; played through the screen with its own
// gestures, strict and free and at a person's pace, its report held to what was measured.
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

// the report's numbers typed (a choice skipped), then checked on the card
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

TEST_CASE("experiment combustion: followed with its own gestures, strict, the burner's loss and the water's warming give ethanol's enthalpy of combustion, and the report holds (Stage 124)") {
	Pupil p("data/benches/combustion.json", "data/tutorials/combustion.json");
	pupil::follow_through(p, 1800);
	completed(p);
	// the notebook: the burner's masses, the water's temperatures
	std::vector<double> grams, celsius;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		} else if (e.quantity.what == "celsius") {
			celsius.push_back(e.value);
		}
	}
	REQUIRE(grams.size() >= 2);
	REQUIRE(celsius.size() >= 2);
	const double burned = grams.front() - grams.back(), warmed = celsius.back() - celsius.front();
	const double heat_kj = 0.4184 * warmed, dh = -heat_kj / (burned / 46.068), share = -100.0 * dh / 1367.0;
	MESSAGE("it burned " << burned << " g; the water " << warmed << " K warmer, " << heat_kj << " kJ: " << dh << " kJ/mol, " << share << " % of the table's");
	CHECK(burned > 0.2);
	CHECK(warmed > 19.0);
	CHECK(share > 5.0);
	CHECK(share < 70.0);
	report(p, { burned, heat_kj, dh, share });
	p.click("report:4:0"); // up past the flask, in the hot gases
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment combustion: played as a person plays it, strict, it completes (Stage 124)") {
	Pupil p("data/benches/combustion.json", "data/tutorials/combustion.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}

TEST_CASE("experiment combustion: followed with its own gestures, free, it completes (Stage 124)") {
	Pupil p("data/benches/combustion.json", "data/tutorials/combustion.json", false);
	pupil::follow_through(p, 1800);
	completed(p);
}
