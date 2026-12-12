// chem_tool study tubes (Stage 95, GAME_SPEC §6, Tubes): a tube is a vessel, on the core alone. A turn's law against
// the measurements it is held to; a siphon's rate against its law and its end; a column of water and one of mercury
// closed at their tops against what the room's pressure holds up. Every invariant on every step.
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/invariants.hpp"
#include "chem/path.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

using namespace chem;

constexpr double PI = 3.14159265358979323846, GRAVITY = chem::STANDARD_GRAVITY, CM = 1e-2, MM = 1e-3, CM2 = 1e-4;

Amount mol(double n) {
	bool ok = false;
	return amount_from_mol(n, ok);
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

double molar_m3(SpeciesId liquid) {
	return molar_volume_at(builtin_species(), builtin_species().species(liquid), T0);
}

// an open upright cylinder of a liquid under air, in the room's contact
CellId add_cylinder(World::Builder &b, CellId room, CellId air, double area, double tall, double level, SpeciesId liquid, const char *name) {
	const double volume = area * tall, holds = area * level;
	const CellId cell = b.add_rigid_cell(name, volume);
	b.set_column(cell, area);
	const double n = 0.999 * P_ATMOSPHERE * (volume - holds) / (GAS_CONSTANT * T0);
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n)).set_amount(cell, builtin::oxygen, mol(0.21 * n));
	b.set_amount(cell, liquid, mol(holds / molar_m3(liquid)));
	b.set_temperature(cell, T0);
	b.add_edge(cell, room, PHASES_NONE, 2.0);
	b.add_edge(cell, air, PHASES_GAS, 0.0);
	return cell;
}

double level_of(const World &w, CellId cell, SpeciesId liquid, double area) {
	return static_cast<double>(w.snapshot_cell(cell).amount[static_cast<size_t>(liquid.index)]) * MOL_PER_QUANTUM * molar_m3(liquid) / area;
}

// a tube of one slug of a liquid, in the room's contact
int add_full(World &w, CellId air, const Path &path, double bore, SpeciesId liquid) {
	const SpeciesTable &table = w.species();
	const int tube = w.add_tube("tube", path, bore, 8);
	if (tube < 0) {
		return -1;
	}
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	const double whole = t.volume();
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	s.amount[static_cast<size_t>(liquid.index)] = mol(whole / molar_m3(liquid)).quanta;
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = whole;
	double joule = 0.0;
	if (!energy_at(table, s, &m, T0, joule)) {
		return -1;
	}
	s.energy = std::llround(joule / JOULE_PER_QUANTUM);
	std::vector<double> spans(t.cells.size(), 0.0);
	spans[0] = whole;
	if (w.supply(t.cells[0], s) != Refusal::None || w.span_tube(tube, spans) != Refusal::None) {
		return -1;
	}
	for (const CellId c : std::vector<CellId>(t.cells)) {
		w.connect(c, air, PHASES_NONE, nullptr, 0.2);
	}
	return tube;
}

struct Stands {
	double liquid = 0.0, over = 0.0; // the liquid's length along the tube from its foot, m; the pressure of what lies over it, Pa
};

Stands stands_of(const World &w, int tube, SpeciesId liquid) {
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	Stands out;
	bool past = false;
	for (const CellId c : t.cells) {
		const double volume = w.meta(c).volume;
		if (!(volume > 0.0)) {
			continue;
		}
		const double share = static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(liquid.index)]) * MOL_PER_QUANTUM * molar_m3(liquid) / volume;
		if (!past && share > 0.5) {
			out.liquid += volume / t.section();
		} else if (!past) {
			past = true;
			const Thermal th = thermal_state(w.species(), w.snapshot_cell(c), &w.meta(c));
			out.over = th.defined ? th.pressure : 0.0;
		}
	}
	return out;
}

int failures = 0;
uint64_t misses = 0;

StepTrace step(Simulation &sim) {
	StepTrace trace = sim.step();
	const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
	if (!v.empty() && failures < 5) {
		std::fprintf(stderr, "chem_tool: %s\n", v[0].c_str());
	}
	failures += static_cast<int>(v.size());
	return trace;
}

Simulation build(World::Builder &b) {
	std::string why;
	auto world = b.build(&why);
	if (!world) {
		std::fprintf(stderr, "chem_tool: %s\n", why.c_str());
		std::exit(1);
	}
	Simulation sim(std::move(*world), equilibria());
	sim.set_checking(false);
	return sim;
}

void turns() {
	std::printf("laminar flow in a curved pipe: its friction over a straight pipe's (White 1929's formula) against his table of the measurements:\n");
	std::printf("     De    ours   White's   difference\n");
	const double white[][2] = { { 11.6, 1.0 }, { 13.0, 1.014 }, { 17.0, 1.028 }, { 20.0, 1.045 }, { 25.0, 1.079 }, { 40.0, 1.189 }, { 60.0, 1.309 }, { 100.0, 1.503 }, { 200.0, 1.897 },
		{ 400.0, 2.48 }, { 600.0, 2.85 }, { 1000.0, 3.61 }, { 2000.0, 4.93 } };
	for (const auto &row : white) {
		std::printf("  %5.4g   %5.3f   %5.3f   %+6.2f %%\n", row[0], dean_ratio(row[0]), row[1], 100.0 * (dean_ratio(row[0]) / row[1] - 1.0));
	}
	std::printf("\nturbulent flow in a curved pipe: its friction's rise over a straight pipe's at Re 40 000 to 60 000 (Ito 1959's ratio) against Keulegan and Beij's measurements:\n");
	std::printf("   a/R x 1e4    ours   measured\n");
	const double beij[][2] = { { 2.04e-4, 0.010 }, { 4.45e-4, 0.006 }, { 8.07e-4, 0.011 }, { 12.8e-4, 0.010 }, { 18.2e-4, 0.017 }, { 24.2e-4, 0.028 }, { 36.3e-4, 0.042 }, { 45.3e-4, 0.058 },
		{ 57.2e-4, 0.057 }, { 69.7e-4, 0.073 } };
	for (const auto &row : beij) {
		double mean = 0.0;
		for (const double re : { 4.0e4, 5.0e4, 6.0e4 }) {
			mean += (curved_friction(re, row[0]) / friction_factor(re) - 1.0) / 3.0;
		}
		std::printf("     %6.2f    %5.3f    %5.3f\n", row[0] * 1e4, mean, row[1]);
	}
	std::printf("\na quarter turn of 2 cm in a 5 mm bore, water: what it adds to the straight tube's loss, in velocity heads:\n       Re    De    heads\n");
	for (const double re : { 30.0, 100.0, 300.0, 1000.0, 3000.0, 10000.0, 30000.0 }) {
		std::printf("  %7.0f  %5.0f  %7.4f\n", re, re * std::sqrt(0.125), turn_heads(5e-3, 0.02, 0.5 * PI * 0.02, re));
	}
}

void siphon() {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, T0);
	const double area = 20.0 * CM2;
	const CellId high = add_cylinder(b, room, air, area, 30 * CM, 22 * CM, builtin::water, "high");
	const CellId low = add_cylinder(b, room, air, area, 30 * CM, 6 * CM, builtin::water, "low");
	Simulation sim = build(b);
	World &w = sim.world();
	const Point3 pts[4] = { { 0, 0, 0.02 }, { 0, 0, 0.35 }, { 0.2, 0, 0.35 }, { 0.2, 0, 0.02 } };
	const PathVertex v[4] = { { pts[0], 0.0 }, { pts[1], 2 * CM }, { pts[2], 2 * CM }, { pts[3], 0.0 } };
	const Path path(v);
	const double bore = 5 * MM;
	const int tube = add_full(w, air, path, bore, builtin::water);
	w.join_tube(tube, false, high, 2 * CM);
	w.join_tube(tube, true, low, 2 * CM);
	Stretch all;
	all.bore = bore;
	all.to = path.length();
	all.out = true;
	for (const PathPiece &piece : path.pieces()) {
		if (piece.radius > 0.0) {
			all.turns.push_back(Turn{ piece.radius, piece.length });
		}
	}
	const double density = 0.018015268 / molar_m3(builtin::water);
	std::printf("\na siphon: an arch of 5 mm bore, %.1f cm long, full of water, over 35 cm between two cylinders of 20 cm^2 at 22 and 6 cm:\n", path.length() / CM);
	std::printf("     time   the higher   the lower   it runs at   its law for the weight between them\n        s           cm          cm          g/s          g/s\n");
	for (int i = 0; i < 60 * 150; ++i) {
		const double gap = level_of(w, high, builtin::water, area) - level_of(w, low, builtin::water, area);
		const StepTrace trace = step(sim);
		if (i % (60 * 10) == 0 || i == 60 * 150 - 1) {
			double rate = 0.0, viscosity = 1e-3;
			for (const Crossed &x : trace.crossed) {
				if (x.from == high) {
					rate = x.rate;
					viscosity = x.viscosity;
				}
			}
			const double law = gap > 0.0 ? stretch_rate(all, density * density * GRAVITY * gap, viscosity, density * GRAVITY * sim.step_seconds() * 2.0 / area) : 0.0;
			std::printf("  %7.1f     %8.4f    %8.4f     %8.4f     %8.4f\n", i / 60.0, level_of(w, high, builtin::water, area) / CM, level_of(w, low, builtin::water, area) / CM, rate * 1e3, law * 1e3);
		}
	}
	misses += sim.closure_misses();
}

void column(SpeciesId liquid, const char *name, double tall, double molar_kg, double seconds) {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, T0);
	const double area = 50.0 * CM2;
	const CellId dish = add_cylinder(b, room, air, area, 20 * CM, 5 * CM, liquid, "dish");
	Simulation sim = build(b);
	World &w = sim.world();
	const PathVertex v[2] = { { { 0, 0, 1 * CM }, 0.0 }, { { 0, 0, 1 * CM + tall }, 0.0 } };
	const Path path(v);
	const int tube = add_full(w, air, path, 5 * MM, liquid);
	w.join_tube(tube, false, dish, 1 * CM);
	const double density = molar_kg / molar_m3(liquid);
	std::printf("\na tube of %s, %.2f m, closed at its top, its foot in a dish of it:\n", name, tall);
	std::printf("     time   the column over the dish   what lies over it   (P_atm - that) / (rho g)\n        s                        m                  Pa                          m\n");
	const int steps = static_cast<int>(seconds * 60.0);
	for (int i = 0; i < steps; ++i) {
		step(sim);
		if (i == 0 || i == 5 || i == 29 || i == 59 || i == 299 || i == steps / 2 || i == steps - 1) {
			const Stands now = stands_of(w, tube, liquid);
			const double over = path.height(now.liquid) - level_of(w, dish, liquid, area);
			std::printf("  %7.2f                 %9.5f           %9.2f                  %9.5f\n", (i + 1) / 60.0, over, now.over, (P_ATMOSPHERE - now.over) / (density * GRAVITY));
		}
	}
	misses += sim.closure_misses();
}

} // namespace

int tubes_study() {
	turns();
	siphon();
	column(builtin::water, "water", 11.0, 0.018015268, 70.0);
	column(builtin::mercury, "mercury", 0.90, 0.20059, 50.0);
	std::printf("\n  %s; %llu solves left short\n", failures == 0 ? "every invariant held on every step" : "INVARIANTS FAILED", static_cast<unsigned long long>(misses));
	return failures == 0 && misses == 0 ? 0 : 1;
}
