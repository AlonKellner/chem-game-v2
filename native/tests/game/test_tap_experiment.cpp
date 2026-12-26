// (Stage 1412, GAME_SPEC §13 water tap; docs/TDD_1412_TAP_EXPERIMENT.md) the tap's experiment, the inbox's q1460: played
// through the screen with its own gestures, strict and free, at once and at a person's pace (first_year.hpp, Stage 836)
#include "first_year.hpp"

using namespace first_year;

namespace {

// what a vessel holds read by its marks (Stage 1400: its bar's), as the cards say it
double marks(Pupil &p, const std::string &id) {
	for (const lab::ItemView &v : p.ui->lab().view().items) {
		if (v.id == id) {
			return v.liquid_ml * v.print_scale;
		}
	}
	FAIL("no item " << id);
	return 0.0;
}

} // namespace

TEST_CASE("experiment tap: followed strict, its beakers are filled from the tap to their marks, the big one's 500 and the small one's 150 (Stage 1412)") {
	Pupil p("data/benches/tap.json", "data/tutorials/tap.json");
	pupil::follow_through(p, 600);
	completed(p);
	MESSAGE("by their marks, mL: big ", marks(p, "beaker_1000ml"), "; small ", marks(p, "beaker_250ml"));
	CHECK(marks(p, "beaker_1000ml") == doctest::Approx(500.0).epsilon(0.01));
	CHECK(marks(p, "beaker_250ml") == doctest::Approx(150.0).epsilon(0.01));
}

TEST_CASE("experiment tap: played as a person plays it, strict, it completes (Stage 1412)") {
	Pupil p("data/benches/tap.json", "data/tutorials/tap.json");
	pupil::play_as_person(p, 600);
	completed(p);
}

TEST_CASE("experiment tap: followed with its own gestures, free, it completes (Stage 1412)") {
	Pupil p("data/benches/tap.json", "data/tutorials/tap.json", false);
	pupil::follow_through(p, 600);
	completed(p);
}

TEST_CASE("experiment tap: played by keys alone at a person's pace, strict, it completes, each bar reached by Tab and filled by Up and Enter, no pointer pressed (Stage 1412)") {
	Pupil p("data/benches/tap.json", "data/tutorials/tap.json");
	std::string why;
	CHECK_MESSAGE(lab::play_by_keys(p, 600.0, why), why);
	completed(p);
	CHECK(p.ui->pointer_presses() == 0);
	MESSAGE("by their marks, mL: big ", marks(p, "beaker_1000ml"), "; small ", marks(p, "beaker_250ml"));
	CHECK(marks(p, "beaker_1000ml") == doctest::Approx(500.0).epsilon(0.01));
	CHECK(marks(p, "beaker_250ml") == doctest::Approx(150.0).epsilon(0.01));
}
