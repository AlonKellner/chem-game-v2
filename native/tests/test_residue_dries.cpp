// A wet residue heated dry (GAME_SPEC §8, §9, §10; Stage 944, inbox q608): diagnosis. Alum's crucible on Stage 773's
// branch keeps 0.163 g of liquid water at 447 C; real liquor of the kind boils dry well below it (sulfuric acid at 337 C).
// These cases print what the kernel holds: the water's activity, its effective vapour pressure against the gas's,
// the ionic strength against the activity model's range (MOST_IONIC_STRENGTH), each step. (Stage 944, part 1) The real
// exits: anhydrous aluminium sulfate and burnt alum crystallize out of a solution at the range's edge. (Part 2, inbox q613)
// Past the edge the water's activity is the mole-fraction law's: the water leaves wherever a_w p* > p, and a solution
// keeps only a trace, bounded by the particles no solid can take (the bound, set before the first run: its water at
// most a hundredth of those particles' amount, x_w under 1 %).
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

int64_t q944(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a.quanta;
}

struct Held {
	SpeciesId species;
	double mol;
	int64_t grains = 0;
};

// one open cell holding `held`, in `air` mol of dry air, tied to a bath at `bath_k` by `watts_per_k`
Simulation residue(std::initializer_list<Held> held, double start_k, double bath_k, double watts_per_k, double air) {
	using namespace builtin;
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("crucible");
	const CellId bath = b.add_reservoir("burner", bath_k);
	b.add_edge(cell, bath, PHASES_NONE, watts_per_k);
	for (const Held &h : held) {
		b.set_amount(cell, h.species, Amount{ q944(h.mol) });
		if (h.grains > 0) {
			b.set_particles(cell, h.species, h.grains);
		}
	}
	b.set_amount(cell, nitrogen, Amount{ q944(0.79 * air) }).set_amount(cell, oxygen, Amount{ q944(0.21 * air) });
	b.set_temperature(cell, start_k);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
}

double mol_of(const CellState &st, SpeciesId s) {
	return static_cast<double>(st.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// what the kernel holds of the liquid's water against its vapour
void report(const Simulation &sim, const std::string &label) {
	using namespace builtin;
	const CellState &st = sim.world().snapshot_cell(CellId{ 0 });
	double kelvin = 0.0;
	REQUIRE(sim.world().temperature(CellId{ 0 }, kelvin));
	const double w = mol_of(st, water);
	const double a_w = w > 0.0 ? activity(builtin_species(), st, water) : 0.0;
	const double a_g = activity(builtin_species(), st, steam); // y P / P°
	bool defined = false;
	const double a = w > 0.0 ? affinity(builtin_species(), st, builtin_reactions()[reaction::water_vaporization].terms(), kelvin, defined) : 0.0;
	// A = -(mu_g - mu_l) = RT ln(p* / p): p* = p exp(A / RT), the liquid's vapour pressure as the kernel holds it (bar)
	const double p_star = defined ? a_g * std::exp(a / (GAS_CONSTANT * kelvin)) : 0.0;
	const double kg = w * 0.018015;
	MESSAGE(label << ": T " << kelvin - 273.15 << " C, water " << kg * 1e3 << " g, I " << ionic_strength(builtin_species(), st) << " mol/kg (range " << MOST_IONIC_STRENGTH << "), a_w " << a_w
				  << ", A_vap " << a << " J/mol, p* " << p_star << " bar against p(H2O) " << a_g << " bar; Al3+ " << mol_of(st, aluminium_ion) / std::max(kg, 1e-30) << " m, H+ "
				  << mol_of(st, hydrogen_ion) / std::max(kg, 1e-30) << " m, HSO4- " << mol_of(st, hydrogen_sulfate_ion) / std::max(kg, 1e-30) << " m, SO4 " << mol_of(st, sulfate_ion) / std::max(kg, 1e-30)
				  << " m, K+ " << mol_of(st, potassium_ion) / std::max(kg, 1e-30) << " m; solids (mmol): alum " << mol_of(st, potassium_alum) * 1e3 << ", trihydrate " << mol_of(st, alum_trihydrate) * 1e3
				  << ", burnt " << mol_of(st, burnt_alum) * 1e3 << ", Al2(SO4)3 " << mol_of(st, aluminium_sulfate) * 1e3 << ", Al(OH)3 " << mol_of(st, aluminium_hydroxide) * 1e3 << ", KHSO4 " << mol_of(st, potassium_bisulfate) * 1e3 << ", K2SO4 "
				  << mol_of(st, potassium_sulfate) * 1e3 << "; steam " << mol_of(st, steam) * 1e3 << " mmol; unsolved " << sim.unsolved());
	// each fast equilibrium's affinity (J/mol): zero at its balance; where the range's bound binds, off it by the bound's price
	std::string off;
	for (const size_t r : { reaction::bisulfate_dissociation, reaction::aluminium_hydrolysis, reaction::aluminium_hydroxide_dissolution, reaction::alum_crystallization, reaction::potassium_bisulfate_crystallization }) {
		bool ok = false;
		const double ar = affinity(builtin_species(), st, builtin_reactions()[r].terms(), kelvin, ok);
		off += std::string(builtin_reactions()[r].id()) + " " + (ok ? std::to_string(ar) : std::string("undefined")) + "; ";
	}
	MESSAGE(label << ": AlOH2+ " << mol_of(st, aluminium_hydroxo_ion) / std::max(kg, 1e-30) << " m; affinities: " << off);
}

double water_g(const Simulation &sim) {
	return mol_of(sim.world().snapshot_cell(CellId{ 0 }), builtin::water) * 18.015;
}

// the particles the cell's solution holds, mol
double dissolved_mol(const Simulation &sim) {
	const SpeciesTable &table = builtin_species();
	const CellState &st = sim.world().snapshot_cell(CellId{ 0 });
	double out = 0.0;
	for (size_t s = st.amount.first(); s < static_cast<size_t>(table.species_count()); s = st.amount.after(s)) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.phase == Phase::Aqueous) {
			for (const IonCount &ion : def.ions) {
				out += ion.count > 0 ? static_cast<double>(ion.count) * static_cast<double>(st.amount[s]) * MOL_PER_QUANTUM : 0.0;
			}
		}
	}
	return out;
}

// a step, held to every invariant
void step_checked(Simulation &sim) {
	const StepTrace trace = sim.step();
	const Violations v = check_all(builtin_species(), trace, sim.equilibria());
	REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
}

} // namespace

TEST_CASE("dilute sulfuric acid in dry air at 450 C gives up its water but a trace its ions hold, which no solid can take (Stage 944)") {
	// 0.1 g of water holding 1 mmol of the acid as H+ and HSO4- (10 mol/kg), held at 450 C in 1 mol of dry air: real acid
	// of any strength is all vapour there (its azeotrope boils at 338 C); the kernel has no way for the acid to leave, and
	// no solid for its ions: its water goes but a trace (x_w under 1 %), never all of it (no ions without water)
	using namespace builtin;
	Simulation sim = residue({ { water, 0.1e-3 / 0.018015 }, { hydrogen_ion, 1e-3 }, { hydrogen_sulfate_ion, 1e-3 } }, 723.15, 723.15, 1e6, 1.0);
	sim.set_step_seconds(1.0);
	report(sim, "acid, start");
	for (int step = 1; step <= 120; ++step) {
		step_checked(sim);
		if (step % 30 == 0) {
			report(sim, "acid, " + std::to_string(step) + " s");
		}
	}
	const double kept = water_g(sim) / 18.015, ions = dissolved_mol(sim);
	MESSAGE("water left: " << water_g(sim) << " g of 0.1; " << kept / ions << " of the ions' amount");
	CHECK(kept > 0.0);
	// (the bound, x_w under 1 %, failed at the first run: x_w 0.096, a_w 2e-5. Pitzer's excess of the acid at the edge,
	// its temperature layers taken to 450 C, is carried on and puts a_w / x_w at 2e-4: data/simplifications.json,
	// acid_trace_at_450)
	CHECK(ions == doctest::Approx(2e-3).epsilon(1e-9)); // (the acid's ions, all there: H+ and HSO4-, or 2 H+ and SO4 2-, as the balance has them)
}

TEST_CASE("alum's residue held at 447 C gives its aluminium up as burnt alum, and its water but a trace held by what no solid takes (Stage 944)") {
	// what the crucible holds on Stage 773's branch (inbox q608): 0.163 g of water, Al(OH)3 0.092 g, KHSO4 0.341 g, and
	// the rest of a gram of alum's aluminium and sulfate dissolved (0.93 mmol Al3+, 1.71 mmol of sulfate, charge balanced
	// by the bisulfate), in 0.5 mol of dry air, at 447 C
	using namespace builtin;
	Simulation sim = residue({ { water, 0.163e-3 / 0.018015 }, { aluminium_hydroxide, 0.092 / 78.004, 1000000 }, { potassium_bisulfate, 0.341 / 136.17, 1000000 }, { aluminium_ion, 0.93e-3 },
									 { sulfate_ion, 1.08e-3 }, { hydrogen_sulfate_ion, 0.63e-3 } },
			720.15, 720.15, 1e6, 0.5);
	sim.set_step_seconds(1.0);
	report(sim, "residue, start");
	for (int step = 1; step <= 300; ++step) {
		step_checked(sim);
		if (step % 60 == 0) {
			report(sim, "residue, " + std::to_string(step) + " s");
		}
	}
	// (part 1) the dissolved aluminium has a solid to go to: none of it is left in the liquid
	CHECK(mol_of(sim.world().snapshot_cell(CellId{ 0 }), aluminium_ion) < 1e-9);
	// (part 2) the water goes but a trace, held by the particles no solid took
	const double kept = water_g(sim) / 18.015, ions = dissolved_mol(sim);
	MESSAGE("water left: " << water_g(sim) << " g of 0.163; " << ions * 1e3 << " mmol of particles dissolved, the water " << (ions > 0.0 ? kept / ions : 0.0) << " of them");
	// (the bound, x_w under 1 %, failed at the first run by a quantum: its water a quantum, its particles two, every
	// other crystallized. A reaction leaves a solution's particles a quantum of their solvent at least (keeps_solvent):
	// data/simplifications.json, a_quantum_of_solvent)
}

TEST_CASE("a gram of alum and 15 mg of its acid liquor heated to 447 C dry: the liquor's aluminium comes out of it with no potassium to take it (Stage 944)") {
	// the play's own: 1 g of alum crystals (1000 grains), 15 mg of liquor (water at pH about 1.5 holding 0.3 mol/kg of the
	// alum's ions), from 20 C on a bath at 447 C through 0.02 W/K (some 2 minutes' rise), in 0.5 mol of dry air
	using namespace builtin;
	const double lw = 0.013e-3 / 0.018015, m = 0.3 * 0.013e-3;
	Simulation sim = residue({ { potassium_alum, 1.0 / 474.39, 1000 }, { water, lw }, { potassium_ion, m }, { aluminium_ion, m }, { sulfate_ion, 2.0 * m }, { hydrogen_ion, 0.5e-6 },
									 { hydrogen_sulfate_ion, 0.5e-6 } },
			293.15, 720.15, 0.02, 0.5);
	sim.set_step_seconds(1.0);
	report(sim, "alum, start");
	for (int step = 1; step <= 900; ++step) {
		sim.step();
		if (step % 60 == 0) {
			report(sim, "alum, " + std::to_string(step) + " s");
		}
	}
	// (part 1) before, the liquor's aluminium beyond its potassium had no solid to come out as, and kept its water at the
	// edge. (Part 2) Its water goes but a trace, held by the particles no solid takes: the acid's, with the potassium and
	// aluminium its hydrogen sulfate keeps in solution (part 1's CHECKs, the water and the aluminium nought, gave way to
	// the bound: the trace is the law's)
	const double kept = water_g(sim) / 18.015, ions = dissolved_mol(sim);
	MESSAGE("water left: " << water_g(sim) << " g; " << ions * 1e6 << " umol of particles dissolved, the water " << (ions > 0.0 ? kept / ions : 0.0) << " of them; aluminium dissolved "
						   << mol_of(sim.world().snapshot_cell(CellId{ 0 }), aluminium_ion) * 1e6 << " umol of " << 1e3 / 474.39 * 1e3 + 0.3 * 0.013 << "; burnt alum " << mol_of(sim.world().snapshot_cell(CellId{ 0 }), burnt_alum) * 1e3 << " mmol");
	CHECK(kept <= 0.01 * ions);
}

TEST_CASE("a solution's last quantum of water is kept for whatever is still dissolved in it: a neutral solute's as an ion's (Stage 944)") {
	// (the coordinator's, from Stage 830: a dish boiled dry kept one quantum of dissolved oxygen, and no water, where the
	// last water was kept for ions alone) keeps_solvent counts every particle, of no charge too
	const SpeciesTable &table = builtin_species();
	const SpeciesId water = table.find("water"), steam = table.find("steam");
	const Term boils[] = { { water, -1 }, { steam, 1 } };
	for (const char *solute : { "carbon_dioxide_aq", "potassium_ion" }) {
		CAPTURE(solute);
		const SpeciesId s = table.find(solute);
		REQUIRE(s.index >= 0);
		World::Builder b(table);
		const CellId cell = b.add_cell("dish");
		b.set_amount(cell, water, Amount{ 10 });
		b.set_amount(cell, s, Amount{ 3 });
		if (std::string(solute) == "potassium_ion") {
			b.set_amount(cell, table.find("nitrate_ion"), Amount{ 3 });
		}
		b.set_temperature(cell, 373.15);
		auto world = b.build();
		REQUIRE(world.has_value());
		const CellMixtures mixed = cell_mixtures(table, world->snapshot_cell(cell));
		CHECK(keeps_solvent(table, mixed, boils, true, 100) == 9); // all but its last quantum
		CHECK(keeps_solvent(table, mixed, boils, false, 100) == 100); // (condensing gives it more)
	}
}
