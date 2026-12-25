#include <doctest/doctest.h>

#include "lab/smell.hpp"

#include <algorithm>
#include <cmath>

// The smell at a point (T-SMELL-6, Stage 813): the mixture's rule held to tools/smell/smell/mixture.py's numbers
// (computed there, ~/Library/Caches/chem-game-v2/smell/venv, 2026-12-22), and its invariants.

namespace {

lab::Smell row(double look, double pleasantness, double threshold, bool irritant = false) {
	lab::Smell s;
	s.look.fill(look);
	s.pleasantness = pleasantness;
	s.threshold = threshold;
	s.irritant = irritant;
	return s;
}

} // namespace

TEST_CASE("smell: a compound's intensity at its odour activity value is mixture.py's, to the last few bits (Stage 813)") {
	const std::pair<double, double> held[] = {
		{0.5, 0.018554032852192214}, {1.0, 0.055907884889058485}, {10.0, 0.198772286052576},
		{1000.0, 0.49999950000050003}, {1e6, 0.8881842302209948}};
	for (const auto &[oav, python] : held) {
		CHECK(lab::smell::intensity_of(oav) == doctest::Approx(python).epsilon(1e-13));
	}
	CHECK(lab::smell::intensity_of(0.0) == 0.0);
	CHECK(lab::smell::intensity_of(-1.0) == 0.0);
}

TEST_CASE("smell: a mixture of two smells and an odourless gas is mixture.py's point (Stage 813)") {
	const lab::Smell a = row(0.1, -0.5, 5e-6), b = row(0.9, 0.8, 2e-7);
	const lab::smell::Part parts[] = {{1e-5, &a}, {4e-6, &b}, {1e-3, nullptr}};
	const lab::smell::Point p = lab::smell::point(parts);
	CHECK(p.intensity == doctest::Approx(0.24282101336215423).epsilon(1e-13));
	CHECK(p.pleasantness == doctest::Approx(0.39308053227376627).epsilon(1e-13));
	CHECK(p.look[0] == doctest::Approx(0.7118276304236647).epsilon(1e-13));
	REQUIRE(p.weights.size() == 3);
	CHECK(p.weights[0] == doctest::Approx(0.23521546197041912).epsilon(1e-13));
	CHECK(p.weights[1] == doctest::Approx(0.7647845380295809).epsilon(1e-13));
	CHECK(p.weights[2] == 0.0);
}

TEST_CASE("smell: no odorous gas smells of nothing, every number nought (N1), and an odourless gas added changes no bit (M3) (Stage 813)") {
	const lab::Smell a = row(0.3, 0.2, 1e-6, true);
	const lab::smell::Part none[] = {{0.2, nullptr}, {0.7, nullptr}};
	const lab::smell::Point n = lab::smell::point(none);
	CHECK(n.intensity == 0.0);
	CHECK(n.pleasantness == 0.0);
	CHECK(!n.irritant);
	CHECK(std::all_of(n.look.begin(), n.look.end(), [](double v) { return v == 0.0; }));
	const lab::smell::Part one[] = {{3e-6, &a}};
	const lab::smell::Part with[] = {{3e-6, &a}, {0.04, nullptr}};
	const lab::smell::Point p = lab::smell::point(one), q = lab::smell::point(with);
	CHECK(p.intensity == q.intensity);
	CHECK(p.pleasantness == q.pleasantness);
	CHECK(p.look == q.look);
	CHECK(p.irritant);
	CHECK(q.irritant);
	CHECK(lab::smell::check_neutral(n).empty());
	CHECK(lab::smell::check_odourless(p, q).empty());
	lab::smell::Point bent = q; // (weight given to the odourless gas: its check fires)
	bent.look[2] = std::nextafter(bent.look[2], 1.0);
	CHECK(!lab::smell::check_odourless(p, bent).empty());
}

TEST_CASE("smell: a mixture's look lies between its parts' looks, and grows smoothly with an amount (M1, M2) (Stage 813)") {
	const lab::Smell a = row(0.2, -0.4, 4e-6), b = row(0.7, 0.6, 1e-7);
	double last_i = -1.0, last_look = 0.2;
	for (int k = 0; k <= 400; ++k) {
		const double xb = 1e-9 * k; // b from nothing to 4e-7, a fixed
		const lab::smell::Part parts[] = {{8e-6, &a}, {xb, &b}};
		const lab::smell::Point p = lab::smell::point(parts);
		CHECK(lab::smell::check_within(p, parts).empty());
		CHECK(p.look[3] >= 0.2 - 1e-12);
		CHECK(p.look[3] <= 0.7 + 1e-12);
		CHECK(p.intensity >= last_i); // more of a smell never smells weaker
		if (last_i >= 0.0) {
			CHECK(p.intensity - last_i < 0.01); // no jump
			CHECK(p.look[3] - last_look < 0.02);
		}
		last_i = p.intensity;
		last_look = p.look[3];
	}
	const lab::smell::Part parts[] = {{8e-6, &a}, {1e-7, &b}};
	lab::smell::Point outside = lab::smell::point(parts);
	outside.look[5] = 0.75; // (past its parts': its check fires)
	CHECK(!lab::smell::check_within(outside, parts).empty());
}
