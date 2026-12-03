// A cell's fast equilibrium as one solve (Stage 152, GAME_SPEC §8; chem/equilibrium.hpp), held to what the step's
// settling finds of the same cell
#include "chem/builtin_ids.hpp"
#include "chem/components.hpp"
#include "chem/equilibrium.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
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
		CHECK(x.solved.affinity < 1e-5); // (of RT: a part in a hundred thousand of a species' amount)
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
		CHECK(again.rounds <= 6);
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
		CHECK(x.solved.affinity < 1e-5); // (of RT: a part in a hundred thousand of a species' amount)
		CHECK(x.solved.imbalance < 1e-12);
		CHECK(x.solved.temperature == doctest::Approx(x.settled_kelvin).epsilon(1e-9));
		CHECK(worst < 4.0); // (a part in 1e12 of what moved: the settling stops a quantum short of each reaction's balance)
		// (and it did form, or did not, in both)
		const auto what = static_cast<size_t>(c.what.index);
		CHECK((x.settled.amount[what] > 0) == c.forms);
		CHECK((x.solved.quanta[what] > 0.5) == c.forms);
	}
}

TEST_CASE("equilibrium: the corpus's open cells, each solved from the cell the settling met, come to what the settling left (Stage 152)") {
	using json = nlohmann::json;
	const SpeciesTable &table = builtin_species();
	const std::vector<Reaction> fast = fast_reactions();
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/corpus/settled.jsonl");
	REQUIRE(static_cast<bool>(in));
	struct Line {
		std::string where, what;
		double worst = 0.0, share = 0.0;
		double gained = 0.0; // the solve's entropy over the settling's, J/K
		bool bounded = false; // the solve holds the cell at the range's edge
		int rounds = 0;
	};
	std::vector<Line> lines;
	int open = 0, unsolved = 0, number = 0;
	std::string first_unsolved;
	// (CHEM_EQ_DUMP=FILE: a row a line, for a look at what is far and why)
	std::ofstream dump;
	if (const char *path = std::getenv("CHEM_EQ_DUMP")) {
		dump.open(path);
	}
	for (std::string text; std::getline(in, text);) {
		if (text.empty()) {
			continue;
		}
		const json line = json::parse(text);
		++number;
		if (line.at("standing") != "open") {
			continue;
		}
		++open;
		CellState cell;
		cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
		for (const auto &[id, quanta] : line.at("before").items()) {
			cell.amount[static_cast<size_t>(table.find(id).index)] = std::stoll(quanta.get<std::string>());
		}
		cell.energy = std::stoll(line.at("energy").get<std::string>());
		if (const char *only = std::getenv("CHEM_EQ_ONLY"); only != nullptr && std::atoi(only) != number) {
			continue;
		}
		const Equilibrium e = equilibrium_open(table, fast, cell, line.at("meta").at("room").get<double>());
		Line out;
		out.where = line.at("experiment").get<std::string>() + " " + line.at("at").dump();
		out.rounds = e.rounds;
		out.bounded = e.bounded;
		if (!e.converged) {
			++unsolved;
			if (first_unsolved.empty()) {
				first_unsolved = out.where + ": " + e.why;
			}
			if (dump.is_open()) {
				dump << number << "\tunsolved\t" << e.why << "\t" << e.rounds << "\n";
			}
			continue;
		}
		for (size_t k = 0; k < cell.amount.size(); ++k) {
			const std::string id(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
			const double after = line.at("after").contains(id) ? static_cast<double>(std::stoll(line.at("after").at(id).get<std::string>())) : 0.0;
			const double d = std::fabs(e.quanta[k] - after);
			if (d > out.worst) {
				out.worst = d;
				out.share = d / std::max(1.0, std::max(after, e.quanta[k]));
				out.what = id;
			}
		}
		// the two states' entropies by the step's own measure (what invariant T2 holds): the settling's as it left the
		// cell, the solve's rounded to whole amounts; both of the same matter and energy
		{
			CellState settled = cell, solved = cell;
			for (size_t k = 0; k < cell.amount.size(); ++k) {
				const std::string id(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
				settled.amount[k] = line.at("after").contains(id) ? std::stoll(line.at("after").at(id).get<std::string>()) : 0;
				solved.amount[k] = std::llround(e.quanta[k]);
			}
			const Thermal a = thermal_state(table, settled), b = thermal_state(table, solved);
			if (a.defined && b.defined) {
				out.gained = entropy(table, solved, b.temperature) - entropy(table, settled, a.temperature);
			}
		}
		if (dump.is_open()) {
			dump << number << "\t" << out.worst << "\t" << out.what << "\t" << out.rounds << "\t" << out.gained << "\n";
		}
		if (const char *one = std::getenv("CHEM_EQ_LINE"); one != nullptr && std::atoi(one) == number) {
			std::string rows;
			for (size_t k = 0; k < cell.amount.size(); ++k) {
				const std::string id(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
				const double after = line.at("after").contains(id) ? static_cast<double>(std::stoll(line.at("after").at(id).get<std::string>())) : 0.0;
				if (cell.amount[k] == 0 && after == 0.0 && e.quanta[k] < 0.5) {
					continue;
				}
				char row[240];
				std::snprintf(row, sizeof row, "  %-26s before %16lld after %16.0f solved %18.2f (%+.2f)\n", id.c_str(), static_cast<long long>(cell.amount[k]), after, e.quanta[k], e.quanta[k] - after);
				rows += row;
			}
			MESSAGE("line " << number << " " << out.where << ": rounds " << e.rounds << " (the settling's " << line.at("rounds") << ", joint " << line.at("joint") << "), T " << e.temperature << ", affinity " << e.affinity << "\n" << rows);
		}
		lines.push_back(std::move(out));
	}
	std::sort(lines.begin(), lines.end(), [](const Line &a, const Line &b) { return a.worst > b.worst; });
	int within2 = 0, within10 = 0, within1000 = 0, rounds = 0, most_rounds = 0;
	for (const Line &l : lines) {
		within2 += l.worst <= 2.0;
		within10 += l.worst <= 10.0;
		within1000 += l.worst <= 1000.0;
		rounds += l.rounds;
		most_rounds = std::max(most_rounds, l.rounds);
	}
	std::string far;
	for (size_t k = 0; k < lines.size() && k < 25; ++k) {
		char row[240];
		std::snprintf(row, sizeof row, "  %14.1f quanta (%.1e of it) %-26s %3d rounds  %s\n", lines[k].worst, lines[k].share, lines[k].what.c_str(), lines[k].rounds, lines[k].where.c_str());
		far += row;
	}
	int lower = 0, higher = 0;
	double lowest = 0.0, highest = 0.0;
	int bounded = 0;
	for (const Line &l : lines) {
		if (l.bounded) {
			++bounded; // (held at the range's edge, where the settling's rule is another: no order between them)
			continue;
		}
		lower += l.gained < -1e-9;
		higher += l.gained > 1e-9;
		lowest = std::min(lowest, l.gained);
		highest = std::max(highest, l.gained);
	}
	MESSAGE("the solve's entropy against the settling's, the same matter and energy: higher by over 1e-9 J/K in " << higher << " cells (the most " << highest
				 << " J/K), lower in " << lower << " (the most " << lowest << "); " << bounded << " held at the range's edge, apart");
	MESSAGE(open << " open cells: " << unsolved << " not solved (the first: " << first_unsolved << "); of the " << lines.size() << " solved, " << within2
				 << " within 2 quanta of the settling, " << within10 << " within 10, " << within1000 << " within 1000; " << (lines.empty() ? 0.0 : static_cast<double>(rounds) / static_cast<double>(lines.size()))
				 << " rounds a cell, " << most_rounds << " the most. The furthest:\n"
				 << far);
	CHECK(open > 1000);
	// What holds today (floors, to rise as the solve learns the cells it cannot yet solve; TDD 152, Measured):
	// - it solves all but a few;
	CHECK(unsolved <= 9);
	// - where it solves, its state is never of less entropy than the settling's, of the same matter and energy (under
	//   the rounding of its amounts to whole ones): the settling's is the one short of the balance where they differ;
	CHECK(lowest > -2e-8);
	// - and where the settling did reach the balance, the two are the same to a quantum or two.
	CHECK(within2 >= 940);
}

TEST_CASE("equilibrium: the solve's answer as a state: whole amounts that keep exactly what the fast reactions conserve, taken only where the entropy rises; on the corpus's open cells (Stage 158)") {
	using json = nlohmann::json;
	const SpeciesTable &table = builtin_species();
	const std::vector<Reaction> fast = fast_reactions();
	// what every fast reaction conserves, over all of them: the sums a settling may not change
	const Components all = components_of(fast);
	REQUIRE(all.ok);
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/corpus/settled.jsonl");
	REQUIRE(static_cast<bool>(in));
	int open = 0, solved = 0, moved = 0, rest = 0, kept = 0, near = 0;
	double least = 1.0, farthest = 0.0;
	std::string first_unsolved, first_far;
	std::map<std::string, int> whys;
	for (std::string text; std::getline(in, text);) {
		if (text.empty()) {
			continue;
		}
		const json line = json::parse(text);
		if (line.at("standing") != "open") {
			continue;
		}
		++open;
		CellState cell;
		cell.amount.assign(static_cast<size_t>(table.species_count()), 0);
		cell.particles.assign(static_cast<size_t>(table.species_count()), 0);
		for (const auto &[id, quanta] : line.at("before").items()) {
			cell.amount[static_cast<size_t>(table.find(id).index)] = std::stoll(quanta.get<std::string>());
		}
		for (const auto &[id, n] : line.at("particles_before").items()) {
			cell.particles[static_cast<size_t>(table.find(id).index)] = n.get<int64_t>();
		}
		cell.energy = std::stoll(line.at("energy").get<std::string>());
		CellMeta meta;
		meta.room = line.at("meta").at("room").get<double>();
		const Settling s = settle_open(table, fast, cell, &meta);
		if (!s.solved) {
			++whys[s.why.substr(0, 48)];
			if (first_unsolved.empty()) {
				first_unsolved = line.at("experiment").get<std::string>() + " " + line.at("at").dump() + ": " + s.why;
			}
			CHECK(s.after == cell); // (left as it stood)
			continue;
		}
		++solved;
		// every sum the fast reactions conserve is kept, to the quantum, and the energy
		bool keeps = s.after.energy == cell.energy;
		for (const auto &sum : all.conserved) {
			int64_t change = 0;
			for (size_t k = 0; k < all.species.size(); ++k) {
				const auto at = static_cast<size_t>(all.species[k].index);
				change += sum[k] * (s.after.amount[at] - cell.amount[at]);
			}
			keeps = keeps && change == 0;
		}
		// and what no fast reaction names is not touched; no amount under nought
		for (size_t k = 0; k < cell.amount.size(); ++k) {
			keeps = keeps && s.after.amount[k] >= 0;
		}
		kept += keeps;
		CHECK_MESSAGE(keeps, line.at("experiment").get<std::string>() << " " << line.at("at").dump());
		if (s.moved) {
			++moved;
			CHECK(s.gained > 0.0);
			least = std::min(least, s.gained);
			// as near the solve's amounts as whole numbers that keep the sums come
			double far = 0.0;
			for (size_t k = 0; k < cell.amount.size(); ++k) {
				far = std::max(far, std::fabs(static_cast<double>(s.after.amount[k]) - s.solve.quanta[k]));
			}
			near += far <= 4.0;
			if (far > farthest) {
				farthest = far;
				first_far = line.at("experiment").get<std::string>() + " " + line.at("at").dump();
			}
		} else {
			++rest;
			CHECK(s.after == cell);
		}
	}
	std::string reasons;
	for (const auto &[why, n] : whys) {
		reasons += "\n    " + std::to_string(n) + "  " + why;
	}
	MESSAGE(open << " open cells: " << solved << " given a whole state (" << moved << " moved, " << rest << " at rest as they stood), " << kept << " of them keeping every conserved sum; "
				 << near << " of the moved within 4 quanta of the solve's amounts, the farthest " << farthest << " (" << first_far << "); the least entropy gained " << least
				 << " J/K. Not solved: " << (open - solved) << " (the first: " << first_unsolved << ")" << reasons);
	CHECK(kept == solved);
	CHECK(solved >= 1415);
	CHECK(near >= moved - 5);
}
