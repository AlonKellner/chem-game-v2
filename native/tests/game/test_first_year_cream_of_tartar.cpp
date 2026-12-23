// cream of tartar's tests (docs/TDD_927_CREAM_OF_TARTAR.md): played through the screen with its own gestures, strict and
// free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

namespace {

// mol/L of the salt dissolved in a vessel: its hydrogen tartrate, tartrate and tartaric acid
double dissolved(Pupil &p, const std::string &v) {
	return value_of(p, "1000 * (" + v + ".hydrogen_tartrate_ion.mol + " + v + ".tartrate_ion.mol + " + v + ".tartaric_acid_aq.mol) / " + v + ".condensed_ml");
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

} // namespace

TEST_CASE("experiment cream_of_tartar: followed with its own gestures, strict, the three titrations give the common ion's effect and the solubility in 0.100 M potassium chloride (Stage 927)") {
	Pupil p("data/benches/cream_of_tartar.json", "data/tutorials/cream_of_tartar.json");
	// to the end of the fifteen minutes' stirring: what each flask holds then
	const std::string flask[3] = { "in_water", "kcl_a", "kcl_b" }, filtrate[3] = { "filtrate_a", "filtrate_b", "filtrate_c" };
	follow_to(p, "Funnel A on its beaker");
	double stirred[3];
	for (int k = 0; k < 3; ++k) {
		stirred[k] = dissolved(p, flask[k]);
	}
	CHECK(pupil::follow_through(p, 3600) > 20);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 2);
	// the pupil's s in each, from the burette's differences (the first two not the report's: cream_of_tartar_crystals_drawn_up)
	double s[3];
	for (int k = 0; k < 3; ++k) {
		s[k] = 0.0500 * value_of(p, "entry(burette.scale_ml, " + std::to_string(k + 2) + ") - entry(burette.scale_ml, " + std::to_string(k + 1) + ")") / 25.00;
	}
	// the common ion holds it back, more the more there is
	CHECK(s[1] < 0.8 * s[0]);
	CHECK(s[2] < 0.8 * s[1]);
	// saturated by the stirring: a flask left stirring to the end holds what it held after its fifteen minutes
	for (int k = 0; k < 3; ++k) {
		const double later = dissolved(p, flask[k]);
		MESSAGE(flask[k], " after 15 minutes ", stirred[k], " mol/L, at the end ", later, "; its filtrate ", dissolved(p, filtrate[k]), ", crystals in it ",
				value_of(p, filtrate[k] + ".potassium_hydrogen_tartrate.mol"), " mol");
		CHECK(std::abs(stirred[k] / later - 1.0) < 0.0051);
	}
	MESSAGE("K+ in the filtrates: ", value_of(p, "1000 * filtrate_a.potassium_ion.mol / filtrate_a.condensed_ml"), " ",
			value_of(p, "1000 * filtrate_b.potassium_ion.mol / filtrate_b.condensed_ml"), " ",
			value_of(p, "1000 * filtrate_c.potassium_ion.mol / filtrate_c.condensed_ml"));
	MESSAGE("hydrogen tartrate's share in water: ", value_of(p, "1000 * filtrate_a.hydrogen_tartrate_ion.mol / filtrate_a.condensed_ml") / dissolved(p, "filtrate_a"));
	MESSAGE("titres: ", value_of(p, "entry(burette.scale_ml, 2) - entry(burette.scale_ml, 1)"), " ", value_of(p, "entry(burette.scale_ml, 3) - entry(burette.scale_ml, 2)"), " ",
			value_of(p, "entry(burette.scale_ml, 4) - entry(burette.scale_ml, 3)"), " mL");
	report(p, mine);
	p.click("report:1:0");
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(p.drawn("yours is within it"));
	CHECK(p.drawn("yours is right"));
	CHECK(!p.drawn("yours is off by"));
	CHECK(!p.drawn("cannot be worked out"));
}

TEST_CASE("experiment cream_of_tartar: played as a person plays it, strict, it completes, its report within its tolerances (Stage 927)") {
	Pupil p("data/benches/cream_of_tartar.json", "data/tutorials/cream_of_tartar.json");
	pupil::play_as_person(p, 3600);
	completed(p);
	worked_out(p);
}

TEST_CASE("experiment cream_of_tartar: followed with its own gestures, free, it completes (Stage 927)") {
	Pupil p("data/benches/cream_of_tartar.json", "data/tutorials/cream_of_tartar.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
