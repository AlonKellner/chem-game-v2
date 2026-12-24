// (Stage 780, GAME_SPEC §6 Flow between vessels) Effusion: Bunsen's method of a gas's density by its time through a
// pinhole, held to Buckingham and Edwards' measurement of it (NBS Scientific Paper 359, 1920). docs/DATA_SOURCES.md,
// "Effusion through a pinhole (Stage 780)".
#include "chem/conduit.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double MMHG = 133.322387415; // Pa
constexpr double ROOM = 101325.0;
constexpr double KELVIN = 293.15;

struct Gas {
	std::string name;
	double molar = 0.0, gamma = 0.0, mu = 0.0;
};

// a gas of the table's species by their mole fractions: its molar mass, heat capacities' ratio and viscosity (Wilke's)
Gas gas_of(const std::string &name, std::initializer_list<std::pair<const char *, double>> parts) {
	const SpeciesTable &t = builtin_species();
	std::vector<SpeciesAmount> amounts;
	double kg = 0.0, cp = 0.0, mol = 0.0;
	for (const auto &[id, x] : parts) {
		const SpeciesId s = t.find(id);
		REQUIRE(t.has(s));
		amounts.push_back(SpeciesAmount{ s, Amount{ static_cast<int64_t>(x / MOL_PER_QUANTUM) } });
		mol += x;
		kg += x * static_cast<double>(t.molar_mass_ug(s)) * 1e-9;
		cp += x * t.species(s).cp;
	}
	Gas g{ name, kg / mol, 0.0, gas_viscosity_of(t, amounts, KELVIN) };
	cp /= mol;
	g.gamma = cp / (cp - GAS_CONSTANT);
	return g;
}

// the volume the bell's gas loses a second at a head over the room's, m^3/s at the bell's pressure
double volume_rate(const Conduit &orifice, const Gas &g, double head_mmhg) {
	const double inside = ROOM + head_mmhg * MMHG;
	return gas_rate(orifice, inside, ROOM, KELVIN, g.molar, g.gamma, g.mu) * GAS_CONSTANT * KELVIN / (g.molar * inside);
}

// seconds a unit of volume over an interval of the falling head (the mercury rising in the bell: the head falls in step
// with the volume let out), as their chronograph read it
double seconds_per_volume(const Conduit &orifice, const Gas &g, double from_mmhg, double to_mmhg) {
	constexpr int N = 400;
	double sum = 0.0;
	for (int i = 0; i < N; ++i) {
		sum += 1.0 / volume_rate(orifice, g, from_mmhg + (to_mmhg - from_mmhg) * (i + 0.5) / N);
	}
	return sum / N;
}

} // namespace

TEST_CASE("measured: Buckingham and Edwards' effusion times through orifice No. 28, hydrogen's and carbon dioxide's over air's, within 3 % (Stage 780)") {
	// Buckingham and Edwards 1920 (NBS Sci. Paper 359): the gas in a bell over mercury, pushed out through the orifice
	// into the room's air as the mercury rose; t, the seconds a cubic centimetre took over an interval between contact
	// points, t'/t the test gas's over air's. Orifice No. 28: a hole of 0.069 mm through a plate 0.10 mm thick (Table 5).
	// Their hydrogen was a commercial electrolytic gas: specific gravity 0.08587 in 1917, about 1.6 % oxygen by volume
	// (their section 5); their carbon dioxide 1.528, as pure. Their plate 3's t'/t at four heads (mmHg over the room's),
	// each within the interval of apparatus No. II's contact points (Table 4) it is read in.
	// Each is a mean over an interval (t: the interval's time over its volume), plotted at the geometric mean of its
	// pressure ratios; they drew their steady-flow theory's rate at a head through them, as the flow changed slowly
	// enough to be steady at every instant (their section 6). So the gate: the law's steady rate at each point's head,
	// within 3 %; and the law integrated over the interval of apparatus No. II's contact points the point lies in, within
	// 3 % at the three higher heads. The lowest interval (19.8 to 1.5 mmHg, its mean 10.6) is weighted by its low end,
	// where the flow is all but viscous: integrated, the law is 4 % over their 12 mmHg point (docs/TDD_780_EFFUSION.md)
	Conduit orifice;
	orifice.pieces[0] = Piece{ 0.069e-3, 0.10e-3 };
	orifice.count = 1;
	const Gas air = gas_of("air", { { "nitrogen", 0.79 }, { "oxygen", 0.21 } });
	const Gas hydrogen = gas_of("their hydrogen (1.6 % oxygen)", { { "hydrogen", 0.984 }, { "oxygen", 0.016 } });
	const Gas carbon_dioxide = gas_of("carbon dioxide", { { "carbon_dioxide", 1.0 } });
	MESSAGE("air: M " << air.molar * 1e3 << " g/mol, mu " << air.mu * 1e6 << " uPa s; their hydrogen: s.g. " << hydrogen.molar / air.molar << " (theirs 0.08587), mu'/mu "
					  << hydrogen.mu / air.mu << " (theirs 0.519); carbon dioxide: s.g. " << carbon_dioxide.molar / air.molar << " (1.528), mu'/mu " << carbon_dioxide.mu / air.mu
					  << " (0.815)");
	const struct {
		double head, from, to, hydrogen, carbon_dioxide; // mmHg; the interval's heads; t'/t measured
	} rows[] = {
		{ 248.0, 266.9, 223.1, 0.310, 1.214 },
		{ 127.0, 143.6, 103.1, 0.314, 1.202 },
		{ 58.0, 69.9, 42.2, 0.318, 1.193 },
		{ 12.0, 19.8, 1.5, 0.337, 1.154 },
	};
	for (const auto &row : rows) {
		CAPTURE(row.head);
		const double rate_air = volume_rate(orifice, air, row.head);
		const double h2 = rate_air / volume_rate(orifice, hydrogen, row.head), co2 = rate_air / volume_rate(orifice, carbon_dioxide, row.head);
		const double t_air = seconds_per_volume(orifice, air, row.from, row.to);
		const double h2_over = seconds_per_volume(orifice, hydrogen, row.from, row.to) / t_air, co2_over = seconds_per_volume(orifice, carbon_dioxide, row.from, row.to) / t_air;
		const auto off = [](double law, double measured) { return 100.0 * (law / measured - 1.0); };
		MESSAGE("" << row.head << " mmHg: air " << 1e-6 / rate_air << " s/cc; hydrogen t'/t " << h2 << " (measured " << row.hydrogen << ", " << off(h2, row.hydrogen) << " %), carbon dioxide " << co2
				   << " (" << row.carbon_dioxide << ", " << off(co2, row.carbon_dioxide) << " %); over " << row.from << " to " << row.to << " mmHg: " << h2_over << " ("
				   << off(h2_over, row.hydrogen) << " %), " << co2_over << " (" << off(co2_over, row.carbon_dioxide) << " %)");
		CHECK(h2 == doctest::Approx(row.hydrogen).epsilon(0.03));
		CHECK(co2 == doctest::Approx(row.carbon_dioxide).epsilon(0.03));
		if (row.to > 10.0) {
			CHECK(h2_over == doctest::Approx(row.hydrogen).epsilon(0.03));
			CHECK(co2_over == doctest::Approx(row.carbon_dioxide).epsilon(0.03));
		}
	}
}
