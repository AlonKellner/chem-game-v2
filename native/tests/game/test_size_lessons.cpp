// The experiments of grain sizes settling (GAME_SPEC §6 Sizes settling; Stage 522, docs/TDD_522_MIXED_SIZES.md): each
// followed as its tutorial says, its worked answers against what the bench was set out with and against the laws.
#include "pupil.hpp"

#include "lab/notebook.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

namespace {

using pupil::Pupil;

double value_of(Pupil &p, const std::string &expression) {
	double v = 0.0;
	std::string why;
	REQUIRE_MESSAGE(lab::evaluate(expression, p.ui->lab().view(), v, why), expression << ": " << why);
	return v;
}

// the tutorial of `id` followed with its own gestures to its end; each answer as its card works it out from the notebook,
// within its tolerance of the truth
std::vector<double> answers(const std::string &id, bool strict) {
	Pupil p("data/benches/" + id + ".json", "data/tutorials/" + id + ".json", strict);
	CHECK(pupil::follow_through(p, 7200) > 4);
	CHECK(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
	std::vector<double> out;
	for (const auto &r : p.ui->tutorial()->report()) {
		const double truth = value_of(p, r.truth), answer = value_of(p, r.answer);
		MESSAGE(id << ": " << r.label << ": " << answer << " for " << truth);
		CHECK_MESSAGE(std::fabs(answer - truth) <= r.tolerance * (r.relative ? std::fabs(truth) : 1.0), r.label << ": " << answer << " for " << truth);
		out.push_back(answer);
	}
	return out;
}
void as_person(const std::string &id) {
	Pupil p("data/benches/" + id + ".json", "data/tutorials/" + id + ".json");
	pupil::play_as_person(p, 7200);
	CHECK(p.tutorial().state == lab::TutorialView::Complete);
	CHECK(p.ui->lab().view().conserved);
}

} // namespace

TEST_CASE("experiment size_by_settling: followed with its own gestures, strict, each size's diameter by Stokes' law from when its step comes, and their shares from the steps' heights (Stage 522)") {
	const std::vector<double> a = answers("size_by_settling", true);
	REQUIRE(a.size() == 5);
	CHECK(a[0] > 2.0 * a[1]);
	CHECK(a[1] > 2.0 * a[2]);
}
TEST_CASE("experiment size_by_settling: played as a person plays it, strict, it completes (Stage 522)") {
	as_person("size_by_settling");
}
TEST_CASE("experiment size_by_settling: followed with its own gestures, free, it completes (Stage 522)") {
	answers("size_by_settling", false);
}

TEST_CASE("experiment batch_settling: followed with its own gestures, strict, the more crowded cloud's top falls the slower, by Richardson and Zaki's power of the liquid's share (Stage 522)") {
	const std::vector<double> a = answers("batch_settling", true);
	REQUIRE(a.size() == 6);
	CHECK(a[0] > a[1]);
	CHECK(a[1] > a[2]);
}
TEST_CASE("experiment batch_settling: played as a person plays it, strict, it completes (Stage 522)") {
	as_person("batch_settling");
}
TEST_CASE("experiment batch_settling: followed with its own gestures, free, it completes (Stage 522)") {
	answers("batch_settling", false);
}

TEST_CASE("experiment spin_law: followed with its own gestures, strict, twice the speed clears as far in a quarter of the time, and the beads' diameter comes of it (Stage 522)") {
	REQUIRE(answers("spin_law", true).size() == 3);
}
TEST_CASE("experiment spin_law: played as a person plays it, strict, it completes (Stage 522)") {
	as_person("spin_law");
}
TEST_CASE("experiment spin_law: followed with its own gestures, free, it completes (Stage 522)") {
	answers("spin_law", false);
}
