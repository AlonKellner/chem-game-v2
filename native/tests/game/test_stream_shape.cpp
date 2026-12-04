// A stream's shape (GAME_SPEC §12.3, A stream; Stage 172): a path's shape with no glass, its section an ellipse that
// changes along it. Held here as a shape: what a straight ray goes through of it is its section's chord there, it is
// closed, and it thins as it falls.
#include "lab/optics_trace.hpp"
#include "lab/tubing.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <random>

namespace {

using lab::trace::Vec3;

struct Made {
	chem::Path path;
	lab::trace::Stream form;
	lab::trace::Shape shape;
	const lab::trace::Patch *surface = nullptr;
	double leaves_y = 0.0;
};

// over a lip to the right, round a shoulder and 9 cm down
Made made(double a0, double b0, double bend) {
	Made m;
	const lab::tubing::Point points[3] = { { 0.0, 10.0 }, { 3.0, 10.0 }, { 3.0, 0.0 } };
	m.path = lab::tubing::plane_path(points, bend);
	REQUIRE(m.path.good());
	m.form.a0 = a0;
	m.form.b0 = b0;
	m.form.head = 0.2;
	m.form.draws = 4.0;
	m.form.leaves = 1.0;
	std::string why;
	REQUIRE_MESSAGE(lab::trace::stream(m.path, m.form, m.shape, &why), why);
	for (const lab::trace::Patch &p : m.shape.patches) {
		m.surface = m.surface == nullptr && p.stream ? &p : m.surface;
	}
	REQUIRE(m.surface != nullptr);
	m.leaves_y = 100.0 * m.path.point(m.form.leaves / 100.0).z;
	return m;
}

} // namespace

TEST_CASE("stream shape: a ray straight in goes through its section's chord there, at every length along it, over the lip, round the shoulder and down (Stage 172)") {
	const Made m = made(1.0, 0.4, 0.8);
	const std::array<double, lab::trace::MAX_MEDIA> clear{ 1.0, 1.0, 1.0, 1.0 };
	int tried = 0;
	double thinnest = 1.0e9, deepest = 0.0;
	for (double s = 0.6; s < 100.0 * m.path.length() - 0.2; s += 0.173) {
		const chem::Point3 at = m.path.point(s / 100.0), toward = m.path.tangent(s / 100.0);
		const lab::trace::Radii r = lab::trace::stream_radii(*m.surface, s, m.leaves_y - 100.0 * at.z);
		thinnest = std::min(thinnest, r.b);
		deepest = std::max(deepest, r.a);
		for (const double share : { -0.8, -0.3, 0.0, 0.45, 0.9 }) {
			// a place of its section in the path's plane: off its centre-line across it
			const double n = share * r.b;
			const Vec3 from{ 100.0 * at.x - n * toward.z + m.shape.datum.x, 100.0 * at.z + n * toward.x + m.shape.datum.y, -50.0 };
			const lab::trace::Landing l = lab::trace::trace(m.shape, from, Vec3{ 0.0, 0.0, 1.0 }, 60.0, clear);
			INFO("s " << s << " n " << n << " a " << r.a << " b " << r.b);
			CHECK(l.chord[lab::trace::CORE] == doctest::Approx(2.0 * r.a * std::sqrt(1.0 - share * share)).epsilon(2.0e-3));
			CHECK(l.mismatched == 0);
			CHECK(l.astray == 0);
			CHECK(l.left);
			++tried;
		}
		// and beside it, nothing
		const double n = 1.2 * r.b;
		const Vec3 beside{ 100.0 * at.x - n * toward.z + m.shape.datum.x, 100.0 * at.z + n * toward.x + m.shape.datum.y, -50.0 };
		CHECK(lab::trace::trace(m.shape, beside, Vec3{ 0.0, 0.0, 1.0 }, 60.0, clear).chord[lab::trace::CORE] == 0.0);
	}
	CHECK(tried > 300);
	// as deep as its lip is wet where it leaves; a thread in the end, as thick as it is deep
	CHECK(deepest == doctest::Approx(1.0).epsilon(1.0e-9));
	const chem::Point3 low = m.path.point(m.path.length() - 0.004);
	const lab::trace::Radii thread = lab::trace::stream_radii(*m.surface, 100.0 * m.path.length() - 0.4, m.leaves_y - 100.0 * low.z);
	CHECK(thread.a / thread.b < 1.35);
	CHECK(thread.a * thread.b < 0.25 * 1.0 * 0.4); // (it has fallen nine centimetres from a head of two millimetres)
	CHECK(thinnest > 0.05);
}

TEST_CASE("stream shape: it is closed: of rays through it from every side, bent as water bends them, fewer than one in five hundred (a grazing ray through a sliver thinner than a step) meets a surface from a medium it does not bound, and each that goes in comes out (Stage 172)") {
	const Made m = made(1.2, 0.3, 0.6);
	const std::array<double, lab::trace::MAX_MEDIA> water{ 1.0, 1.5, 1.333, 1.0 };
	std::mt19937_64 random(172);
	std::uniform_real_distribution<double> unit(0.0, 1.0);
	int went_in = 0, held = 0, slivers = 0;
	for (int i = 0; i < 4000; ++i) {
		// from a place about its box toward a place on its centre-line, a little off it
		const double s = (0.3 + 0.95 * unit(random) * (100.0 * m.path.length() - 0.5)) / 100.0;
		const chem::Point3 on = m.path.point(std::min(s, m.path.length()));
		const Vec3 aim{ 100.0 * on.x + m.shape.datum.x + 0.3 * (unit(random) - 0.5), 100.0 * on.z + m.shape.datum.y + 0.3 * (unit(random) - 0.5), 0.6 * (unit(random) - 0.5) };
		const double around = 6.283185307179586 * unit(random), up = std::acos(2.0 * unit(random) - 1.0);
		Vec3 way{ std::sin(up) * std::cos(around), std::cos(up), std::sin(up) * std::sin(around) };
		if (way.z < 0.0) {
			way = Vec3{ -way.x, -way.y, -way.z };
		}
		const Vec3 from{ aim.x - 30.0 * way.x, aim.y - 30.0 * way.y, aim.z - 30.0 * way.z };
		const lab::trace::Landing l = lab::trace::trace(m.shape, from, way, 60.0, water);
		CHECK(l.astray == 0);
		if (l.meetings > 0) {
			++went_in;
			held += l.left ? 0 : 1;
			slivers += l.mismatched > 0 || !(l.chord[lab::trace::CORE] > 0.0) ? 1 : 0;
		}
	}
	CHECK(went_in > 2500);
	CHECK(slivers * 500 < went_in);
	CHECK(held < went_in / 100); // (light held in it by turn after turn: few)
}

TEST_CASE("stream shape: a form with no section, and a shoulder tighter than the stream is thick, are refused (Stage 172)") {
	const lab::tubing::Point points[3] = { { 0.0, 10.0 }, { 3.0, 10.0 }, { 3.0, 0.0 } };
	lab::trace::Shape shape;
	lab::trace::Stream form;
	form.a0 = 1.0;
	form.b0 = 0.4;
	form.head = 0.2;
	form.draws = 4.0;
	form.leaves = 1.0;
	std::string why;
	CHECK_FALSE(lab::trace::stream(lab::tubing::plane_path(points, 0.3), form, shape, &why));
	CHECK(!why.empty());
	form.b0 = 0.0;
	CHECK_FALSE(lab::trace::stream(lab::tubing::plane_path(points, 0.8), form, shape, &why));
}

TEST_CASE("stream shape: a drop is a ball: a straight ray's chord through it is a sphere's there, from every side; its volume a sphere's (Stage 174)") {
	const double radius = 0.3;
	const lab::tubing::Point points[2] = { { 0.0, 2.0 * radius }, { 0.0, 0.0 } };
	const chem::Path path = lab::tubing::plane_path(points, 0.0);
	REQUIRE(path.good());
	lab::trace::Stream form;
	form.a0 = form.b0 = radius;
	form.leaves = -1.0;
	lab::trace::Shape shape;
	std::string why;
	REQUIRE_MESSAGE(lab::trace::stream(path, form, shape, &why), why);
	const std::array<double, lab::trace::MAX_MEDIA> clear{ 1.0, 1.0, 1.0, 1.0 };
	// its middle, in the shape's frame
	const Vec3 middle{ shape.datum.x, radius + shape.datum.y, 0.0 };
	std::mt19937_64 random(174);
	std::uniform_real_distribution<double> unit(-1.0, 1.0);
	int through = 0;
	double summed = 0.0;
	const int rays = 6000;
	for (int i = 0; i < rays; ++i) {
		// straight in, at places over a square about it: the chords' mean is its volume over the square
		const double x = 1.2 * radius * unit(random), y = 1.2 * radius * unit(random);
		const lab::trace::Landing l = lab::trace::trace(shape, Vec3{ middle.x + x, middle.y + y, -40.0 }, Vec3{ 0.0, 0.0, 1.0 }, 60.0, clear);
		const double off2 = x * x + y * y;
		if (off2 < 0.96 * radius * radius) {
			CHECK(l.chord[lab::trace::CORE] == doctest::Approx(2.0 * std::sqrt(radius * radius - off2)).epsilon(3.0e-3));
			++through;
		} else if (off2 > 1.04 * radius * radius) {
			CHECK(l.chord[lab::trace::CORE] == 0.0);
		}
		CHECK(l.astray == 0);
		summed += l.chord[lab::trace::CORE];
	}
	CHECK(through > 2000);
	const double volume = summed / rays * (2.4 * radius) * (2.4 * radius);
	CHECK(volume == doctest::Approx(4.0 / 3.0 * 3.14159265358979 * radius * radius * radius).epsilon(0.03));
	// and from the side (along the path's plane), the same sphere
	const lab::trace::Landing side = lab::trace::trace(shape, Vec3{ middle.x - 40.0, middle.y + 0.1, 0.05 }, Vec3{ 1.0, 0.0, 0.0 }, 60.0, clear);
	CHECK(side.chord[lab::trace::CORE] == doctest::Approx(2.0 * std::sqrt(radius * radius - 0.1 * 0.1 - 0.05 * 0.05)).epsilon(3.0e-3));
}

TEST_CASE("stream shape: cut short it ends where it is cut, with its last nose there: just over the lip, on its shoulder, on its way down; to there it is the whole stream's shape, past there nothing, and it is closed (Stage 174)") {
	const Made whole = made(1.0, 0.4, 0.8);
	const std::array<double, lab::trace::MAX_MEDIA> clear{ 1.0, 1.0, 1.0, 1.0 }, water{ 1.0, 1.5, 1.333, 1.0 };
	// (its path: along the top to its shoulder, an arc from 2.2 to 3.46 cm along it, then down)
	for (const double ends : { 1.3, 2.9, 5.0 }) {
		CAPTURE(ends);
		Made m = whole;
		std::string why;
		REQUIRE_MESSAGE(lab::trace::stream(m.path, m.form, m.shape, &why, ends / 100.0), why);
		m.surface = nullptr;
		for (const lab::trace::Patch &patch : m.shape.patches) {
			m.surface = m.surface == nullptr && patch.stream ? &patch : m.surface;
		}
		REQUIRE(m.surface != nullptr);
		CHECK(m.shape.length == doctest::Approx(ends).epsilon(1.0e-9));
		int tried = 0;
		for (double s = 0.6; s < ends - 0.01; s += 0.0937) {
			const chem::Point3 at = m.path.point(s / 100.0);
			const lab::trace::Radii r = lab::trace::stream_radii(*m.surface, s, m.leaves_y - 100.0 * at.z);
			if (s < ends - lab::trace::STREAM_TAPER) {
				// the whole stream's section there
				const lab::trace::Radii was = lab::trace::stream_radii(*whole.surface, s, whole.leaves_y - 100.0 * at.z);
				CHECK(r.a == doctest::Approx(was.a).epsilon(1.0e-12));
				CHECK(r.b == doctest::Approx(was.b).epsilon(1.0e-12));
			}
			const Vec3 from{ 100.0 * at.x + m.shape.datum.x, 100.0 * at.z + m.shape.datum.y, -50.0 };
			const lab::trace::Landing l = lab::trace::trace(m.shape, from, Vec3{ 0.0, 0.0, 1.0 }, 60.0, clear);
			INFO("s " << s);
			CHECK(l.chord[lab::trace::CORE] == doctest::Approx(2.0 * r.a).epsilon(2.0e-3));
			CHECK(l.astray == 0);
			++tried;
		}
		CHECK(tried > 6);
		// past its end: nothing
		for (double s = ends + 0.05; s < 100.0 * m.path.length() - 0.2; s += 0.31) {
			const chem::Point3 at = m.path.point(s / 100.0);
			const Vec3 from{ 100.0 * at.x + m.shape.datum.x, 100.0 * at.z + m.shape.datum.y, -50.0 };
			const lab::trace::Landing l = lab::trace::trace(m.shape, from, Vec3{ 0.0, 0.0, 1.0 }, 60.0, clear);
			INFO("s " << s);
			CHECK(l.chord[lab::trace::CORE] == 0.0);
			CHECK(l.meetings == 0);
		}
		// closed: rays from every side, bent as water bends them
		std::mt19937_64 random(174);
		std::uniform_real_distribution<double> unit(0.0, 1.0);
		int went_in = 0, slivers = 0;
		for (int i = 0; i < 2000; ++i) {
			const double s = (0.3 + 0.97 * unit(random) * (ends - 0.3)) / 100.0;
			const chem::Point3 on = m.path.point(s);
			const Vec3 aim{ 100.0 * on.x + m.shape.datum.x + 0.3 * (unit(random) - 0.5), 100.0 * on.z + m.shape.datum.y + 0.3 * (unit(random) - 0.5), 0.6 * (unit(random) - 0.5) };
			const double around = 6.283185307179586 * unit(random), up = std::acos(2.0 * unit(random) - 1.0);
			Vec3 way{ std::sin(up) * std::cos(around), std::cos(up), std::sin(up) * std::sin(around) };
			if (way.z < 0.0) {
				way = Vec3{ -way.x, -way.y, -way.z };
			}
			const Vec3 from{ aim.x - 30.0 * way.x, aim.y - 30.0 * way.y, aim.z - 30.0 * way.z };
			const lab::trace::Landing l = lab::trace::trace(m.shape, from, way, 60.0, water);
			CHECK(l.astray == 0);
			if (l.meetings > 0) {
				++went_in;
				slivers += l.mismatched > 0 || !(l.chord[lab::trace::CORE] > 0.0) ? 1 : 0;
			}
		}
		CHECK(went_in > 1000);
		CHECK(slivers * 200 < went_in);
	}
}
