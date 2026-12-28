// A wet residue heated dry (GAME_SPEC §8, §9, §10; Stage 944, inbox q608): diagnosis. Alum's crucible on Stage 773's
// branch keeps 0.163 g of liquid water at 447 C; real liquor of the kind boils dry well below it (sulfuric acid at 337 C).
// These cases print what the kernel holds: the water's activity, its effective vapour pressure against the gas's,
// the ionic strength against the activity model's range (MOST_IONIC_STRENGTH), each step. (Stage 944, part 1) The real
// exits: anhydrous aluminium sulfate and burnt alum crystallize out of a solution at the range's edge; the acid's own way
// out, and the water a solution keeps there, are not this stage's (ROADMAP T-CORE-PSC). (Stage 1393) The alum's residue
// gives its water up: its joint solve no longer swings at the range's edge.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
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
Simulation residue(std::initializer_list<Held> held, double start_k, double bath_k, double watts_per_k, double air, double oxygen_share = 0.21) {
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
	b.set_amount(cell, nitrogen, Amount{ q944((1.0 - oxygen_share) * air) });
	if (oxygen_share > 0.0) {
		b.set_amount(cell, oxygen, Amount{ q944(oxygen_share * air) });
	}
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

// (Stage 1393) the quanta of hydrogen atoms the cell holds, in every species
int64_t hydrogen_quanta(const Simulation &sim) {
	const SpeciesTable &table = builtin_species();
	int h = -1;
	for (int e = 0; e < table.element_count(); ++e) {
		h = table.element(e).symbol == "H" ? e : h;
	}
	REQUIRE(h >= 0);
	const CellState &st = sim.world().snapshot_cell(CellId{ 0 });
	int64_t held = 0;
	for (int s = 0; s < table.species_count(); ++s) {
		held += st.amount[static_cast<size_t>(s)] * table.species(SpeciesId{ s }).atoms[static_cast<size_t>(h)];
	}
	return held;
}

double water_g(const Simulation &sim) {
	return mol_of(sim.world().snapshot_cell(CellId{ 0 }), builtin::water) * 18.015;
}

} // namespace

TEST_CASE("diagnosis: dilute sulfuric acid in dry air at 450 C keeps its water at the activity model's range (Stage 944)") {
	// 0.1 g of water holding 1 mmol of the acid as H+ and HSO4- (10 mol/kg), held at 450 C in 1 mol of dry air: real acid
	// of any strength is all vapour there (its azeotrope boils at 338 C); the kernel has no way for the acid to leave
	using namespace builtin;
	Simulation sim = residue({ { water, 0.1e-3 / 0.018015 }, { hydrogen_ion, 1e-3 }, { hydrogen_sulfate_ion, 1e-3 } }, 723.15, 723.15, 1e6, 1.0);
	sim.set_step_seconds(1.0);
	report(sim, "acid, start");
	for (int step = 1; step <= 120; ++step) {
		sim.step();
		if (step % 30 == 0) {
			report(sim, "acid, " + std::to_string(step) + " s");
		}
	}
	MESSAGE("water left: " << water_g(sim) << " g of 0.1");
	CHECK(water_g(sim) > 1e-3); // the fault, T-CORE-PSC's: the water stays (a fix turns this round)
}

TEST_CASE("alum's residue held at 447 C gives its aluminium up as burnt alum, and its liquid water to the air (Stages 944, 1393)") {
	// what the crucible holds on Stage 773's branch (inbox q608): 0.163 g of water, Al(OH)3 0.092 g, KHSO4 0.341 g, and
	// the rest of a gram of alum's aluminium and sulfate dissolved (0.93 mmol Al3+, 1.71 mmol of sulfate, charge balanced
	// by the bisulfate), in 0.5 mol of dry air, at 447 C
	using namespace builtin;
	Simulation sim = residue({ { water, 0.163e-3 / 0.018015 }, { aluminium_hydroxide, 0.092 / 78.004, 1000000 }, { potassium_bisulfate, 0.341 / 136.17, 1000000 }, { aluminium_ion, 0.93e-3 },
									 { sulfate_ion, 1.08e-3 }, { hydrogen_sulfate_ion, 0.63e-3 } },
			720.15, 720.15, 1e6, 0.5);
	sim.set_step_seconds(1.0);
	report(sim, "residue, start");
	const int64_t hydrogen_was = hydrogen_quanta(sim);
	const double steam_mol = mol_of(sim.world().snapshot_cell(CellId{ 0 }), steam), water_mol = mol_of(sim.world().snapshot_cell(CellId{ 0 }), water);
	for (int step = 1; step <= 300; ++step) {
		sim.step();
		if (step % 60 == 0) {
			report(sim, "residue, " + std::to_string(step) + " s");
		}
	}
	// (part 1) the dissolved aluminium has a solid to go to: none of it is left in the liquid
	CHECK(mol_of(sim.world().snapshot_cell(CellId{ 0 }), aluminium_ion) < 1e-9);
	// (Stage 1393, part 2) Stage 944 found 0.163 g of the liquid's water kept at the range's edge with the potassium and
	// the acid (T-CORE-PSC's fault: the joint solve of the strong film swung to its last round and gave up). Steepened
	// by each species' own activity coefficient it comes to rest: KHSO4 at 447 C keeps no liquid water. Dried, not
	// lost: every hydrogen atom is still the cell's, and the water went to the air as steam
	CHECK(water_g(sim) < 1e-3);
	CHECK(hydrogen_quanta(sim) == hydrogen_was);
	const double steam_now = mol_of(sim.world().snapshot_cell(CellId{ 0 }), steam);
	MESSAGE("steam " << steam_mol << " to " << steam_now << " mol; the liquid's water " << water_mol << " mol");
	CHECK(steam_now - steam_mol > 0.9 * water_mol);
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
	// (part 1) before, the liquor's aluminium beyond its potassium had no solid to come out as, and kept its water at the edge
	CHECK(water_g(sim) == 0.0);
	CHECK(mol_of(sim.world().snapshot_cell(CellId{ 0 }), aluminium_ion) == 0.0);
}

TEST_CASE("invariant: a film dries out whether or not the air over it holds a gas that dissolves in it, as soon and with no more solves given up (Stage 830)") {
	// a trace of oxygen in the film (some 20 quanta) has no crystal to go into: before, the dry solve held its liquid for it,
	// and alum's last liquor stood at the edge at 270 C, 334 solves of it given up. Alum and its acid liquor, as above, by
	// three amounts of the liquor, in air and in oxygen against the same film in nitrogen (the user's choice, 2026-12-24, the
	// inbox's question 1215: how long the film itself takes, and the solves it gives up, are the solve's own, Stage 1256)
	using namespace builtin;
	struct Dried {
		int step = 0; // the first with no liquid, 0: none
		uint64_t given_up = 0;
	};
	const auto dried = [](double times, double air_oxygen) {
		const double lw = times * 0.013e-3 / 0.018015, m = times * 0.3 * 0.013e-3;
		Simulation sim = residue({ { potassium_alum, 1.0 / 474.39, 1000 }, { water, lw }, { potassium_ion, m }, { aluminium_ion, m }, { sulfate_ion, 2.0 * m }, { hydrogen_ion, 0.5e-6 },
										 { hydrogen_sulfate_ion, 0.5e-6 } },
				293.15, 720.15, 0.02, 0.5, air_oxygen);
		sim.set_step_seconds(1.0);
		Dried out;
		for (int step = 1; step <= 900 && out.step == 0; ++step) {
			sim.step();
			out.step = water_g(sim) == 0.0 ? step : 0;
		}
		out.given_up = sim.unsolved();
		CHECK(sim.world().snapshot_cell(CellId{ 0 }).amount[static_cast<size_t>(builtin::oxygen_aq.index)] == 0);
		return out;
	};
	for (const double times : { 0.7, 1.0, 1.3 }) {
		const Dried nitrogen_over = dried(times, 0.0);
		REQUIRE(nitrogen_over.step > 0);
		for (const double air_oxygen : { 0.21, 1.0 }) {
			CAPTURE(air_oxygen);
			CAPTURE(times);
			const Dried d = dried(times, air_oxygen);
			MESSAGE("dry at " << d.step << " s, " << d.given_up << " solves given up; in nitrogen " << nitrogen_over.step << " s, " << nitrogen_over.given_up);
			CHECK(d.step > 0);
			// KNOWN WRONG (alum_melts_only_into_a_film), warned and not held: potassium alum melts in its own crystal water at
			// 92.5 C, and the kernel melts it only into a liquid already there: a run whose acid film is boiled out by 355 s
			// keeps the alum solid to 149 C and is dry then, one whose film survives dissolves it at 131 C and is dry at 710 s
			// (docs/TDD_890_IRON_RUSTS.md; until C-14 under T-CORE-5)
			WARN(static_cast<double>(d.step) <= 1.05 * static_cast<double>(nitrogen_over.step));
			CHECK(d.given_up <= nitrogen_over.given_up);
		}
	}
}
