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

TEST_CASE("notebook answer: a curve against time, a line's slope and intercept, ln and inv axes, where it rises, rebounds and holds (Stage 344)") {
	lab::LabView v = view_of();
	// a cooling of 0.5 °C a second from 80 °C, from its 10th second
	for (int s = 10; s <= 40; ++s) {
		note(v, "flask", "celsius", 80.0 - 0.5 * (s - 10), s * SECOND);
	}
	CHECK(answer(v, "x_start(time, flask.celsius)") == doctest::Approx(10.0));
	CHECK(answer(v, "slope(time, flask.celsius)") == doctest::Approx(-0.5));
	CHECK(answer(v, "intercept(time, flask.celsius)") == doctest::Approx(85.0));
	CHECK(answer(v, "slope(time, flask.celsius, 20, 30)") == doctest::Approx(-0.5));
	CHECK(answer(v, "at(flask.celsius, time, 20.5)") == doctest::Approx(74.75));
	// time is a curve's x; one transform an axis
	CHECK(refused(v, "slope(flask.celsius, time)").find("time is a curve's x") != std::string::npos);
	CHECK(refused(v, "slope(time, ln(inv(flask.celsius)))").find("one of ln and inv") != std::string::npos);
	CHECK(refused(v, "slope(time, flask.celsius, 50, 60)").find("has no line") != std::string::npos);
	// a first-order decay: ln A against time, its slope -k
	lab::LabView d = view_of();
	for (int s = 0; s <= 20; ++s) {
		note(d, "flask", "absorbance", 1.2 * std::exp(-0.01 * 10.0 * s), 10 * s * SECOND);
	}
	CHECK(answer(d, "slope(time, ln(flask.absorbance))") == doctest::Approx(-0.01));
	CHECK(answer(d, "intercept(time, ln(flask.absorbance))") == doctest::Approx(std::log(1.2)));
	// a clock: where the absorbance first passes a level, from the curve's start
	lab::LabView c = view_of();
	for (int s = 5; s <= 30; ++s) {
		note(c, "flask", "absorbance", s < 18 ? 0.0 : 0.3 * (s - 17), s * SECOND);
	}
	CHECK(answer(c, "x_above(time, flask.absorbance, 0.1) - x_start(time, flask.absorbance)") == doctest::Approx(13.0));
	CHECK(refused(c, "x_above(time, flask.absorbance, 99)").find("never above") != std::string::npos);
	// a second run logged after the first (the absorbance back to nought): read in a window after the first's clock
	for (int s = 100; s <= 140; ++s) {
		note(c, "flask", "absorbance", s < 121 ? 0.0 : 0.3 * (s - 120), s * SECOND);
	}
	CHECK(answer(c, "x_below(time, flask.absorbance, 0.1, x_above(time, flask.absorbance, 0.1), 1e9)") == doctest::Approx(100.0));
	CHECK(answer(c, "x_start(time, flask.absorbance, 50, 1e9)") == doctest::Approx(100.0));
	CHECK(answer(c, "x_above(time, flask.absorbance, 0.1, 100, 1e9) - x_start(time, flask.absorbance, 50, 1e9)") == doctest::Approx(21.0));
	CHECK(refused(c, "x_start(time, flask.absorbance, 50, 60)").find("no point between") != std::string::npos);
	CHECK(refused(c, "x_below(time, flask.absorbance, -1)").find("never below") != std::string::npos);
	// a vapour's pressure: ln p against 1/K, its slope -ΔH/R (a temperature's inverse is of kelvin)
	lab::LabView p = view_of();
	for (int k = 0; k <= 8; ++k) {
		const double c_ = 20.0 + 5.0 * k;
		note(p, "flask", "celsius", c_, k * SECOND);
		note(p, "burette", "kpa", std::exp(20.0 - 4000.0 / (c_ + 273.15)), k * SECOND);
	}
	CHECK(answer(p, "slope(inv(flask.celsius), ln(burette.kpa))") == doctest::Approx(-4000.0));
	// a supercooled liquid: down past its freezing point, back up to it, then slowly down
	lab::LabView f = view_of();
	const double cooling[] = { 5.0, 2.0, -1.0, -3.5, -2.1, -1.86, -1.87, -1.9 };
	for (int s = 0; s < 8; ++s) {
		note(f, "flask", "celsius", cooling[s], s * SECOND);
	}
	CHECK(answer(f, "rebound(flask.celsius)") == doctest::Approx(-1.86));
	lab::LabView fall = view_of();
	note(fall, "flask", "celsius", 5.0, 0);
	note(fall, "flask", "celsius", 2.0, SECOND);
	CHECK(refused(fall, "rebound(flask.celsius)").find("nothing after its lowest") != std::string::npos);
	// a boil: still at first, warming, then held at its boiling point
	lab::LabView b = view_of();
	const double heating[] = { 20.0, 20.01, 40.0, 60.0, 78.4, 78.42, 78.43, 78.43 };
	for (int s = 0; s < 8; ++s) {
		note(b, "flask", "celsius", heating[s], s * SECOND);
	}
	CHECK(answer(b, "held(flask.celsius, 0.1)") == doctest::Approx(78.4));
	CHECK(refused(b, "held(flask.celsius, 0)").find("never holds still") != std::string::npos);
}

TEST_CASE("notebook answer: a burette read to every digit drifts by a hair while its stopcock is shut; the end point is the curve's step, not that hair's (Stage 405)") {
	lab::LabView v = view_of();
	// three seconds shut (its reading 2e-9 mL apart, the pH drifting 0.002), then 0.5 mL a second, a step at 10 mL
	int s = 0;
	for (; s < 3; ++s) {
		note(v, "burette", "scale_ml", 2e-9 * s, s * SECOND);
		note(v, "flask", "ph", 11.0 - 0.001 * s, s * SECOND + SECOND / 3);
	}
	for (int k = 1; k <= 40; ++k, ++s) {
		const double ml = 0.5 * k;
		note(v, "burette", "scale_ml", ml, s * SECOND);
		note(v, "flask", "ph", ml < 10.0 ? 11.0 : 7.0, s * SECOND + SECOND / 3);
	}
	CHECK(answer(v, "endpoint(burette.scale_ml, flask.ph)") == doctest::Approx(9.75));
}
