// The circuit's nodal solve (GAME_SPEC §9, Stage 1283), apart from a world: the potassium iodide split's network as
// Stage 1179's step 23 found it (the supply lab, two graphite rods behind a porous divider at 0.3 A). The cathode's
// metal and terminal are tied to the rest only by interfaces at their limits and a supply at its current's limit, and
// carry the supply's whole imbalance: a Newton step of some 1e8 V on them, which the node-scaled step and the residual's
// squares stalled on (the step ended unsolved, J3 its only sign).
#include "chem/circuit.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace chem;

namespace {

CircuitBranch resistor(size_t p, size_t q, double ohms, double emf) {
	CircuitBranch b;
	b.kind = CircuitBranch::Kind::Resistor;
	b.p = p;
	b.q = q;
	b.ohms = ohms;
	b.emf = emf;
	return b;
}

CircuitBranch supply(size_t p, size_t q, double ohms, double volts, double amps) {
	CircuitBranch b;
	b.kind = CircuitBranch::Kind::Supply;
	b.p = p;
	b.q = q;
	b.ohms = ohms;
	b.volts = volts;
	b.amps = amps;
	return b;
}

// (both transfer coefficients a half: graphite's couples, data/electrodes.json)
CircuitBranch interface(size_t p, size_t q, double e_eq, double i0, double area, double limit_c, double limit_a, double kelvin) {
	CircuitBranch b;
	b.kind = CircuitBranch::Kind::Interface;
	b.p = p;
	b.q = q;
	b.e_eq = e_eq;
	b.i0 = i0;
	b.area = area;
	b.limit_c = limit_c;
	b.limit_a = limit_a;
	b.kelvin = kelvin;
	return b;
}

// nodes 0 and 1 the anode's and the cathode's metal, 2 and 3 the supply's terminals, 4 to 6 the liquid's cells, 7 to 10
// the rods' surfaces (the probe's numbers, every bit: 17 figures)
std::vector<CircuitBranch> step_23() {
	return {
		resistor(7, 4, 1.5558770022021753, 0),
		interface(0, 7, -0.33622040678362669, 1.1672155698519051e-08, 0.00064455308761702092, 0.028962732643381027, 0, 298.15034956295608),
		interface(0, 7, -0.33621647544958422, 0.0001, 0.00064455308761702092, NO_LIMIT, 0, 298.15034956295608),
		interface(0, 7, 0.42083407164450892, 41.666379285174592, 0.00064455308761702092, 0.0137336540510824, 1259.7092884887957, 298.15034956295608),
		resistor(8, 5, 106.41841583681564, 0),
		interface(0, 8, -0.39442595945384173, 3.1645569620253176e-09, 9.4246564338972209e-06, 0.022579387799014701, 0, 298.14557288455381),
		interface(0, 8, -0.39443337336860163, 0.0001, 9.4246564338972209e-06, NO_LIMIT, 0, 298.14557288455381),
		interface(0, 8, 0.42897860098658358, 57.195404863298613, 9.4246564338972209e-06, 0.074415399857330131, 3621.9872828181283, 298.14557288455381),
		resistor(9, 6, 1.5558537866888542, 0),
		interface(1, 9, -0.39420727437476477, 3.1645569620253176e-09, 0.00064455282723469552, 0.0078524077087813084, 0, 298.15079611491757),
		interface(1, 9, -0.3942088727065946, 0.0001, 0.00064455282723469552, NO_LIMIT, 0, 298.15079611491757),
		interface(1, 9, 0.33650679968398628, 13.64713479879398, 0.00064455282723469552, 0.0014733029695249351, 1259.7384727172116, 298.15079611491757),
		resistor(10, 5, 106.41841583681564, 0),
		interface(1, 10, -0.39442595945384173, 3.1645569620253176e-09, 9.4246564338972209e-06, 0.022579387799014701, 0, 298.14557288455381),
		interface(1, 10, -0.39443337336860163, 0.0001, 9.4246564338972209e-06, NO_LIMIT, 0, 298.14557288455381),
		interface(1, 10, 0.42897860098658358, 57.195404863298613, 9.4246564338972209e-06, 0.074415399857330131, 3621.9872828181283, 298.14557288455381),
		resistor(4, 6, 1.5656884731307057, -1.9319623747397798e-07),
		supply(2, 3, 0.001, 5.9855818476642231, 0.30271380791875463),
		resistor(2, 0, 0.033600000000000005, 0),
		resistor(3, 1, 0.033600000000000005, 0),
	};
}

// the current from p to q at v, by the branch's law (circuit.hpp's own for an interface)
double current(const CircuitBranch &b, const std::vector<double> &v) {
	const double dv = v[b.p] - v[b.q];
	switch (b.kind) {
	case CircuitBranch::Kind::Resistor:
		return (dv - b.emf) / b.ohms;
	case CircuitBranch::Kind::Supply:
		return -b.amps * std::tanh(std::clamp((b.volts - dv) / (b.ohms * b.amps), -40.0, 40.0));
	case CircuitBranch::Kind::Interface:
		return interface_current(b.i0, b.alpha_c, b.alpha_a, b.limit_c, b.limit_a, b.kelvin, dv - b.e_eq) * b.area;
	default:
		return 0.0;
	}
}

} // namespace

TEST_CASE("circuit: the supply lab's split at step 23 is solved, its cathode's metal and terminal tied to the rest only by interfaces at their limits (Stage 1283)") {
	// (the limits, set before reading: the supply passes its limit's current within a millionth, every node balanced
	// within a ten-billionth of it, the solve's own share; Stage 1179's step 23 ended unsolved, 12.0 A off, and so does
	// this network on main's solve before this stage: run 51693616315)
	const std::vector<CircuitBranch> branches = step_23();
	std::vector<double> v;
	REQUIRE(solve_circuit(branches, 11, v));
	REQUIRE(v.size() == 11);
	std::vector<double> into(11, 0.0);
	for (const CircuitBranch &b : branches) {
		const double i = current(b, v);
		into[b.p] -= i;
		into[b.q] += i;
	}
	const double through = current(branches[17], v), limit = branches[17].amps;
	MESSAGE("the supply passes ", through, " A at ", v[2] - v[3], " V; the cathode's metal at ", v[1], " V");
	CHECK(std::abs(through + limit) < 1e-6 * limit);
	CHECK(std::abs(current(branches[18], v) - limit) < 1e-6 * limit); // (the leads carry it)
	CHECK(std::abs(current(branches[19], v) + limit) < 1e-6 * limit);
	for (size_t n = 1; n < into.size(); ++n) { // (node 0 held at its first guess: what it passes is the rest's)
		CHECK(std::abs(into[n]) < 1e-10 * limit);
	}
}

TEST_CASE("circuit: the supply lab's split at step 23 is solved at every setting of its supply from 50 mA to 1 A, 2 V to 12 V, within a hundred rounds (Stage 1283)") {
	// (the node-scaled solve, main's before this stage, left 1 A at 12 V unsolved: run 51693616315)
	for (const double amps : { 0.05, 0.3, 1.0 }) {
		for (const double volts : { 2.0, 6.0, 12.0 }) {
			std::vector<CircuitBranch> branches = step_23();
			branches[17].amps = amps;
			branches[17].volts = volts;
			std::vector<double> v;
			CHECK_MESSAGE(solve_circuit(branches, 11, v), amps, " A, ", volts, " V");
		}
	}
}

TEST_CASE("circuit: a supply asked for more current than its electrodes pass runs at its voltage, the current what the anode's couples take (Stage 1303)") {
	// (graphite's anode has one couple that oxidizes, iodine's, at its limit: no more passes, whatever the volts. The
	// limits set before the run: the supply within a hundredth of a volt of its setting, the current the anode's interfaces'
	// limits less what they reduce, within a thousandth, every node balanced within the solve's own share)
	for (const double amps : { 1.0, 3.0, 10.0 }) {
		for (const double volts : { 12.0, 30.0, 60.0 }) {
			CAPTURE(amps);
			CAPTURE(volts);
			std::vector<CircuitBranch> branches = step_23();
			branches[17].amps = amps;
			branches[17].volts = volts;
			std::vector<double> v;
			REQUIRE(solve_circuit(branches, 11, v));
			double most = 0.0; // what the anode's couples take at most, A
			std::vector<double> into(11, 0.0);
			for (const CircuitBranch &b : branches) {
				const double i = current(b, v);
				into[b.p] -= i;
				into[b.q] += i;
				most += b.kind == CircuitBranch::Kind::Interface && b.p == 0 ? b.limit_a * b.area : 0.0;
			}
			const double through = -current(branches[17], v);
			MESSAGE(amps, " A at most, ", volts, " V: passes ", through, " A of the anode's ", most, " at ", v[2] - v[3], " V");
			CHECK(through < amps);
			CHECK(std::abs(through - most) < 1e-3 * most);
			CHECK(std::abs(v[2] - v[3] - volts) < 0.01);
			for (size_t n = 1; n < into.size(); ++n) {
				CHECK(std::abs(into[n]) < 1e-8 * through); // (CURRENT_STALLED's)
			}
		}
	}
}
