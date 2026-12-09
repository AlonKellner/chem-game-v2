// The ideal solution (GAME_SPEC §10 "Ideal solutions", §13.19 "Model knobs"; Stage 362, docs/TDD_362_MODEL_KNOBS.md): a
// table's solution model with its parts left out, each as its model knob off says (S1 the electrolyte's, S2 the
// liquids', S3 Born's), every species as the table's; and a world, and a simulation, taken from one table to the other
// between steps.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// a kilogram of water, `ethanol` of its mass ethanol, and potassium and chloride ions at `m` mol per kg of the liquids
CellState kcl(double m, double ethanol = 0.0) {
	const auto count = static_cast<size_t>(builtin_species().species_count());
	CellState state{ std::vector<int64_t>(count, 0), 0, std::vector<int64_t>(count, 0) };
	state.amount[static_cast<size_t>(builtin::water.index)] = quanta((1.0 - ethanol) / 0.018015);
	if (ethanol > 0.0) {
		state.amount[static_cast<size_t>(builtin::ethanol.index)] = quanta(ethanol / 0.046069);
	}
	state.amount[static_cast<size_t>(builtin::potassium_ion.index)] = quanta(m);
	state.amount[static_cast<size_t>(builtin::chloride_ion.index)] = quanta(m);
	return state;
}

// the affinity of potassium chloride's crystallization, K+ + Cl- -> KCl(s), at 25 C (J/mol)
double crystallizing(const SpeciesTable &table, const CellState &state) {
	const std::optional<Reaction> r = Reaction::make(table, "kcl", builtin_reactions()[builtin::reaction::potassium_chloride_crystallization].terms());
	REQUIRE(r.has_value());
	bool defined = false;
	const double a = affinity(table, state, r->terms(), 298.15, defined);
	REQUIRE(defined);
	return a;
}

std::vector<Reaction> remade(const SpeciesTable &table) {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		std::string why;
		std::optional<Reaction> again = Reaction::make(table, r.id(), r.terms(), &why, r.kinetics());
		REQUIRE_MESSAGE(again.has_value(), why);
		out.push_back(std::move(*again));
	}
	return out;
}

} // namespace

TEST_CASE("ideal solution: no part left out is the table as it is; each part leaves out its own and nothing else (Stage 362)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable same = real.idealised({});
	CHECK(same.species_count() == real.species_count());
	CHECK(same.solution().a_phi == real.solution().a_phi);
	CHECK(same.solution().pairs.size() == real.solution().pairs.size());
	CHECK(same.solution().liquid_pairs.size() == real.solution().liquid_pairs.size());
	CHECK(same.solution().water_dielectric == real.solution().water_dielectric);
	REQUIRE(!real.solution().pairs.empty());
	REQUIRE(!real.solution().liquid_pairs.empty());
	REQUIRE(real.solution().water_dielectric > 0.0);
	const SpeciesTable s1 = real.idealised({ .electrolyte = true });
	CHECK(s1.solution().a_phi == 0.0);
	CHECK(s1.solution().pairs.empty());
	CHECK(s1.solution().thetas.empty());
	CHECK(s1.solution().psis.empty());
	CHECK(!s1.solution().unsymmetrical);
	CHECK(s1.solution().liquid_pairs.size() == real.solution().liquid_pairs.size());
	CHECK(s1.solution().water_dielectric == real.solution().water_dielectric);
	const SpeciesTable s2 = real.idealised({ .liquids = true });
	CHECK(s2.solution().liquid_pairs.empty());
	CHECK(s2.solution().pairs.size() == real.solution().pairs.size());
	const SpeciesTable s3 = real.idealised({ .born = true });
	CHECK(s3.solution().water_dielectric == 0.0);
	CHECK(s3.solution().pairs.size() == real.solution().pairs.size());
	// every species and ion as the table's, index for index
	for (int s = 0; s < real.species_count(); ++s) {
		CHECK(s1.species(SpeciesId{ s }).id == real.species(SpeciesId{ s }).id);
		CHECK(s1.molar_mass_ug(SpeciesId{ s }) == real.molar_mass_ug(SpeciesId{ s }));
	}
	CHECK(s1.particle_count() == real.particle_count());
}

TEST_CASE("ideal solution: with the electrolyte's part out (S1) each ion's activity is its molality and the solvent's Raoult's: a salt's affinity moves by 2 RT ln of its molality's ratio; the table's does not (Stage 362)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised({ .electrolyte = true });
	const double rt = GAS_CONSTANT * 298.15;
	// the solvent: ln a_w = -M_w sum m (phi 1), within a part in 1e6 of 1 - sum m / 55.51 at a tenth of a mol/kg
	for (const double m : { 0.1, 1.0, 3.0 }) {
		const CellState s = kcl(m);
		const double a_w = activity(ideal, s, builtin::water);
		CHECK(a_w == doctest::Approx(std::exp(-0.018015 * 2.0 * m)).epsilon(1e-4));
		if (m == 0.1) {
			CHECK(a_w == doctest::Approx(1.0 - 2.0 * m / 55.51).epsilon(1e-4));
		}
		CHECK(std::fabs(activity(real, s, builtin::water) - a_w) > 1e-5 * m); // (the table's: Pitzer's phi, not 1)
	}
	// the salt: the affinity of K+ + Cl- -> KCl(s) at 4 against 1 mol/kg, -RT ln(a_K a_Cl): ideally 2 RT ln 4 more
	const double ideal_gap = crystallizing(ideal, kcl(4.0)) - crystallizing(ideal, kcl(1.0));
	const double real_gap = crystallizing(real, kcl(4.0)) - crystallizing(real, kcl(1.0));
	CHECK(ideal_gap == doctest::Approx(2.0 * rt * std::log(4.0)).epsilon(1e-6));
	CHECK(std::fabs(real_gap - ideal_gap) > 100.0); // (Pitzer's gamma: 0.60 at 1 mol/kg, 0.58 at 4, about 2 RT ln of their ratio)
}

TEST_CASE("ideal solution: with the liquids' part out (S2) water and cyclohexane mix ideally, each at its mole fraction, where the table splits them (Stage 362)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised({ .liquids = true });
	const auto count = static_cast<size_t>(real.species_count());
	CellState s{ std::vector<int64_t>(count, 0), 0, std::vector<int64_t>(count, 0) };
	s.amount[static_cast<size_t>(builtin::water.index)] = quanta(0.5);
	s.amount[static_cast<size_t>(builtin::cyclohexane.index)] = quanta(0.5);
	CHECK(activity(real, s, builtin::cyclohexane) == doctest::Approx(1.0 - 3.7e-4).epsilon(1e-5)); // (Stage 99's hull)
	CHECK(activity(ideal, s, builtin::cyclohexane) == doctest::Approx(0.5).epsilon(1e-9));
	CHECK(activity(ideal, s, builtin::water) == doctest::Approx(0.5).epsilon(1e-9));
	CHECK(check_L1(ideal, s, [&](SpeciesId x) { return activity(ideal, s, x); }).empty());
}

TEST_CASE("ideal solution: with Born's part out (S3) a salt in water-ethanol is as it is in water at its molality; the table's is not (Stage 362)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised({ .born = true });
	const double in_water = crystallizing(ideal, kcl(1.0));
	CHECK(crystallizing(ideal, kcl(1.0, 0.3)) == doctest::Approx(in_water).epsilon(1e-9));
	CHECK(crystallizing(real, kcl(1.0)) == doctest::Approx(in_water).epsilon(1e-9)); // (no other liquid: Born's term nought)
	CHECK(std::fabs(crystallizing(real, kcl(1.0, 0.3)) - in_water) > 100.0); // (the table's: ethanol salts it out)
}

TEST_CASE("ideal solution: a simulation taken to the ideal table between steps keeps every amount and the energy, its invariants held; since Stage 341 its temperature moves by the excess enthalpy the real model holds and the ideal does not, and back again exactly; a table of other species refused (Stage 362)") {
	const SpeciesTable &real = builtin_species();
	const SpeciesTable ideal = real.idealised({ .electrolyte = true, .liquids = true, .born = true });
	World::Builder b(real);
	const CellId cell = b.add_cell("beaker"); // (insulated: its energy is its own)
	const CellState s = kcl(2.0, 0.2);
	for (size_t k = 0; k < s.amount.size(); ++k) {
		if (s.amount[k] > 0) {
			b.set_amount(cell, SpeciesId{ static_cast<int32_t>(k) }, Amount{ s.amount[k] });
		}
	}
	b.set_temperature(cell, 298.15);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	for (int i = 0; i < 20; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(real, trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	const CellState before = sim.world().snapshot_cell(cell);
	double t_before = 0.0;
	REQUIRE(sim.world().temperature(cell, t_before));
	const size_t rated = sim.rated().size(), fast = sim.equilibria().size();
	REQUIRE(sim.retable(ideal, remade(ideal)));
	CHECK(&sim.world().species() == &ideal);
	CHECK(sim.rated().size() == rated);
	CHECK(sim.equilibria().size() == fast);
	const CellState after = sim.world().snapshot_cell(cell);
	CHECK(after.amount == before.amount);
	CHECK(after.energy == before.energy);
	double t_after = 0.0;
	REQUIRE(sim.world().temperature(cell, t_after));
	// (Stage 341: the real model's excess enthalpy, L + J (T - T0), is in its energy; the ideal's has none, so the same
	// energy is another temperature: what the lab warns of, Stage 370)
	MESSAGE("2 mol/kg of KCl in 20 % ethanol: " << t_before << " K real, " << t_after << " K ideal");
	CHECK(std::fabs(t_after - t_before) > 0.1);
	CHECK(std::fabs(t_after - t_before) < 5.0);
	// back at once: its temperature as it was, to the bit (its energy was held); then to the ideal again
	REQUIRE(sim.retable(real, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end())));
	double t_back = 0.0;
	REQUIRE(sim.world().temperature(cell, t_back));
	CHECK(t_back == t_before);
	REQUIRE(sim.retable(ideal, remade(ideal)));
	// (Stage 341) the ideal electrolyte has no Debye-Hückel slope at any temperature: its change with T is none too
	CHECK(real.solution().a_phi_slope != 0.0);
	CHECK(ideal.solution().a_phi_slope == 0.0);
	CHECK(ideal.solution().a_phi_curve == 0.0);
	for (int i = 0; i < 20; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(ideal, trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	// and back
	REQUIRE(sim.retable(real, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end())));
	CHECK(&sim.world().species() == &real);
	for (int i = 0; i < 20; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(real, trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	// a table of another count of species: refused, the simulation as it was
	CHECK(!sim.retable(testing::with_neutral_solute(), {})); // (one species more)
	CHECK(&sim.world().species() == &real);
	CHECK(sim.rated().size() == rated);
}
