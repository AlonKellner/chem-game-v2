// cream of tartar's tests (docs/TDD_927_CREAM_OF_TARTAR.md): played through the screen with its own gestures, strict and
// free, at once and at a person's pace, and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

using namespace first_year;

namespace {

// mol/L of the salt dissolved in a vessel: its hydrogen tartrate, tartrate and tartaric acid
double dissolved(Pupil &p, const std::string &v) {
	return value_of(p, "1000 * (" + v + ".hydrogen_tartrate_ion.mol + " + v + ".tartrate_ion.mol + " + v + ".tartaric_acid_aq.mol) / " + v + ".condensed_ml");
}

} // namespace

TEST_CASE("experiment cream_of_tartar: followed with its own gestures, strict, the three titrations give the solubility, the solubility product and the common ion's effect (Stage 927)") {
	Pupil p("data/benches/cream_of_tartar.json", "data/tutorials/cream_of_tartar.json");
	CHECK(pupil::follow_through(p, 3600) > 40);
	completed(p);
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 5);
	// the common ion holds it back, more the more there is
	CHECK(mine[2] < 0.8 * mine[0]);
	CHECK(mine[3] < 0.8 * mine[2]);
	// saturated by the stirring: what the filtrate holds is what the flask left stirring holds
	const std::string flask[3] = { "in_water", "kcl_a", "kcl_b" }, filtrate[3] = { "filtrate_a", "filtrate_b", "filtrate_c" };
	for (int k = 0; k < 3; ++k) {
		const double f = dissolved(p, filtrate[k]), left = dissolved(p, flask[k]);
		MESSAGE(filtrate[k], " ", f, " mol/L, its flask at the end ", left);
		CHECK(std::abs(f / left - 1.0) < 0.0051);
	}
	MESSAGE("K+ in the filtrates: ", value_of(p, "1000 * filtrate_a.potassium_ion.mol / filtrate_a.condensed_ml"), " ",
			value_of(p, "1000 * filtrate_b.potassium_ion.mol / filtrate_b.condensed_ml"), " ",
			value_of(p, "1000 * filtrate_c.potassium_ion.mol / filtrate_c.condensed_ml"));
	MESSAGE("hydrogen tartrate's share in water: ", value_of(p, "1000 * filtrate_a.hydrogen_tartrate_ion.mol / filtrate_a.condensed_ml") / dissolved(p, "filtrate_a"));
	MESSAGE("titres: ", value_of(p, "entry(burette.scale_ml, 2) - entry(burette.scale_ml, 1)"), " ", value_of(p, "entry(burette.scale_ml, 3) - entry(burette.scale_ml, 2)"), " ",
			value_of(p, "entry(burette.scale_ml, 4) - entry(burette.scale_ml, 3)"), " mL; on the lab's clock ", p.ui->lab().view().time, " s");
	report(p, mine);
	p.click("report:4:0");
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
