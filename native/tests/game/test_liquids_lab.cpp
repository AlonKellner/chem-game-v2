// Other liquids in the lab (GAME_SPEC §13.7, Stage 108): the experiments mixtures (ethanol and its mixtures with water
// boiled in a water bath, against Raoult's law) and dumas (a volatile unknown's molar mass), each played through the
// screen with its own gestures, strict and free and at a person's pace, and its report held to what was measured.
#include "lab/notebook.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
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

// each step's gestures played and the lab waited on, to the step titled `title` (not played)
void follow_to(Pupil &p, const std::string &title) {
	for (int guard = 0; guard < 100 && p.tutorial().state == TutorialView::Running && p.tutorial().title != title; ++guard) {
		const int at = p.tutorial().step;
		for (const lab::TutorialGesture &g : p.ui->tutorial()->gestures()) {
			p.play(g);
		}
		for (int f = 0; f < 36000 && p.tutorial().step == at; ++f) {
			p.ui->frame(f < 600 ? 1.0 / 60.0 : 1.0);
		}
		REQUIRE_MESSAGE(p.tutorial().step != at, "stuck at " << p.tutorial().title);
	}
	REQUIRE(p.tutorial().title == title);
}

double celsius_of(Pupil &p, const std::string &id) {
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		if (v.id == id) {
			return v.celsius;
		}
	}
	FAIL("no " << id);
	return 0.0;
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

TEST_CASE("experiment mixtures: followed with its own gestures, strict, each tube boils at its measured boiling point, far below Raoult's, and the report holds (Stage 108)") {
	Pupil p("data/benches/mixtures.json", "data/tutorials/mixtures.json");
	// each one's boiling point read as a student reads it off its plot: where it holds, warm (sampled every 20 s of the
	// lab's clock, the first reading over 50 C that moved less than 0.3 K since the last)
	follow_to(p, "The ethanol boils");
	const std::string tubes[] = { "ethanol", "half", "fifth" };
	double at[3] = { 0.0, 0.0, 0.0 }, last[3] = { 0.0, 0.0, 0.0 };
	double next = static_cast<double>(p.ui->lab().view().ticks) / 6.0e7;
	for (int f = 0; f < 60 * 60 * 20 && (at[0] == 0.0 || at[1] == 0.0 || at[2] == 0.0); ++f) {
		p.ui->frame(1.0 / 60.0);
		const double now = static_cast<double>(p.ui->lab().view().ticks) / 6.0e7;
		if (now < next) {
			continue;
		}
		next = now + 20.0;
		for (int k = 0; k < 3; ++k) {
			const double t = celsius_of(p, tubes[k]);
			if (at[k] == 0.0 && t > 50.0 && std::fabs(t - last[k]) < 0.3) {
				at[k] = t;
			}
			last[k] = t;
		}
	}
	const double ethanol = at[0], half = at[1], fifth = at[2];
	MESSAGE("boiling: ethanol " << ethanol << " C, the 50 % mixture " << half << " C, the 20 % mixture " << fifth << " C (measured 78.3, 81.8, 86.6; Raoult 78.3, 92.0, 97.4)");
	CHECK(ethanol == doctest::Approx(78.3).epsilon(1.0 / 78.3));
	CHECK(half == doctest::Approx(81.8).epsilon(1.5 / 81.8));
	CHECK(fifth == doctest::Approx(86.6).epsilon(1.5 / 86.6));
	pupil::follow_through(p, 600);
	completed(p);
	report(p, { ethanol, half, fifth });
	p.click("report:3:0"); // richer in ethanol
	p.click("report:4:0"); // lower than Raoult's
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment mixtures: played as a person plays it, strict, it completes (Stage 108)") {
	Pupil p("data/benches/mixtures.json", "data/tutorials/mixtures.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment mixtures: followed with its own gestures, free, it completes (Stage 108)") {
	Pupil p("data/benches/mixtures.json", "data/tutorials/mixtures.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}

TEST_CASE("experiment dumas: followed with its own gestures, strict, the tube's gain gives the unknown's molar mass, and the report holds (Stage 108)") {
	Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json");
	if (std::getenv("TRACE_DUMAS") != nullptr) {
		const auto gas = [&] {
			for (const lab::ItemView &v : p.ui->lab().view().items) {
				if (v.id == "flask") {
					std::string out;
					for (const lab::SubstanceView &c : v.contents) {
						if (c.phase == 'g' || c.phase == 'l') {
							char b[96];
							std::snprintf(b, sizeof b, "%s(%c) %.3g mol  ", c.species.c_str(), c.phase, c.mol);
							out += b;
						}
					}
					double bath = 0.0, water = 0.0;
					for (const lab::ItemView &b : p.ui->lab().view().items) {
						if (b.id == "bath") {
							bath = b.celsius;
							for (const lab::SubstanceView &c : b.contents) {
								water += c.species == "water" ? c.g : 0.0;
							}
						}
					}
					std::printf("%7.0f s  %-28s %6.2f C (bath %6.2f C, %5.1f g)  %s\n", static_cast<double>(p.ui->lab().view().ticks) / 6.0e7, p.tutorial().title.c_str(), v.celsius, bath, water,
							out.c_str());
				}
			}
		};
		for (const char *const step : { "Speed up time", "Until the liquid has gone", "At the bath's temperature", "The vapour's temperature", "Out of the bath", "Cooled", "Weigh it again" }) {
			follow_to(p, step);
			gas();
		}
	}
	pupil::follow_through(p, 1800);
	completed(p);
	// the notebook: the dry tube's mass, the bath's temperature, the full tube's mass
	std::vector<double> grams;
	double bath = 0.0;
	for (const lab::NoteEntry &e : p.ui->lab().view().notebook) {
		if (e.quantity.what == "reads_g") {
			grams.push_back(e.value);
		} else if (e.quantity.what == "celsius") {
			bath = e.value;
		}
	}
	REQUIRE(grams.size() >= 2);
	double flask_m3 = 0.0; // what its label states: its volume under its stopper
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		if (v.id == "flask") {
			flask_m3 = v.volume_ml * 1e-6;
		}
	}
	MESSAGE("the flask's volume " << flask_m3 * 1e6 << " mL");
	{
		// (what the weighing weighed, and when: for a look at what a change to the kernel moves)
		std::string holds;
		for (const lab::ItemView &v : p.ui->lab().view().items) {
			if (v.id == "flask") {
				for (const lab::SubstanceView &c : v.contents) {
					if (c.phase == 'g' || c.phase == 'l') {
						char b[96];
						std::snprintf(b, sizeof b, " %s(%c) %.5g mol", c.species.c_str(), c.phase, c.mol);
						holds += b;
					}
				}
			}
		}
		MESSAGE("at " << static_cast<double>(p.ui->lab().view().ticks) / 6.0e7 << " s the flask holds" << holds);
	}
	const double m = grams.back() - grams.front(), t = bath + 273.15;
	const double molar = m * 8.314462618 * t / (101325.0 * flask_m3);
	MESSAGE("the tube gained " << m * 1000.0 << " mg at " << bath << " C: M " << molar << " g/mol");
	report(p, { molar });
	const bool acetone = molar < 71.0;
	p.click(acetone ? "report:1:0" : "report:1:1");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out")); // (Stage 199) every truth worked out
}

TEST_CASE("experiment dumas: played as a person plays it, strict, it completes (Stage 108)") {
	Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json");
	pupil::play_as_person(p, 1800);
	completed(p);
}

TEST_CASE("experiment dumas: followed with its own gestures, free, it completes (Stage 108)") {
	Pupil p("data/benches/dumas.json", "data/tutorials/dumas.json", false);
	pupil::follow_through(p, 1800);
	completed(p);
}
