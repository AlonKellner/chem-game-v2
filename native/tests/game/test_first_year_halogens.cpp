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

// umol of a halogen in a tube, free and bound
double bromine(Pupil &p, const std::string &tube) {
	return 1e6 * (value_of(p, tube + ".bromine_aq.mol") + value_of(p, tube + ".tribromide_ion.mol") + 2.0 * value_of(p, tube + ".pentabromide_ion.mol"));
}
double iodine(Pupil &p, const std::string &tube) {
	return 1e6 * (value_of(p, tube + ".iodine_aq.mol") + value_of(p, tube + ".triiodide_ion.mol"));
}

} // namespace

TEST_CASE("experiment halogens: followed strict, chlorine displaces bromine and iodine, bromine only iodine, and iodine neither, each seen in its tube (Stage 913)") {
	Pupil p("data/benches/halogens.json", "data/tutorials/halogens.json");
	CHECK(pupil::follow_through(p, 3600) > 0);
	completed(p);
	for (const char *tube : { "br_cl2", "i_cl2", "cl_br2", "i_br2", "cl_i2", "br_i2", "x_cl2", "x_br2" }) {
		MESSAGE(tube, ": Br2 ", bromine(p, tube), " umol, I2 ", iodine(p, tube), " umol");
	}
	// chlorine's 28 umol displaces bromine from bromide and iodine from iodide
	CHECK(bromine(p, "br_cl2") > 20.0);
	CHECK(bromine(p, "x_cl2") > 20.0);
	CHECK(iodine(p, "i_cl2") > 20.0);
	// bromine's 12.5 umol displaces iodine, and stays bromine on chloride and bromide
	CHECK(iodine(p, "i_br2") > 10.0);
	CHECK(bromine(p, "i_br2") < 0.1);
	CHECK(bromine(p, "cl_br2") > 10.0);
	CHECK(bromine(p, "x_br2") > 10.0);
	// iodine stays iodine
	CHECK(iodine(p, "cl_i2") > 150.0);
	CHECK(iodine(p, "br_i2") > 150.0);
	CHECK(bromine(p, "br_i2") < 0.1);

	for (const char *tube : { "br_cl2", "i_cl2", "cl_br2", "i_br2", "cl_i2", "br_i2", "x_cl2", "x_br2" }) {
		looked_at(p, tube);
	}

	// the right choices, picked, are right
	const auto &rows = p.ui->tutorial()->report();
	REQUIRE(rows.size() == 7);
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
