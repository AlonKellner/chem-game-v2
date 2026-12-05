// A report's answer from the notebook (Stage 203, GAME_SPEC §13.7, A report's answer): what a student works out from
// what was recorded: an entry, the least and the most, a curve's end point, the curve read at a point.
#include "lab/notebook.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

namespace {

constexpr int64_t SECOND = 60000000; // ticks (chem::TICKS_PER_SECOND)

lab::LabView view_of() {
	lab::LabView v;
	for (const char *id : { "burette", "flask", "scale" }) {
		lab::ItemView i;
		i.id = id;
		i.kind = std::string(id) == "scale" ? "balance" : "vessel";
		v.items.push_back(i);
	}
	return v;
}

void note(lab::LabView &v, const std::string &item, const std::string &what, double value, int64_t ticks) {
	lab::NoteEntry e;
	e.quantity.item = item;
	e.quantity.what = what;
	e.value = value;
	e.ticks = ticks;
	e.step = ticks / 1000; // (its moment: entries at one tick are of one step)
	v.notebook.push_back(e);
}

double answer(const lab::LabView &v, const std::string &expression) {
	double value = 0.0;
	std::string why;
	REQUIRE_MESSAGE(lab::evaluate(expression, v, value, why), expression << ": " << why);
	return value;
}

std::string refused(const lab::LabView &v, const std::string &expression) {
	double value = 0.0;
	std::string why;
	CHECK_FALSE_MESSAGE(lab::evaluate(expression, v, value, why), expression);
	return why;
}

// a titration's curve as two loggers make it: the burette's scale each second from 0, the pH each second from a
// third of a second (0.5 mL a second); a first end point at 10 mL (pH 11 to 7), the steepest at 20 mL (6 to 1)
lab::LabView titration() {
	lab::LabView v = view_of();
	for (int s = 0; s <= 60; ++s) {
		note(v, "burette", "scale_ml", 0.5 * s, s * SECOND);
		const double ml = 0.5 * (s + 1.0 / 3.0);
		const double ph = ml < 10.0 ? 11.0 : ml < 20.0 ? 7.0 - 0.1 * (ml - 10.0) : 1.0;
		note(v, "flask", "ph", ph, s * SECOND + SECOND / 3);
	}
	return v;
}

} // namespace

TEST_CASE("notebook answer: an entry, the least, the most and how many, of what was recorded (Stage 203)") {
	lab::LabView v = view_of();
	note(v, "scale", "reads_g", 130.25, 0);
	note(v, "scale", "reads_g", 129.10, SECOND);
	note(v, "scale", "reads_g", 129.75, 2 * SECOND);
	CHECK(answer(v, "first(scale.reads_g)") == doctest::Approx(130.25));
	CHECK(answer(v, "last(scale.reads_g)") == doctest::Approx(129.75));
	CHECK(answer(v, "entry(scale.reads_g, 2)") == doctest::Approx(129.10));
	CHECK(answer(v, "least(scale.reads_g)") == doctest::Approx(129.10));
	CHECK(answer(v, "most(scale.reads_g)") == doctest::Approx(130.25));
	CHECK(answer(v, "count(scale.reads_g)") == doctest::Approx(3.0));
	CHECK(answer(v, "first(scale.reads_g) - last(scale.reads_g)") == doctest::Approx(0.5));
	CHECK(answer(v, "1000 * (first(scale.reads_g) - least(scale.reads_g)) / 46.07") == doctest::Approx(1000.0 * 1.15 / 46.07));
	// the entries it read, for the tolerance's lint
	std::vector<size_t> read;
	double value = 0.0;
	std::string why;
	REQUIRE(lab::evaluate("first(scale.reads_g) - last(scale.reads_g)", v, value, why, &read));
	CHECK(read == std::vector<size_t>{ 0, 2 });
	// refused: an entry it has not, nothing recorded of it, an item not on the bench, not a quantity
	CHECK(refused(v, "entry(scale.reads_g, 4)").find("has 3 entries") != std::string::npos);
	CHECK(refused(v, "first(flask.ph)").find("is in the notebook") != std::string::npos);
	CHECK(refused(v, "first(cup.ph)").find("is not there") != std::string::npos);
	CHECK(refused(v, "first(scale)").find("is not item.what") != std::string::npos);
	CHECK(refused(v, "first(scale.reads_g").find("not closed") != std::string::npos);
}

TEST_CASE("notebook answer: a titration's curve from two loggers: its end point, a second end point within bounds, the curve read at a point (Stage 203)") {
	const lab::LabView v = titration();
	// the steepest: between the pH's points at 19.67 and 20.17 mL, each with the burette's last reading before it (19.5
	// and 20 mL, as the notebook's plot pairs them), their middle
	CHECK(answer(v, "endpoint(burette.scale_ml, flask.ph)") == doctest::Approx(19.75));
	// the first, within 0 to 15 mL
	CHECK(answer(v, "endpoint(burette.scale_ml, flask.ph, 0, 15)") == doctest::Approx(9.75));
	// the pH at 15 mL: its point there (the pH at 15.17 mL)
	CHECK(answer(v, "at(flask.ph, burette.scale_ml, 15)") == doctest::Approx(7.0 - 0.1 * (15.0 + 1.0 / 6.0 - 10.0)));
	CHECK(answer(v, "at(flask.ph, burette.scale_ml, 15.25)") == doctest::Approx(0.5 * (7.0 - 0.1 * (5.0 + 1.0 / 6.0) + 7.0 - 0.1 * (5.5 + 1.0 / 6.0))));
	CHECK(refused(v, "at(flask.ph, burette.scale_ml, 45)").find("outside the curve") != std::string::npos);
	// a conductometric titration's end point: where the curve is lowest; its most
	lab::LabView c = view_of();
	for (int s = 0; s <= 40; ++s) {
		note(c, "burette", "scale_ml", 0.5 * s, s * SECOND);
		note(c, "flask", "us_cm", 100.0 + 20.0 * std::fabs(0.5 * s - 12.0), s * SECOND);
	}
	CHECK(answer(c, "x_at_least(burette.scale_ml, flask.us_cm)") == doctest::Approx(12.0));
	CHECK(answer(c, "x_at_most(burette.scale_ml, flask.us_cm)") == doctest::Approx(0.0));
	// a curve of one point is none
	lab::LabView one = view_of();
	note(one, "burette", "scale_ml", 1.0, 0);
	note(one, "flask", "ph", 7.0, 0);
	CHECK(refused(one, "endpoint(burette.scale_ml, flask.ph)").find("fewer than two points") != std::string::npos);
}
