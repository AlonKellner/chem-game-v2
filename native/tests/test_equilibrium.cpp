// A cell's fast equilibrium as one solve (Stage 152, GAME_SPEC §8; chem/equilibrium.hpp), held to what the step's
// settling finds of the same cell
#include "chem/builtin_ids.hpp"
#include "chem/equilibrium.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <functional>
#include <string>
#include <vector>

using namespace chem;

namespace {

std::vector<Reaction> fast_reactions() {
	std::vector<Reaction> fast;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			fast.push_back(r);
		}
	}
	return fast;
}

// An open cell as a builder states it, solved alone, beside the same cell as the step's settling leaves it
struct Both {
	CellState before, settled;
	Equilibrium solved;
	double settled_kelvin = 0.0;
};

Both both(const std::function<void(World::Builder &, CellId)> &fill, double kelvin = 298.15) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId cell = b.add_cell("cell");
	fill(b, cell);
	b.set_temperature(cell, kelvin);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	Both out;
	out.before = world->snapshot_cell(cell);
	out.solved = equilibrium_open(table, fast_reactions(), out.before);
	Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	sim.equilibrate();
	out.settled = sim.world().snapshot_cell(cell);
	REQUIRE(sim.world().temperature(cell, out.settled_kelvin));
	return out;
}

// the largest difference between the solve and the settling, in quanta, and where
std::string compare(const Both &x, double &worst) {
	const SpeciesTable &table = builtin_species();
	std::string text;
	worst = 0.0;
	for (int k = 0; k < table.species_count(); ++k) {
		const auto s = static_cast<size_t>(k);
		const double solved = x.solved.quanta[s];
		const auto settled = static_cast<double>(x.settled.amount[s]);
		if (solved == 0.0 && settled == 0.0) {
			continue;
		}
		const double d = std::fabs(solved - settled);
		worst = std::max(worst, d);
		char row[200];
		std::snprintf(row, sizeof row, "  %-28s before %18lld settled %18lld solved %22.3f  (%+.3f)\n", std::string(table.species(SpeciesId{ k }).id).c_str(),
				static_cast<long long>(x.before.amount[s]), static_cast<long long>(x.settled.amount[s]), solved, solved - settled);
		text += row;
	}
	return text;
}

Amount mol(double m) {
	bool ok = false;
	return amount_from_mol(m, ok);
}

} // namespace

TEST_CASE("equilibrium: an open cell's solve agrees with the step's settling: water under air, carbon dioxide and ammonia over their solutions, an acid and a base, a salt past its solubility (Stage 152)") {
	using namespace builtin;
	struct Case {
		const char *name;
		std::function<void(World::Builder &, CellId)> fill;
		double kelvin;
	};
	const std::vector<Case> cases = {
		{ "water under air", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(5.0));
			 b.set_amount(c, nitrogen, mol(0.02));
		 }, 298.15 },
		{ "carbon dioxide over water", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(27.75));
			 b.set_amount(c, nitrogen, mol(0.02));
			 b.set_amount(c, carbon_dioxide, mol(0.01));
		 }, 298.15 },
		{ "ammonia over water, warm", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(27.75));
			 b.set_amount(c, nitrogen, mol(0.02));
			 b.set_amount(c, ammonia, mol(0.01));
		 }, 318.15 },
		{ "sulfuric acid met by sodium hydroxide", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(5.55));
			 b.set_amount(c, nitrogen, mol(0.01));
			 b.set_amount(c, hydrogen_ion, mol(0.02));
			 b.set_amount(c, sulfate_ion, mol(0.01));
			 b.set_amount(c, sodium_ion, mol(0.015));
			 b.set_amount(c, hydroxide_ion, mol(0.015));
		 }, 298.15 },
		{ "copper sulfate met by a base: the hydroxide comes down", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(5.55));
			 b.set_amount(c, nitrogen, mol(0.01));
			 b.set_amount(c, copper_ion, mol(0.005));
			 b.set_amount(c, sulfate_ion, mol(0.005));
			 b.set_amount(c, sodium_ion, mol(0.008));
			 b.set_amount(c, hydroxide_ion, mol(0.008));
		 }, 298.15 },
	};
	for (const Case &c : cases) {
		CAPTURE(c.name);
		const Both x = both(c.fill, c.kelvin);
		REQUIRE_MESSAGE(x.solved.converged, x.solved.why);
		double worst = 0.0;
		const std::string table = compare(x, worst);
		MESSAGE(c.name << ": " << x.solved.rounds << " rounds, " << x.solved.live << " reactions live (" << x.solved.rank << " independent, " << x.solved.components
						<< " components), T " << x.solved.temperature << " K against " << x.settled_kelvin << ", affinity " << x.solved.affinity << " RT, imbalance "
						<< x.solved.imbalance << ", the largest difference " << worst << " quanta\n"
						<< table);
		CHECK(x.solved.affinity < 1e-9);
		CHECK(x.solved.imbalance < 1e-12);
		CHECK(x.solved.temperature == doctest::Approx(x.settled_kelvin).epsilon(1e-9));
		CHECK(worst < 2.0); // (within the quanta the settling's whole extents leave)
		// from the cell as the settling left it, the solve is where it stands: a few rounds, nothing moved by two quanta
		const Equilibrium again = equilibrium_open(builtin_species(), fast_reactions(), x.settled);
		REQUIRE_MESSAGE(again.converged, again.why);
		double moved = 0.0;
		for (size_t s = 0; s < again.quanta.size(); ++s) {
			moved = std::max(moved, std::fabs(again.quanta[s] - static_cast<double>(x.settled.amount[s])));
		}
		MESSAGE(c.name << ", from the settled cell: " << again.rounds << " rounds, the most moved " << moved << " quanta");
		CHECK(moved < 2.0);
		CHECK(again.rounds <= 8);
	}
}

TEST_CASE("equilibrium: a mixture that is not there forms where it would, as the settling has it: water alone boils past its boiling point and not under it; steam past its saturation comes down as water (Stage 152)") {
	using namespace builtin;
	struct Case {
		const char *name;
		std::function<void(World::Builder &, CellId)> fill;
		double kelvin;
		SpeciesId what; // what would form
		bool forms;
	};
	const std::vector<Case> cases = {
		{ "water alone at 380 K: some of it boils", [](World::Builder &b, CellId c) { b.set_amount(c, water, mol(5.0)); }, 380.0, steam, true },
		{ "water alone at 350 K: none does", [](World::Builder &b, CellId c) { b.set_amount(c, water, mol(5.0)); }, 350.0, steam, false },
		{ "steam in nitrogen at 330 K: water comes down", [](World::Builder &b, CellId c) {
			 b.set_amount(c, steam, mol(1.0));
			 b.set_amount(c, nitrogen, mol(1.0));
		 }, 330.0, water, true },
		{ "steam in nitrogen at 400 K: none does", [](World::Builder &b, CellId c) {
			 b.set_amount(c, steam, mol(1.0));
			 b.set_amount(c, nitrogen, mol(1.0));
		 }, 400.0, water, false },
		{ "steam and carbon dioxide at 320 K: water comes down and takes some of the gas", [](World::Builder &b, CellId c) {
			 b.set_amount(c, steam, mol(1.0));
			 b.set_amount(c, carbon_dioxide, mol(0.5));
		 }, 320.0, water, true },
	};
	for (const Case &c : cases) {
		CAPTURE(c.name);
		const Both x = both(c.fill, c.kelvin);
		REQUIRE_MESSAGE(x.solved.converged, x.solved.why);
		double worst = 0.0;
		const std::string table = compare(x, worst);
		MESSAGE(c.name << ": " << x.solved.rounds << " rounds, T " << x.solved.temperature << " K against " << x.settled_kelvin << ", the largest difference " << worst
						<< " quanta\n"
						<< table);
		CHECK(x.solved.affinity < 1e-9);
		CHECK(x.solved.imbalance < 1e-12);
		CHECK(x.solved.temperature == doctest::Approx(x.settled_kelvin).epsilon(1e-9));
		CHECK(worst < 4.0); // (a part in 1e12 of what moved: the settling stops a quantum short of each reaction's balance)
		// (and it did form, or did not, in both)
		const auto what = static_cast<size_t>(c.what.index);
		CHECK((x.settled.amount[what] > 0) == c.forms);
		CHECK((x.solved.quanta[what] > 0.5) == c.forms);
	}
}
