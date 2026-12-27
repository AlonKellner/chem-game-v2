// A speck's settle (GAME_SPEC §8, A cell settled by its solve; Stage 1345, docs/TDD_1345_TRACE_FILM_SETTLE.md): a liquid
// of fewer quanta than GUIDE_QUANTA is left to the step's own settling, its solve skipped. What that leaves is held to
// what the full solve of the same state gives, each reading a dried dish could be read by within its resolution
// (data/instruments.json): the analytical balance's mass, the thermometer's temperature, a graduation's volume. The pH
// and conductivity meters read a drop or more (least_ml), the spectrophotometer, refractometer and density meter a
// cuvette's, drops' or millilitres': none is defined for a speck.
#include "chem/equilibrium.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

// the readings' resolutions, as the instruments are made (data/instruments.json)
struct Resolutions {
	double balance_g = 0.0; // the analytical balance's readability
	double thermometer_k = 0.0;
	double graduation_ml = 0.0; // the finest graduation of a vessel (data/glassware.json): 0.1 mL
};

Resolutions resolutions() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/instruments.json");
	const nlohmann::json j = nlohmann::json::parse(in);
	Resolutions r;
	r.balance_g = INFINITY;
	for (const nlohmann::json &b : j.at("balances")) {
		r.balance_g = std::min(r.balance_g, b.at("readability_g").get<double>());
	}
	r.thermometer_k = j.at("thermometer").at("resolution_c").get<double>();
	r.graduation_ml = 0.1;
	return r;
}

// grams of a state's species of a phase (solids, what is in its liquid, its gas)
double grams(const SpeciesTable &table, const CellState &c, bool (*of)(Phase)) {
	double g = 0.0;
	for (size_t s = 0; s < c.amount.size(); ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (c.amount[s] != 0 && !table.species(id).wall && of(table.species(id).phase)) {
			g += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
		}
	}
	return g;
}
bool solid(Phase p) { return p == Phase::Solid; }
bool in_liquid(Phase p) { return p == Phase::Liquid || p == Phase::Aqueous; }
bool gas(Phase p) { return p == Phase::Gas; }

// "" where two states of a cell read the same to every reading's resolution; else the first reading that tells them
// apart. Each reading's largest difference is kept in `worst` (its share of its resolution)
std::string told_apart(const SpeciesTable &table, const CellState &a, const CellState &b, const Resolutions &r, double &worst) {
	worst = 0.0;
	const std::pair<const char *, bool (*)(Phase)> parts[] = { { "the solids' mass", solid }, { "the liquid's mass", in_liquid }, { "the gas's mass", gas } };
	for (const auto &[name, of] : parts) {
		const double d = std::fabs(grams(table, a, of) - grams(table, b, of));
		worst = std::max(worst, d / r.balance_g);
		if (d >= r.balance_g) {
			return std::string(name) + " by " + std::to_string(d) + " g";
		}
	}
	// the liquid's volume, at a density of at least 0.5 g/mL (any the table's liquids have)
	const double ml = std::fabs(grams(table, a, in_liquid) - grams(table, b, in_liquid)) / 0.5;
	worst = std::max(worst, ml / r.graduation_ml);
	if (ml >= r.graduation_ml) {
		return "the liquid's volume by " + std::to_string(ml) + " mL";
	}
	const Thermal ta = thermal_state(table, a), tb = thermal_state(table, b);
	if (!ta.defined || !tb.defined) {
		return "no temperature";
	}
	const double dk = std::fabs(ta.temperature - tb.temperature);
	worst = std::max(worst, dk / r.thermometer_k);
	if (dk >= r.thermometer_k) {
		return "the temperature by " + std::to_string(dk) + " K";
	}
	return "";
}

struct Speck {
	const char *name;
	std::vector<std::pair<const char *, int64_t>> amounts; // quanta
	std::vector<std::pair<const char *, int64_t>> grains;
	double kelvin;
	double volume_m3; // (a dish's: rigid, open to the room beside it, as the corpus makes a cell again)
};

// separate's dish at "Out, to cool" (Stage 773's pace corpus): copper oxide and its sulfate's hydrates dried in the oven,
// a dozen quanta of water left on them at the range's edge, its ions a quantum each; and a speck of saturated brine
// (6.1 mol/kg) on salt crystals; water on salt and acetone with its carbon dioxide, no ions in them, are solved (an
// acetone puddle's last quanta, a reaction at a time, stood 57 K under the room: test_puddles)
const std::vector<Speck> &specks() {
	static const std::vector<Speck> all = {
		{ "separate's dried dish",
				{ { "carbon_dioxide", 1205986 }, { "copper_hydroxide_ion", 1 }, { "copper_ion", 1 }, { "copper_oxide", 11961364035 }, { "copper_sulfate_monohydrate", 28181 },
						{ "copper_sulfate_pentahydrate", 1543638 }, { "copper_sulfate_trihydrate", 1728143 }, { "hydrogen_sulfate_ion", 3 }, { "nitrogen", 2267470331 },
						{ "oxygen", 602745274 }, { "steam", 30157125 }, { "water", 12 } },
				{ { "copper_oxide", 700000 }, { "copper_sulfate_monohydrate", 1 }, { "copper_sulfate_pentahydrate", 244 }, { "copper_sulfate_trihydrate", 26 } }, 312.49,
				7.455385670078638e-05 },
		{ "a speck of brine on salt",
				{ { "sodium_chloride", 1000000000 }, { "water", 900 }, { "sodium_ion", 99 }, { "chloride_ion", 99 }, { "nitrogen", 1000000000 }, { "steam", 30000000 } },
				{ { "sodium_chloride", 1000 } }, 298.15, 7.455385670078638e-05 },
		{ "a speck of water on salt, in dry air",
				{ { "sodium_chloride", 1000000000 }, { "water", 900 }, { "nitrogen", 1000000000 } },
				{ { "sodium_chloride", 1000 } }, 298.15, 7.455385670078638e-05 },
		{ "a speck of acetone holding carbon dioxide, in dry air", { { "acetone", 900 }, { "carbon_dioxide_aq", 500 }, { "nitrogen", 1000000000 } }, {}, 293.15, 7.455385670078638e-05 },
		{ "a speck of copper sulfate's solution on its crystals",
				{ { "copper_sulfate_pentahydrate", 100000000 }, { "water", 900 }, { "copper_ion", 20 }, { "sulfate_ion", 20 }, { "nitrogen", 1000000000 }, { "steam", 30000000 } },
				{ { "copper_sulfate_pentahydrate", 1000 } }, 298.15, 7.455385670078638e-05 },
	};
	return all;
}

// the speck's cell made, settled by the simulation (`solves` the solves it took, `unsolved` those given up), and the full
// solve of the same state
struct Made {
	CellState met, settled, solved;
	uint64_t solves = 0, unsolved = 0;
	bool built = false;
	std::string solve; // what the full solve did: "moved N species", "at rest", or why it gave no answer
};

Made made(const Speck &k, int64_t more_water = 0) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId cell = b.add_rigid_cell("dish", k.volume_m3);
	const CellId room = b.add_cell("room");
	b.add_edge(cell, room, PHASES_GAS);
	b.set_spill(room).set_saved();
	for (const auto &[id, q] : k.amounts) {
		b.set_amount(cell, table.find(id), Amount{ q + (std::string(id) == "water" ? more_water : 0) });
	}
	for (const auto &[id, n] : k.grains) {
		b.set_particles(cell, table.find(id), n);
	}
	b.set_temperature(cell, k.kelvin);
	std::string why;
	auto world = b.build(&why);
	Made out;
	if (!world) {
		return out;
	}
	out.built = true;
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	sim.set_solving(true);
	out.met = sim.world().snapshot_cell(cell);
	sim.settle_cell(cell);
	out.settled = sim.world().snapshot_cell(cell);
	out.solves = sim.solved() + sim.unsolved();
	out.unsolved = sim.unsolved();
	const Settling s = settle_open(table, sim.equilibria(), out.met, &sim.world().meta(cell));
	out.solved = s.solved && s.moved ? s.after : out.met;
	int moved = 0;
	for (size_t q = 0; q < out.met.amount.size(); ++q) {
		moved += out.solved.amount[q] != out.met.amount[q] ? 1 : 0;
	}
	out.solve = !s.solved ? "no answer: " + s.why : s.moved ? "moved " + std::to_string(moved) + " species" : "at rest";
	return out;
}

} // namespace

TEST_CASE("film settle: a speck of liquid under GUIDE_QUANTA, solved as any film and its solve answering, reads as the full solve of it to every reading's resolution: the balance's mass, the thermometer's temperature, a graduation's volume (Stage 1345)") {
	const SpeciesTable &table = builtin_species();
	const Resolutions r = resolutions();
	REQUIRE(r.balance_g == doctest::Approx(1e-4));
	REQUIRE(r.thermometer_k == doctest::Approx(0.1));
	for (const Speck &k : specks()) {
		const Made m = made(k);
		REQUIRE_MESSAGE(m.built, k.name);
		// (Stage 890: a speck is solved as any film, ions in it or not, and its solve answers; Stage 1345 skipped one with
		// ions, its solve having crawled with its traces measured by the cell's gas)
		bool ions = false;
		for (const auto &[id, q] : k.amounts) {
			const SpeciesDef &d = table.species(table.find(id));
			ions = ions || (d.phase == Phase::Aqueous && d.charge != 0 && q > 0);
		}
		CHECK_MESSAGE(m.solves > 0, k.name << ": no solve taken, ions " << ions);
		CHECK_MESSAGE(m.unsolved == 0, k.name << ": " << m.unsolved << " of " << m.solves << " solves given up");
		CHECK(m.settled.energy == m.met.energy); // (a settling keeps the cell's energy)
		if (m.solve.rfind("no answer: no activity", 0) == 0) {
			// (the activity model has none for it: the full solve gives no answer, and the step's own settling took it before
			// Stage 1345 as now)
			MESSAGE(std::string(k.name) << ": the full solve " << m.solve);
			continue;
		}
		double worst = 0.0;
		const std::string apart = told_apart(table, m.settled, m.solved, r, worst);
		int settled = 0;
		for (size_t q = 0; q < m.met.amount.size(); ++q) {
			settled += m.settled.amount[q] != m.met.amount[q] ? 1 : 0;
		}
		MESSAGE(std::string(k.name) << ": its settling moved " << settled << " species; the full solve " << m.solve << "; the most a reading tells them apart, "
										<< worst << " of its resolution");
		CHECK_MESSAGE(m.solve.rfind("no answer", 0) != 0, std::string(k.name) << ": the full solve " << m.solve);
		int64_t most = 0; // the most quanta of a species the two differ by
		for (size_t q = 0; q < m.met.amount.size(); ++q) {
			most = std::max(most, std::abs(m.settled.amount[q] - m.solved.amount[q]));
		}
		MESSAGE("  the two differ by " << most << " quanta of a species at most");
		CHECK_MESSAGE(apart.empty(), k.name << ": " << apart);
		CHECK(worst < 1e-2); // (two powers of ten under every resolution)

		// and over GUIDE_QUANTA as under it
		const Made over = made(k, 2000);
		REQUIRE(over.built);
		CHECK_MESSAGE(over.solves > 0, k.name << " with 2000 more quanta of water: no solve taken");
		CHECK_MESSAGE(over.unsolved == 0, k.name << " with 2000 more quanta of water: " << over.unsolved << " solves given up");
	}
}

TEST_CASE("film settle: the comparison fires: a speck's settled state with a tenth of a milligram moved into its solid, or its temperature 0.2 K off, is told apart from the full solve (Stage 1345)") {
	const SpeciesTable &table = builtin_species();
	const Resolutions r = resolutions();
	const Made m = made(specks().back());
	REQUIRE(m.built);
	double worst = 0.0;
	REQUIRE(told_apart(table, m.settled, m.solved, r, worst).empty());

	// a tenth of a milligram more salt crystallized (out of nothing: the check reads, it does not balance)
	CellState heavier = m.settled;
	const SpeciesId salt = table.find("sodium_chloride");
	heavier.amount[static_cast<size_t>(salt.index)] += static_cast<int64_t>(1.0e-4 / (static_cast<double>(table.molar_mass_ug(salt)) * 1e-6) / MOL_PER_QUANTUM) + 1;
	CHECK(told_apart(table, heavier, m.solved, r, worst).find("the solids' mass") == 0);

	// its temperature 0.2 K off: its energy by its heat capacity times that
	CellState warmer = m.settled;
	const Thermal t = thermal_state(table, warmer);
	REQUIRE(t.defined);
	warmer.energy += static_cast<int64_t>(t.heat_capacity * 0.2 / JOULE_PER_QUANTUM);
	CHECK(told_apart(table, warmer, m.solved, r, worst).find("the temperature") == 0);
}

TEST_CASE("film settle: a film of 10 mol/kg sulfuric acid under a million times its air is solved: the case Stage 563 kept its last solvent for (Stage 890)") {
	// TDD_563: 4,000 or 40,000 quanta of water as 10 mol/kg sulfuric acid under 1.4e10 of air, "no rest in 64 rounds", so
	// a film its gas outnumbered ten thousand to one kept its last solvent. Its traces were measured by the air; by their
	// water they are not, and the solve answers
	for (const int64_t water : { int64_t{ 4000 }, int64_t{ 40000 } }) {
		const int64_t acid = water * 10 * 18015 / 1000000; // (10 mol per kg of water, 18.015 g/mol)
		const Speck k{ "acid under air", { { "water", water }, { "hydrogen_ion", acid }, { "hydrogen_sulfate_ion", acid }, { "nitrogen", 11000000000 }, { "oxygen", 3000000000 } }, {}, 298.15,
			3.42e-4 };
		const Made m = made(k);
		REQUIRE(m.built);
		MESSAGE(water << " quanta of water: the full solve " << m.solve << "; the settling " << m.solves << " solves, " << m.unsolved << " given up");
		CHECK_MESSAGE(m.solve.rfind("no answer", 0) != 0, water << ": the full solve " << m.solve);
		CHECK(m.solves > 0);
		CHECK(m.unsolved == 0);
	}
}
