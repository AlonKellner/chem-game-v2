// The halogens' tests (docs/roadmap/EXPERIMENTS_FIRST_YEAR.md, track T-Y1): played through the screen with its own
// gestures, strict and free, at once and at a person's pace; what each tube holds and how it looks, against the
// textbook's displacements; and its report checked (first_year.hpp, Stage 836).
#include "first_year.hpp"

#include "lab/colour_names.hpp"

using namespace first_year;

namespace {

// the colour the game names a tube's liquid by (GAME_SPEC §13.18), read as a host reads it
lab::ColourName looked_at(Pupil &p, const std::string &tube) {
	p.click("item:" + tube);
	lab::Ui::ColourRead got;
	for (int f = 0; f < 600; ++f) {
		p.frames(1);
		(void)p.ui->optics();
		got = p.ui->colour_read();
		if (got.settled && got.item == tube) {
			break;
		}
	}
	REQUIRE(got.settled);
	REQUIRE(got.item == tube);
	MESSAGE(tube, ": ", lab::colour_words(got.named));
	return got.named;
}

// umol of a halogen's molecules in a tube, in every form that holds it as a halogen: dissolved, bound to its halide,
// as its hydrolysis's acid, and gone to the tube's air
double chlorine(Pupil &p, const std::string &tube) {
	return 1e6 * (value_of(p, tube + ".chlorine_aq.mol") + value_of(p, tube + ".chlorine.mol") + value_of(p, tube + ".hypochlorous_acid.mol") + value_of(p, tube + ".hypochlorite_ion.mol"));
}
double bromine(Pupil &p, const std::string &tube) {
	return 1e6 * (value_of(p, tube + ".bromine_aq.mol") + value_of(p, tube + ".bromine_vapour.mol") + value_of(p, tube + ".tribromide_ion.mol") + 2.0 * value_of(p, tube + ".pentabromide_ion.mol") + value_of(p, tube + ".hypobromous_acid.mol") + value_of(p, tube + ".hypobromite_ion.mol"));
}
double iodine(Pupil &p, const std::string &tube) {
	return 1e6 * (value_of(p, tube + ".iodine_aq.mol") + value_of(p, tube + ".triiodide_ion.mol") + value_of(p, tube + ".iodine_vapour.mol") + value_of(p, tube + ".iodine.mol"));
}

// The halogen poured in is the limiting reagent (the halide is 200 umol in every tube): 2 mg of Cl2 (28.2 umol) or of
// Br2 (12.5 umol) in 2 mL of its water, 200 umol of I2 in 2 mL of its solution. A displacement leaves more than a tenth
// of that as the new halogen (a person sees it: well over what an open tube loses to its air can leave it); no reaction
// leaves under a hundredth of it as a new halogen.
constexpr double CL2_UMOL = 28.2, BR2_UMOL = 12.5, I2_UMOL = 200.0;
constexpr double SEEN = 1.0 / 10.0, NONE = 1.0 / 100.0;

} // namespace

TEST_CASE("experiment halogens: followed strict, chlorine displaces bromine and iodine, bromine only iodine, and iodine neither, each seen in its tube (Stage 913)") {
	Pupil p("data/benches/halogens.json", "data/tutorials/halogens.json");
	CHECK(pupil::follow_through(p, 3600) > 0);
	completed(p);
	for (const char *tube : { "br_cl2", "i_cl2", "cl_br2", "i_br2", "cl_i2", "br_i2", "x_cl2", "x_br2" }) {
		MESSAGE(tube, ": Cl2 ", chlorine(p, tube), " umol, Br2 ", bromine(p, tube), " umol, I2 ", iodine(p, tube), " umol");
		looked_at(p, tube);
	}
	// chlorine displaces bromine from bromide (and from X) and iodine from iodide
	CHECK(bromine(p, "br_cl2") > SEEN * CL2_UMOL);
	CHECK(bromine(p, "x_cl2") > SEEN * CL2_UMOL);
	CHECK(iodine(p, "i_cl2") > SEEN * CL2_UMOL);
	// bromine displaces iodine, and nothing from chloride or bromide: it stays bromine there
	CHECK(iodine(p, "i_br2") > SEEN * BR2_UMOL);
	CHECK(chlorine(p, "cl_br2") < NONE * BR2_UMOL);
	CHECK(chlorine(p, "x_br2") < NONE * BR2_UMOL);
	CHECK(bromine(p, "cl_br2") > SEEN * BR2_UMOL);
	CHECK(bromine(p, "x_br2") > SEEN * BR2_UMOL);
	// iodine displaces neither, and stays iodine
	CHECK(chlorine(p, "cl_i2") < NONE * I2_UMOL);
	CHECK(bromine(p, "br_i2") < NONE * I2_UMOL);
	CHECK(iodine(p, "cl_i2") > SEEN * I2_UMOL);
	CHECK(iodine(p, "br_i2") > SEEN * I2_UMOL);

	// the right choices, picked, are right
	const auto &rows = p.ui->tutorial()->report();
	REQUIRE(rows.size() == 8);
	for (size_t k = 0; k < rows.size(); ++k) {
		for (size_t i = 0; i < rows[k].choices.size(); ++i) {
			if (value_of(p, rows[k].choices[i].truth) > 0.0) {
				p.click("report:" + std::to_string(k) + ":" + std::to_string(i));
			}
		}
	}
	p.click("report:check");
	p.ui->frame(1.0 / 60.0);
	CHECK(!p.drawn("not quite"));
}

TEST_CASE("experiment halogens: played as a person plays it, strict, it completes (Stage 913)") {
	Pupil p("data/benches/halogens.json", "data/tutorials/halogens.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment halogens: followed with its own gestures, free, it completes (Stage 913)") {
	Pupil p("data/benches/halogens.json", "data/tutorials/halogens.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
