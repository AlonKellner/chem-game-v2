// (Stage 100, GAME_SPEC §6, Tubes; §13, A thermometer of mercury in glass) A thermometer in the core: a sealed bulb
// of mercury, a capillary over it closed at its top with nothing over the thread, and its glass's growth a plunger
// held where the glass's temperature puts it. Its thread's end is where the mercury's volume over the bulb's puts it.
// Every invariant on every step.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/path.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double ML = 1e-6, CM = 1e-2, MM = 1e-3; // m^3, m, m
constexpr double ICE = 273.15, STEAM = 373.15;
// borosilicate glass 3.3 (ISO 3585; SCHOTT's DURAN sheet): its mean linear expansion from 20 to 300 C, per kelvin
constexpr double GLASS = 3.3e-6;

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

std::vector<Reaction> equilibria() {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			out.push_back(r);
		}
	}
	return out;
}

void run(Simulation &sim, int steps) {
	sim.set_checking(false);
	for (int i = 0; i < steps; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
	}
}

double mercury_m3(double kelvin) {
	return molar_volume_at(builtin_species(), builtin_species().species(builtin::mercury), kelvin);
}

// mercury that fills `volume` at a temperature, sealed
CellState mercury(const SpeciesTable &table, double volume, double kelvin) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	s.amount[static_cast<size_t>(builtin::mercury.index)] = mol(volume / mercury_m3(kelvin)).quanta;
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = volume;
	double joule = 0.0;
	REQUIRE(energy_at(table, s, &m, kelvin, joule));
	s.energy = std::llround(joule / JOULE_PER_QUANTUM);
	return s;
}

// a span with nothing in it: E = U + P_atm V
CellState nothing(const SpeciesTable &table, double volume) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	s.energy = std::llround(P_ATMOSPHERE * volume / JOULE_PER_QUANTUM);
	return s;
}

// A thermometer: a bulb of `bulb` m^3 at 20 C, a stem of `stem` m with a bore of `bore` m, its mercury's thread
// `first` m up the stem at the ice point; three baths (ice, 50 C, steam), the one it stands in set by `into`.
struct Thermometer {
	Simulation sim;
	CellId bulb;
	EdgeId work;
	int tube = -1;
	double bulb_m3 = 0.0, section = 0.0, stem = 0.0, mol_hg = 0.0;
	std::vector<std::vector<EdgeId>> touches; // [bath][the bulb, then each of the stem's cells]
	bool grows = false;

	// the bulb's volume with its glass at a temperature
	double bulb_at(double kelvin) const { return grows ? bulb_m3 * (1.0 + 3.0 * GLASS * (kelvin - 293.15)) : bulb_m3; }
	// where the thread ends along the stem, m (its mercury's cells' spans)
	double thread() const {
		const World &w = sim.world();
		const Tube &t = w.tubes()[static_cast<size_t>(tube)];
		double at = 0.0, end = 0.0;
		for (const CellId c : t.cells) {
			const double volume = w.meta(c).volume;
			at += volume / t.section();
			if (volume > 0.0 && w.snapshot_cell(c).amount[static_cast<size_t>(builtin::mercury.index)] > 0) {
				end = at;
			}
		}
		return end;
	}
	// and where the mercury's own volume over the bulb's puts it, all of it at one temperature
	double told(double kelvin) const { return (mol_hg * mercury_m3(kelvin) - bulb_at(kelvin)) / section; }
	// It stands in a bath: the bulb through its thin glass, 1 W/K; each stretch of the stem's thread through the stem's
	// glass, a cylinder 6 mm across about the bore, 2 pi k / ln(r_o / r_i) = 2.5 W/K a metre of it (k 1.2 W/m/K). Set
	// before every step: the stretches move.
	size_t bath = 0;
	void touch() {
		World &w = sim.world();
		const Tube &t = w.tubes()[static_cast<size_t>(tube)];
		const double a_metre = 2.0 * 3.14159265358979323846 * 1.2 / std::log(3.0 * MM / (0.5 * t.bore));
		for (size_t k = 0; k < touches.size(); ++k) {
			for (size_t i = 0; i < touches[k].size(); ++i) {
				const double conductance = k != bath ? 0.0 : i == 0 ? 1.0 : a_metre * w.meta(t.cells[i - 1]).volume / t.section();
				if (w.edges()[static_cast<size_t>(touches[k][i].index)].conductance != conductance) {
					REQUIRE(w.set_conductance(touches[k][i], conductance) == Refusal::None);
				}
			}
		}
	}
	void into(size_t which) {
		bath = which;
		touch();
	}
	void steps(int count) {
		for (int i = 0; i < count; ++i) {
			touch();
			if (grows) { // its glass at its mercury's temperature
				glass(bulb_kelvin());
			}
			run(sim, 1);
		}
	}
	double bulb_kelvin() const {
		double kelvin = 0.0;
		REQUIRE(sim.world().temperature(bulb, kelvin));
		return kelvin;
	}
	void glass(double kelvin) {
		World &w = sim.world();
		Piston p = w.meta(bulb).piston;
		p.area = 1e-4;
		p.friction = 0.0;
		p.drag = 1.0;
		p.least = 0.9 * bulb_m3;
		p.most = 1.1 * bulb_m3;
		p.held = true;
		p.target = bulb_at(kelvin);
		p.hand_most = 1e4;
		p.work = work;
		REQUIRE(w.set_piston(bulb, p) == Refusal::None);
	}
};

Thermometer thermometer(double bulb_m3, double bore, double stem, double first, bool grows) {
	World::Builder b(builtin_species());
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const std::vector<CellId> baths{ b.add_reservoir("ice", ICE), b.add_reservoir("warm", 323.15), b.add_reservoir("steam", STEAM) };
	const double section = 0.25 * 3.14159265358979323846 * bore * bore;
	const double at_ice = grows ? bulb_m3 * (1.0 + 3.0 * GLASS * (ICE - 293.15)) : bulb_m3;
	const CellId bulb = b.add_rigid_cell("bulb", at_ice);
	b.set_amount(bulb, builtin::mercury, mol(at_ice / mercury_m3(ICE)));
	b.set_temperature(bulb, ICE);
	std::vector<std::vector<EdgeId>> touches(baths.size());
	for (size_t k = 0; k < baths.size(); ++k) {
		touches[k].push_back(b.add_edge(bulb, baths[k], PHASES_NONE, 0.0));
	}
	const EdgeId work = b.add_edge(mains, bulb, PHASES_NONE, 0.0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Thermometer t{ Simulation(std::move(*built), equilibria()), bulb, work, -1, bulb_m3, section, stem, 0.0, {}, grows };
	World &w = t.sim.world();
	t.tube = w.add_tube("stem", straight_path({ 0, 0, 2 * CM }, { 0, 0, 2 * CM + stem }), bore, 8);
	REQUIRE(t.tube >= 0);
	const std::vector<CellId> cells = w.tubes()[static_cast<size_t>(t.tube)].cells;
	std::vector<double> spans(cells.size(), 0.0);
	spans[0] = section * first;
	spans[1] = section * (stem - first);
	REQUIRE(w.supply(cells[0], mercury(w.species(), spans[0], ICE)) == Refusal::None);
	REQUIRE(w.supply(cells[1], nothing(w.species(), spans[1])) == Refusal::None);
	REQUIRE(w.span_tube(t.tube, spans) == Refusal::None);
	for (size_t k = 0; k < baths.size(); ++k) {
		for (const CellId c : cells) {
			EdgeId edge;
			REQUIRE(w.connect(c, baths[k], PHASES_NONE, &edge, 0.0) == Refusal::None);
			touches[k].push_back(edge);
		}
	}
	t.touches = touches;
	REQUIRE(w.join_tube(t.tube, false, bulb, 0.0) == Refusal::None);
	t.mol_hg = static_cast<double>(w.snapshot_cell(bulb).amount[static_cast<size_t>(builtin::mercury.index)] + w.snapshot_cell(cells[0]).amount[static_cast<size_t>(builtin::mercury.index)]) * MOL_PER_QUANTUM;
	if (grows) {
		t.glass(ICE);
	}
	t.into(0);
	return t;
}

} // namespace

TEST_CASE("thermometer: a sealed bulb of 0.62 mL of mercury with a closed capillary of 0.3 mm over it, in ice, at 50 C and in steam: its thread's end is where the mercury's volume over the bulb's puts it, 1.6 mm a kelvin; it stands in each (Stage 100)") {
	Thermometer t = thermometer(0.62 * ML, 0.3 * MM, 20 * CM, 2 * CM, false);
	const double kelvins[3] = { ICE, 323.15, STEAM };
	double at[3] = { 0.0, 0.0, 0.0 };
	for (size_t k = 0; k < 3; ++k) {
		t.into(k);
		t.steps(1800);
		const double then = t.thread();
		t.steps(300);
		at[k] = t.thread();
		double bulb_k = 0.0;
		REQUIRE(t.sim.world().temperature(t.bulb, bulb_k));
		MESSAGE("at " << kelvins[k] - 273.15 << " C: the thread's end " << at[k] / MM << " mm up the stem (told: " << t.told(kelvins[k]) / MM << "); the bulb at " << bulb_k - 273.15 << " C");
		CHECK(std::fabs(bulb_k - kelvins[k]) < 1e-3);
		CHECK(std::fabs(at[k] - then) < 1e-3 * MM); // it stands
		// (told at the room's pressure: the mercury stands at a tenth of that, the stem's weight and its end's push over
		// nothing, and is 4 parts in a million the larger for it: 0.03 mm of thread)
		CHECK(std::fabs(at[k] - t.told(kelvins[k])) < 0.05 * MM);
	}
	CHECK((at[2] - at[0]) / 100.0 == doctest::Approx(1.59 * MM).epsilon(0.02));
	CHECK(t.sim.closure_misses() == 0);
}

TEST_CASE("thermometer: its glass grows with it, borosilicate's 3.3e-6 /K a length: the thread shows the mercury's expansion less the bulb's, 1.73e-4 /K of the bulb; its scale made at the ice point and the steam point and divided evenly reads at 50 C what the model's own mercury and glass give, 49.84 C: mercury's expansion bends and this glass's does not (Stage 100)") {
	Thermometer t = thermometer(0.62 * ML, 0.3 * MM, 20 * CM, 2 * CM, true);
	const double kelvins[3] = { ICE, 323.15, STEAM };
	double at[3] = { 0.0, 0.0, 0.0 };
	for (size_t k = 0; k < 3; ++k) {
		t.into(k);
		t.steps(1800);
		const double then = t.thread();
		t.steps(300);
		at[k] = t.thread();
		MESSAGE("at " << kelvins[k] - 273.15 << " C: the thread's end " << at[k] / MM << " mm up the stem (told: " << t.told(kelvins[k]) / MM << "); its bulb " << t.sim.world().piston_volume(t.bulb) / ML << " mL");
		CHECK(std::fabs(t.bulb_kelvin() - kelvins[k]) < 1e-3);
		CHECK(std::fabs(at[k] - then) < 1e-3 * MM);
		CHECK(std::fabs(at[k] - t.told(kelvins[k])) < 0.05 * MM);
		CHECK(t.sim.world().piston_volume(t.bulb) == doctest::Approx(t.bulb_at(kelvins[k])).epsilon(1e-9));
	}
	// what the thread shows of the bulb's volume, a kelvin: its mercury's growth (all of it: the stem's 0.2 % with the
	// bulb's, and filled at the ice point a bulb's worth then, 0.34 % more by 20 C) less the glass's three lengths
	const double apparent = (at[2] - at[0]) * t.section / (0.62 * ML * 100.0);
	const double mercurys = (mercury_m3(STEAM) - mercury_m3(ICE)) / (mercury_m3(293.15) * 100.0);
	const double grows = (t.mol_hg * (mercury_m3(STEAM) - mercury_m3(ICE)) - (t.bulb_at(STEAM) - t.bulb_at(ICE))) / (0.62 * ML * 100.0);
	MESSAGE("the thread shows " << apparent << " /K of the bulb (its mercury and glass: " << grows << "); mercury's mean expansion from 0 to 100 C " << mercurys << " /K, the glass's " << 3.0 * GLASS);
	CHECK(apparent == doctest::Approx(grows).epsilon(1e-3)); // (the mercury pressed a little the more as it climbs)
	CHECK(grows == doctest::Approx(1.0057 * mercurys - 3.0 * GLASS).epsilon(1e-3));
	// the maker's scale: two marks, a hundred even divisions between
	const double reads = 100.0 * (at[1] - at[0]) / (at[2] - at[0]);
	const double by_volumes = 100.0 * (t.told(323.15) - t.told(ICE)) / (t.told(STEAM) - t.told(ICE));
	MESSAGE("at 50 C it reads " << reads << " C (by the volumes: " << by_volumes << ")");
	CHECK(std::fabs(reads - by_volumes) < 0.02);
	// (with a glass that grows evenly the mercury's own bend is what is left, 0.16 C; a real one's glass bends too,
	// and its scale's error there is by both)
	CHECK(std::fabs(reads - 49.84) < 0.03);
	CHECK(t.sim.closure_misses() == 0);
}

TEST_CASE("thermometer: taken from ice into a bath at 50 C its bulb follows as a first-order thing, its mercury's heat capacity over its glass's conductance, 1.18 s: 63 % of the way after that long, and the thread with it (Stage 100)") {
	Thermometer t = thermometer(0.62 * ML, 0.3 * MM, 20 * CM, 2 * CM, false);
	t.steps(600);
	const double from = t.thread();
	// (its mercury warms at its pressure, the stem taking what it grows by: the heat capacity is that one, not the
	// sealed bulb's own at its volume, an eighth less for mercury)
	const double capacity = matter_sums(t.sim.world().species(), t.sim.world().snapshot_cell(t.bulb)).capacity;
	const double tau = capacity / 1.0; // J/K over W/K
	t.into(1);
	const double dt = t.sim.step_seconds();
	const int steps = static_cast<int>(std::lround(tau / dt));
	t.steps(steps);
	const double share = (t.bulb_kelvin() - ICE) / 50.0;
	const double thread_then = t.thread();
	t.steps(3000);
	const double thread_share = (thread_then - from) / (t.thread() - from);
	MESSAGE("its bulb's heat capacity " << capacity << " J/K: after " << steps * dt << " s it is " << 100.0 * share << " % of the way, its thread " << 100.0 * thread_share << " %");
	CHECK(share == doctest::Approx(1.0 - std::exp(-1.0)).epsilon(0.03));
	CHECK(thread_share == doctest::Approx(share).epsilon(0.03));
	CHECK(t.sim.closure_misses() == 0);
}

TEST_CASE("thermometer: a speck sealed over its mercury, a few quanta of its vapour at 9 K a quantum, runs none of its network short: what the bath gives the rest is as with no speck (Stage 419)") {
	// (Stage 419) the lab's thermometer: the space over its thread holds 8 quanta of mercury's vapour, a few kelvin off
	// what it touches. The heat it gives in a step is a part of a quantum, rounded to one, and that left it past the
	// network's extremes: the network (the bath, the bulb) ran a part of its step, three quarters, at steps a billionth
	// of a kelvin chose. A sealed cell is now held to its quanta's slack, as T1 holds every cell
	std::vector<double> gained;
	for (const bool speck : { false, true }) {
		CAPTURE(speck);
		World::Builder b(builtin_species());
		const CellId bath = b.add_reservoir("bath", 333.15);
		const CellId bulb = b.add_rigid_cell("bulb", 0.62 * ML);
		b.set_amount(bulb, builtin::mercury, mol(0.6 * ML / mercury_m3(290.0))).set_temperature(bulb, 290.0);
		b.add_edge(bulb, bath, PHASES_NONE, 1.0);
		CellId over;
		if (speck) {
			over = b.add_rigid_cell("over", 1e-8);
			const auto species = static_cast<size_t>(builtin_species().species_count());
			CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
			s.amount[static_cast<size_t>(builtin::mercury_vapour.index)] = 8;
			CellMeta m;
			m.rigid = true;
			m.sealed = true;
			m.volume = 1e-8;
			double joule = 0.0;
			REQUIRE(energy_at(builtin_species(), s, &m, 296.65, joule)); // (its energy's quanta put it at 23.6 C)
			b.set_amount(over, builtin::mercury_vapour, Amount{ 8 }).set_energy(over, Energy{ std::llround(joule / JOULE_PER_QUANTUM) });
			b.add_edge(over, bulb, PHASES_NONE, 1e-3);
		}
		std::string why;
		auto built = b.build(&why);
		REQUIRE_MESSAGE(built.has_value(), why);
		Simulation sim(std::move(*built), {});
		REQUIRE(sim.world().meta(bulb).sealed);
		if (speck) {
			REQUIRE(sim.world().meta(over).sealed);
			// a quantum, rounded from what it gives the bulb, takes it past the bulb: under the network's least
			const Thermal at = thermal_state(sim.world().species(), sim.world().snapshot_cell(over), &sim.world().meta(over));
			REQUIRE(at.defined);
			const double per_quantum = JOULE_PER_QUANTUM / at.heat_capacity, over_bulb = at.temperature - 290.0;
			MESSAGE("the speck " << over_bulb << " K over the bulb, " << per_quantum << " K a quantum");
			REQUIRE(over_bulb > 0.5 * per_quantum);
			REQUIRE(over_bulb < per_quantum);
		}
		const int64_t before = sim.world().energy(bulb).quanta;
		run(sim, 1);
		gained.push_back(static_cast<double>(sim.world().energy(bulb).quanta - before) * JOULE_PER_QUANTUM);
	}
	MESSAGE("the bulb's heat from the bath in a step: " << gained[0] << " J alone, " << gained[1] << " J under the speck");
	CHECK(gained[1] == doctest::Approx(gained[0]).epsilon(1e-6));
}
