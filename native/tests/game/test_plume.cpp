// A buoyant plume (GAME_SPEC §12.5, Heat shimmer, Stage 319; lab/plume.hpp): its heat carried up and spread, never lost.
#include "chem/math.hpp"
#include "lab/plume.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

namespace pl = lab::plume;

namespace {
std::vector<double> heights() {
	std::vector<double> z;
	for (double m = 0.002; m < 5.0; m *= 1.25) {
		z.push_back(m);
	}
	return z;
}
} // namespace

TEST_CASE("plume: its heat flux through every height is its source's heat, hot or cold, small or large; and the check fires on one that is not (Stage 319)") {
	for (const double w : { 1.0, 40.0, 876.0, 5000.0 }) {
		const pl::Plume p{ w, 293.15 };
		CHECK_MESSAGE(pl::check_heat(p, heights()).empty(), pl::check_heat(p, heights()));
	}
	// (a cold one where it is no colder than the absolute zero would leave it: near its origin it could not carry it)
	const pl::Plume cold{ -30.0, 293.15 };
	std::vector<double> over;
	for (const double z : heights()) {
		if (pl::at(cold, z).excess > -0.9) {
			over.push_back(z);
		}
	}
	CHECK(over.size() > 15);
	CHECK_MESSAGE(pl::check_heat(cold, over).empty(), pl::check_heat(cold, over));
	// (its self-test: a plume whose deficit is a tenth too much at one height carries a tenth too much there)
	const pl::Plume p{ 876.0, 293.15 };
	pl::Slice s = pl::at(p, 0.3);
	s.delta *= 1.1;
	CHECK(std::abs(pl::flux_w(p, s) / 876.0 - 1.1) < 1e-9);
	pl::Plume wrong = p;
	wrong.heat_w = 900.0;
	CHECK(std::abs(pl::flux_w(p, pl::at(wrong, 0.3)) - 876.0) > 10.0);
	// (Stage 1508) and the check fires on it: the slice a tenth too deep at 0.3 m among good ones, named by its height
	std::vector<std::pair<double, pl::Slice>> slices;
	for (const double z : { 0.1, 0.3, 1.0 }) {
		slices.emplace_back(z, pl::at(p, z));
	}
	CHECK(pl::check_heat(p, slices).empty());
	slices[1].second = s;
	const std::string said = pl::check_heat(p, slices);
	CHECK_MESSAGE(said.find(" at 0.3 m") != std::string::npos, said);
}

TEST_CASE("plume: its centre is never as hot as nothing, nor colder than the absolute zero: its contrast falls as it rises, its width grows (Stage 319)") {
	const pl::Plume p{ 876.0, 293.15 };
	double was_delta = 1.0, was_radius = 0.0;
	for (const double z : heights()) {
		const pl::Slice s = pl::at(p, z);
		CHECK(s.delta > 0.0);
		CHECK(s.delta < 1.0);
		CHECK(s.delta < was_delta);
		CHECK(s.radius_m > was_radius);
		was_delta = s.delta;
		was_radius = s.radius_m;
	}
	const pl::Slice cold = pl::at(pl::Plume{ -30.0, 293.15 }, 0.01);
	CHECK(cold.delta < 0.0);
	CHECK(cold.excess > -1.0);
}

TEST_CASE("plume: Heskestad's centreline excess, which its speed and widths are his: within 5 % of it at every height, its mean heat kept (Stage 319)") {
	for (const double w : { 50.0, 876.0, 5000.0 }) {
		const pl::Plume p{ w, 293.15 };
		for (const double z : { 0.05, 0.2, 0.5, 1.0, 2.0 }) {
			const double ours = pl::at(p, z).excess * p.room_k, his = pl::heskestad_k(p, z);
			CHECK_MESSAGE(std::abs(ours / his - 1.0) < 0.05, w << " W at " << z << " m: " << ours << " K, Heskestad's " << his << " K");
		}
	}
	// a 1 kW Bunsen's (its convective 876 W) 30 cm over its virtual origin: some 150 K over the room (McCaffrey's plume
	// region's order)
	const double k = pl::at(pl::Plume{ 876.0, 293.15 }, 0.3).excess * 293.15;
	MESSAGE("876 W, 30 cm over its origin: " << k << " K over the room");
	CHECK(k > 100.0);
	CHECK(k < 250.0);
}

TEST_CASE("plume: a line of sight's share of its turbulence and its eddies' steepness from its intensity and their size; its virtual origin over a 1 kW Bunsen's 13 mm bore some 7 cm, CFAST's (Stage 319)") {
	MESSAGE("its column's fluctuation " << pl::fluctuation() << " of its mean's, its eddies " << pl::eddy_cycles() << " cycles a width");
	CHECK(pl::fluctuation() > 0.1);
	CHECK(pl::fluctuation() < 0.2);
	CHECK(pl::eddy_cycles() > 1.0);
	CHECK(pl::eddy_cycles() < 1.6);
	const double z0 = pl::origin_m(pl::Plume{ 876.0, 293.15 }, 973.0, 0.013);
	MESSAGE("its virtual origin " << z0 << " m");
	CHECK(std::abs(z0 - 0.07) < 0.005);
}

TEST_CASE("plume: an area source's origin is where its plume is that wide, its law's hottest where its excess is that; its gas's travel adds up; it is drawn higher the more heat it carries (Stage 319)") {
	const pl::Plume p{ 400.0, 293.15 };
	for (const double r : { 0.005, 0.03, 0.2 }) {
		CHECK(std::abs(pl::at(p, pl::zeta_for_radius(p, r)).radius_m / r - 1.0) < 1e-6);
	}
	for (const double e : { 0.1, 900.0 / 293.15, 12.0 }) {
		CHECK(std::abs(pl::at(p, pl::zeta_for_excess(p, e)).excess / e - 1.0) < 1e-9);
	}
	const pl::Plume cold{ -40.0, 293.15 };
	CHECK(std::abs(pl::at(cold, pl::zeta_for_excess(cold, -0.05)).excess / -0.05 - 1.0) < 1e-9);
	CHECK(pl::zeta_for_excess(p, -0.05) == 0.0);
	CHECK(std::abs(pl::travel_s(p, 0.1, 0.3) + pl::travel_s(p, 0.3, 0.9) - pl::travel_s(p, 0.1, 0.9)) < 1e-12);
	CHECK(pl::travel_s(p, 0.1, 0.3) > 0.0);
	const double n = 2.7e-4;
	CHECK(pl::reach_m(pl::Plume{ 50.0, 293.15 }, n, 0.5) < pl::reach_m(pl::Plume{ 876.0, 293.15 }, n, 0.5));
	// at its reach its steepest bends by least_rad
	const pl::Plume b{ 876.0, 293.15 };
	const double z = pl::reach_m(b, n, 0.5), bend = n * pl::at(b, z).delta * 1.5203469010662807 * 1.5;
	CHECK(std::abs(bend / pl::constants().least_rad - 1.0) < 1e-6);
}

TEST_CASE("plume: where it is as wide as its source is what eighty halvings of its whole law found, to the bit (Stage 559)") {
	int differ = 0;
	for (const double heat : { -40.0, -0.3, 0.02, 1.7, 60.0, 1500.0 }) {
		for (const double radius : { 1e-4, 0.0031, 0.02, 0.0352, 0.14 }) {
			const lab::plume::Plume p{ heat, 293.15 };
			double lo = -14.0, hi = 6.0;
			for (int i = 0; i < 80; ++i) {
				const double mid = 0.5 * (lo + hi);
				(lab::plume::at(p, chem::portable::exp(mid)).radius_m < radius ? lo : hi) = mid;
			}
			differ += lab::plume::zeta_for_radius(p, radius) != chem::portable::exp(0.5 * (lo + hi)) ? 1 : 0;
		}
	}
	CHECK(differ == 0);
}
