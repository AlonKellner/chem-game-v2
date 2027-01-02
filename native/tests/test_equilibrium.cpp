// A cell's fast equilibrium as one solve (Stage 152, GAME_SPEC §8; chem/equilibrium.hpp), held to what the step's
// settling finds of the same cell
#include "chem/builtin_ids.hpp"
#include "chem/components.hpp"
#include "chem/equilibrium.hpp"
#include "chem/invariants.hpp"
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
		const Equilibrium e = equilibrium_open(table, fast, cell, line.at("meta").at("room").get<double>(), line.at("meta").value("head", 0.0)); // (Stage 428: a layer's head)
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
	// - it solves all but a few (Stage 321: 11, from 9, by the sample alone: harvested again with the mixing terms, it
	//   holds 1407 open cells, dumas's and heating_curve's among them; main's sample, 1427 cells, is 9 with them too). (Stage 563: 13, by the
	//   sample harvested again: films of ethanol, acetone and water, ice and carbonated water, none with a new species);
	CHECK(unsolved <= 13);
	// - where it solves, its state is never of less entropy than the settling's, of the same matter and energy (under
	//   the rounding of its amounts to whole ones): the settling's is the one short of the balance where they differ;
	CHECK(lowest > -2e-8);
	// - and where the settling did reach the balance, the two are the same to a quantum or two. (Stage 256: 915, from
	//   940, by the sample alone: the ammine's play again took 197 lines, 163 of them where the settling stops short
	//   of the balance (133 of 170 before), and the size left out 30 of the others'; of the others' lines the share
	//   within 2 is as it was, 72.6 % of them against 72.4 %). (Stage 321: 907, the sample harvested again, 65.0 % of
	//   the solved against 64.5 %). (Stage 563: 901 of 1360, 66.3 %, the sample harvested again; Stage 830: 956
	//   of 1412, 67.7 %, again)
	CHECK(within2 >= 901);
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
	int open = 0, solved = 0, moved = 0, rest = 0, kept = 0, near = 0, exact = 0;
	int same = 0, stays = 0, edged = 0;
	std::string first_moving;
	EquilibriumSolver one(fast);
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
		meta.head = line.at("meta").value("head", 0.0); // (Stage 428) a layer's, which its chemistry reads
		meta.layer = meta.head != 0.0;
		const Settling s = settle_open(table, fast, cell, &meta);
		// one solver for every cell (what a simulation holds) gives what a new one gives, to the bit
		{
			const Settling ones = one.settle(table, cell, &meta);
			same += ones.solved == s.solved && ones.moved == s.moved && ones.after == s.after && ones.solve.quanta == s.solve.quanta && ones.solve.rounds == s.solve.rounds &&
					ones.extents == s.extents;
		}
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
			// (Stage 162) a cell held at the activity model's range is left within it, by the measure the step and P1
			// read (cell_mixtures): never a hair past the edge, where nothing would hold it
			if (s.solve.bounded) {
				++edged;
				CHECK_MESSAGE(ionic_strength(table, s.after) <= MOST_IONIC_STRENGTH, line.at("experiment").get<std::string>() << " " << line.at("at").dump());
			}
			// the state taken is at rest: settled again it does not move
			{
				const Settling again = one.settle(table, s.after, &meta);
				stays += again.solved && !again.moved;
				if (!(again.solved && !again.moved) && first_moving.empty()) {
					first_moving = line.at("experiment").get<std::string>() + " " + line.at("at").dump() + (again.solved ? "" : ": " + again.why);
				}
			}
			// the change told as whole extents of the reactions: they make it, to the quantum
			{
				std::vector<int64_t> made(cell.amount.size(), 0);
				for (const auto &[reaction, extent] : s.extents) {
					for (const Term &term : fast[reaction].terms()) {
						made[static_cast<size_t>(term.species.index)] += extent * term.nu;
					}
				}
				bool makes = true;
				for (size_t k = 0; k < cell.amount.size(); ++k) {
					makes = makes && made[k] == s.after.amount[k] - cell.amount[k];
				}
				CHECK(makes == s.exact);
				exact += makes;
			}
			// (its entropy by the difference of the two states' is not under the cell's, within T2's own tolerance)
			// (its entropy is not under the cell's: by the two states' difference, as far as that is known, invariant
			// T1's own tolerance)
			CHECK_MESSAGE(s.gained >= -(1e-9 + 8e-16 * std::fabs(s.entropy)), line.at("experiment").get<std::string>() << " " << line.at("at").dump());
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
				 << near << " of the moved within 4 quanta of the first solve's amounts, the farthest " << farthest << " (" << first_far << "); the least entropy gained " << least
				 << " J/K; " << exact << " of the moved told exactly as extents of their reactions; " << stays << " of the moved at rest where they were taken to (the first that is not: " << first_moving << "). Not solved: " << (open - solved) << " (the first: " << first_unsolved << ")" << reasons);
	CHECK(kept == solved);
	CHECK(solved >= 1360); // (Stage 563: the sample harvested again, 1373 open cells, 13 not solved)
	CHECK(same == open);
	// (the others: a small species the solve leaves at a half, to the solve's own tenth of a quantum, made whole the
	// other way from the state taken; settled once more they stay)
	CHECK(stays >= moved - 3);
	CHECK(exact == moved);
	MESSAGE("one solver kept " << one.plans() << " plans for the " << open << " cells");
	MESSAGE(edged << " of the moved held at the activity model's range, each left within it");
	// (the others: where the second tier solved a mixture's main species again, against the minor ones made whole)
	CHECK(near >= moved - 60);
}

TEST_CASE("equilibrium: World::settle takes a change that keeps every element and the charge, as one entry of no one reaction, and refuses any other (Stage 158)") {
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId cell = b.add_cell("cell");
	b.set_amount(cell, water, Amount{ 1000 }).set_amount(cell, hydrogen_ion, Amount{ 10 }).set_amount(cell, hydroxide_ion, Amount{ 10 });
	b.set_temperature(cell, 298.15);
	std::optional<World> world = b.build();
	REQUIRE(world);
	const CellState before = world->snapshot_cell(cell);
	// an ion alone: the charge; water from nothing: the elements; more than there is
	const SpeciesAmount charged[] = { { hydrogen_ion, Amount{ -1 } } };
	CHECK(world->settle(cell, charged) == Refusal::Unbalanced);
	const SpeciesAmount made[] = { { water, Amount{ 1 } } };
	CHECK(world->settle(cell, made) == Refusal::Unbalanced);
	const SpeciesAmount much[] = { { hydrogen_ion, Amount{ -11 } }, { hydroxide_ion, Amount{ -11 } }, { water, Amount{ 11 } } };
	CHECK(world->settle(cell, much) == Refusal::Insufficient);
	CHECK(world->snapshot_cell(cell) == before);
	CHECK(world->settle(CellId{ 7 }, much) == Refusal::UnknownCell);
	// what keeps them is taken: the amounts change, the energy does not
	const SpeciesAmount neutral[] = { { hydrogen_ion, Amount{ -4 } }, { hydroxide_ion, Amount{ -4 } }, { water, Amount{ 4 } } };
	REQUIRE(world->settle(cell, neutral) == Refusal::None);
	const CellState &after = world->snapshot_cell(cell);
	CHECK(after.amount[static_cast<size_t>(water.index)] == 1004);
	CHECK(after.amount[static_cast<size_t>(hydrogen_ion.index)] == 6);
	CHECK(after.energy == before.energy);
	const StepTrace trace = world->close_step();
	REQUIRE(trace.ledger.size() == 1);
	CHECK(trace.ledger[0].kind == LedgerEntry::Kind::Transform);
	CHECK(trace.ledger[0].extent == 0);
	CHECK(trace.ledger[0].delta.size() == 3);
}

TEST_CASE("equilibrium: steps whose open cells are settled by the solve keep every invariant, tell each change as its reactions' extents, and come to the same cell twice (Stage 158)") {
	using namespace builtin;
	struct Case {
		const char *name;
		std::function<void(World::Builder &, CellId)> fill;
		double kelvin;
	};
	const std::vector<Case> cases = {
		{ "water under dry air", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(5.0));
			 b.set_amount(c, nitrogen, mol(0.02));
		 }, 298.15 },
		{ "carbon dioxide over water", [](World::Builder &b, CellId c) {
			 b.set_amount(c, water, mol(27.75));
			 b.set_amount(c, nitrogen, mol(0.02));
			 b.set_amount(c, carbon_dioxide, mol(0.01));
		 }, 298.15 },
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
		{ "steam past its saturation in dry air: water comes down", [](World::Builder &b, CellId c) {
			 b.set_amount(c, steam, mol(0.01));
			 b.set_amount(c, nitrogen, mol(0.02));
		 }, 298.15 },
	};
	const SpeciesTable &table = builtin_species();
	const std::vector<Reaction> all(builtin_reactions().begin(), builtin_reactions().end());
	for (const Case &c : cases) {
		CAPTURE(c.name);
		const auto play = [&](bool solving, uint64_t &solved, int &settlings, bool &told) {
			World::Builder b(table);
			const CellId cell = b.add_cell("cell");
			c.fill(b, cell);
			b.set_temperature(cell, c.kelvin);
			std::string why;
			std::optional<World> world = b.build(&why);
			REQUIRE_MESSAGE(world, why);
			Simulation sim(std::move(*world), all);
			sim.set_solving(solving);
			settlings = 0;
			told = true;
			for (int step = 0; step < 3; ++step) {
				const StepTrace trace = sim.step();
				const Violations v = check_all(table, trace, sim.equilibria());
				CHECK_MESSAGE(v.empty(), (v.empty() ? std::string() : v[0]));
				// each settling of the solve's: one entry of no one reaction, its change the sum of the extents told
				for (const LedgerEntry &entry : trace.ledger) {
					if (entry.kind != LedgerEntry::Kind::Transform || entry.extent != 0 || entry.delta.empty()) {
						continue;
					}
					++settlings;
					std::vector<int64_t> made(static_cast<size_t>(table.species_count()), 0);
					const StepFlows &flows = sim.flows();
					for (size_t r = 0; r < sim.equilibria().size(); ++r) {
						const int64_t extent = flows.extent_of(static_cast<size_t>(entry.from.index), (flows.reactions - sim.equilibria().size()) + r);
						for (const Term &term : sim.equilibria()[r].terms()) {
							made[static_cast<size_t>(term.species.index)] += extent * term.nu;
						}
					}
					for (const SpeciesAmount &d : entry.delta) {
						made[static_cast<size_t>(d.species.index)] -= d.amount.quanta;
					}
					told = told && std::all_of(made.begin(), made.end(), [](int64_t x) { return x == 0; });
				}
			}
			solved = sim.solved();
			CHECK(sim.unsolved() == 0);
			return sim.world().snapshot_cell(CellId{ 0 });
		};
		uint64_t solved = 0, none = 0;
		int settlings = 0, old = 0;
		bool told = false, unused = false;
		const CellState on = play(true, solved, settlings, told);
		CHECK(solved > 0);
		CHECK(settlings >= 1); // (the first step's: the cell as it was made is not at its balance)
		CHECK(settlings <= 2); // (and at most the heat's after it: a cell at its balance is not moved again)
		CHECK(told);
		// the same again: the same cell, to the quantum
		uint64_t again = 0;
		int settlings2 = 0;
		CHECK(play(true, again, settlings2, unused) == on);
		// and beside the step's own settling of the same cell
		const CellState off = play(false, none, old, unused);
		CHECK(none == 0);
		CHECK(old == 0);
		double worst = 0.0;
		std::string what;
		for (size_t k = 0; k < on.amount.size(); ++k) {
			const double d = std::fabs(static_cast<double>(on.amount[k] - off.amount[k]));
			if (d > worst) {
				worst = d;
				what = std::string(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
			}
		}
		MESSAGE(std::string(c.name) << ": " << settlings << " settlings by the solve in 3 steps; from the step's own settling the furthest is " << what << ", by " << worst << " quanta");
	}
}

TEST_CASE("equilibrium: a flask of copper sulfate boiled down to the activity model's range is settled within it, not a hair past its edge (Stage 162)") {
	// main's verification after Stage 160 (chem_tests.solution.14, the build that stops at an invariant): the solve
	// stands at the range's edge to a part in 1e13, and its whole state stood 0.004 of a quantum of water past it,
	// where nothing holds a cell (within_range) and P1 asks the whole evaporation of it. The cell as it stood there.
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	const CellId flask = b.add_rigid_cell("flask", 250e-6);
	// (Stage 321) open to the room's air, as the flask was (solution.14's): the solve is of an open cell, and a sealed
	// one is the step's own settling's (a sealed cell's energy is its own, not the room's enthalpy: the solve's answer
	// stood 0.0075 K off it, and was let go once copper's bisulfate pair changed)
	const CellId air = b.add_cell("air");
	b.add_edge(flask, air, PHASES_GAS);
	b.set_amount(air, nitrogen, Amount{ 1000000000000000 }).set_temperature(air, 293.15);
	b.set_amount(flask, water, Amount{ 501699037222 }).set_amount(flask, steam, Amount{ 7555233403 }).set_amount(flask, glass, Amount{ 1664364296057 });
	b.set_amount(flask, hydrogen_ion, Amount{ 5247165 }).set_amount(flask, hydroxide_ion, Amount{ 13 }).set_amount(flask, copper_ion, Amount{ 45183889598 });
	b.set_amount(flask, sulfate_ion, Amount{ 45189136750 }).set_amount(flask, hydrogen_sulfate_ion, Amount{ 10863250 });
	b.set_amount(flask, copper_hydroxide_ion, Amount{ 16110402 });
	b.set_temperature(flask, 387.6678);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	// a little heat at a time, as the flame gave it: each cell on the way is settled within the range
	EquilibriumSolver solver(fast_reactions());
	CellState cell = world->snapshot_cell(flask);
	const CellMeta meta = world->meta(flask);
	int held = 0;
	for (int k = 0; k < 400; ++k) {
		cell.energy += 20000000; // 0.02 J
		const Settling s = solver.settle(table, cell, &meta);
		if (!s.solved) {
			continue; // (left to the step's own settling)
		}
		held += s.solve.bounded;
		if (s.moved) {
			cell = s.after;
		}
		CAPTURE(k);
		REQUIRE(ionic_strength(table, cell) <= MOST_IONIC_STRENGTH);
	}
	CHECK(held > 300); // (it stands at the edge all the way)
}

TEST_CASE("equilibrium: an oil beside the water holds none of its ions: no reaction carries the solution past the activity model's range (Stage 1853)") {
	// the air over a beaker of boiling water under dodecane (test_thin_oil_1853.cpp), its mist's last water: 23 quanta, an ion of
	// each sign, a quantum of dodecane. Its range counted the dodecane with the water (3 quanta for the ions of 2), and X3, by the
	// solvent alone as molality is, found 27.75 mol/kg
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const SpeciesId an_oil = table.find("dodecane"), a_solvent = table.find("ethanol");
	REQUIRE(table.has(an_oil));
	REQUIRE(table.has(a_solvent));
	const Reaction *boils = nullptr;
	for (const Reaction &r : fast_reactions()) {
		boils = r.id() == "water_vaporization" ? &r : boils;
	}
	REQUIRE(boils != nullptr);
	int held = 0;
	for (const SpeciesId beside : { an_oil, a_solvent }) {
		for (const int64_t oil : { INT64_C(0), INT64_C(1), INT64_C(7), INT64_C(100000) }) {
			for (const int64_t ions : { INT64_C(1), INT64_C(40), INT64_C(3000) }) {
				const auto with = [&](int64_t waters) {
					World::Builder b(table);
					const CellId cup = b.add_rigid_cell("cup", 250e-6);
					b.set_amount(cup, water, Amount{ waters }).set_amount(cup, hydrogen_ion, Amount{ ions }).set_amount(cup, hydroxide_ion, Amount{ ions });
					b.set_amount(cup, beside, Amount{ oil }).set_temperature(cup, 373.0);
					std::string why;
					const std::optional<World> world = b.build(&why);
					REQUIRE_MESSAGE(world, why);
					return world->snapshot_cell(cup);
				};
				const CellState cell = with(23 * ions);
				CAPTURE(std::string(table.species(beside).id));
				CAPTURE(oil);
				CAPTURE(ions);
				REQUIRE(ionic_strength(table, cell) <= MOST_IONIC_STRENGTH);
				const int64_t most = 23 * ions - 1;
				const int64_t goes = within_range(table, cell_mixtures(table, cell), boils->terms(), true, most);
				CHECK(ionic_strength(table, with(23 * ions - goes)) <= MOST_IONIC_STRENGTH * (1.0 + 1e-9));
				if (goes < most) { // and no sooner than it must: one more is past it
					++held;
					CHECK(ionic_strength(table, with(23 * ions - goes - 1)) > MOST_IONIC_STRENGTH * (1.0 - 1e-9));
				}
			}
		}
	}
	CHECK(held >= 12); // (every one beside dodecane, which holds none of the ions)
}

TEST_CASE("equilibrium: a trace of water in an oil, a few quanta of oxygen in it, ends each step at its balance with its steam (Stage 1853)") {
	// the cell over a beaker's boiling water (test_thin_oil_1853.cpp): its air and steam, its oil, and 12 umol of water with 15
	// quanta of oxygen in it. The joint solve's oxygen, made whole quanta, moved the water off its steam by more than P1 allows
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const SpeciesId an_oil = table.find("dodecane"), its_vapour = table.find("dodecane_vapour");
	REQUIRE(table.has(an_oil));
	REQUIRE(table.has(its_vapour));
	const std::vector<Reaction> all(builtin_reactions().begin(), builtin_reactions().end());
	int traces = 0;
	size_t off = 0;
	std::string first;
	for (int k = 0; k < 24; ++k) {
		World::Builder b(table);
		const CellId room = b.add_cell("room");
		const CellId over = b.add_rigid_cell("over", 281.5e-6);
		b.add_edge(over, room, PHASES_GAS);
		b.set_amount(room, nitrogen, Amount{ 40000000000000 }).set_temperature(room, 293.15);
		b.set_amount(over, water, Amount{ 12078576 + 137911 * k }).set_amount(over, steam, Amount{ 5521479564 });
		b.set_amount(over, nitrogen, Amount{ 3025109248 }).set_amount(over, oxygen, Amount{ 808502176 }).set_amount(over, carbon_dioxide, Amount{ 1736141 });
		b.set_amount(over, an_oil, Amount{ 17429489030 }).set_amount(over, its_vapour, Amount{ 93493330 }).set_amount(over, oxygen_aq, Amount{ 15 });
		b.set_temperature(over, 359.025190418);
		std::string why;
		std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		Simulation sim(*world, all);
		for (int step = 0; step < 8; ++step) {
			const StepTrace trace = sim.step();
			const Violations found = check_P1(table, trace, sim.equilibria());
			if (!found.empty() && first.empty()) {
				first = found[0];
			}
			off += found.size();
			const int64_t left = sim.world().amount(over, water).quanta;
			traces += left > 0 && left < 100000000 && sim.world().amount(over, oxygen_aq).quanta > 0;
		}
	}
	MESSAGE(traces << " steps ended with a trace of water and oxygen in it; off its balance " << off << " " << first);
	CHECK(traces > 20);
	CHECK(off == 0);
}

TEST_CASE("speciation: a film of water in air has its ions by shares of a quantum, and reads the pH and the conductivity a litre of the same water reads (Stage 161)") {
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	const std::vector<Reaction> all(builtin_reactions().begin(), builtin_reactions().end());
	struct Read {
		double ph_whole = 0.0, ph_real = 0.0, kappa_whole = 0.0, kappa_real = 0.0, hydrogen = 0.0;
		int64_t hydrogen_whole = 0;
	};
	// water under damp air of 420 ppm of carbon dioxide, a thousand times the water by amount: the air's share stands
	const auto read = [&](double water_mol) {
		World::Builder b(table);
		const CellId cell = b.add_cell("cell");
		b.set_amount(cell, water, mol(water_mol)).set_amount(cell, nitrogen, mol(1000.0 * water_mol)).set_amount(cell, carbon_dioxide, mol(0.42 * water_mol));
		b.set_amount(cell, steam, mol(32.5 * water_mol)); // (the air at its saturation with water, 3.17 kPa: the film stays)
		b.set_temperature(cell, 298.15);
		std::string why;
		std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		Simulation sim(std::move(*world), all);
		sim.step();
		const CellState &state = sim.world().snapshot_cell(cell);
		double kelvin = 0.0;
		REQUIRE(sim.world().temperature(cell, kelvin));
		const std::vector<double> real = sim.speciation(state, sim.world().meta(cell));
		Read out;
		REQUIRE(ph(table, state, kelvin, out.ph_whole));
		REQUIRE(ph(table, std::span<const double>(real), kelvin, out.ph_real));
		REQUIRE(conductivity(table, state, kelvin, out.kappa_whole));
		REQUIRE(conductivity(table, std::span<const double>(real), kelvin, out.kappa_real));
		out.hydrogen = real[static_cast<size_t>(hydrogen_ion.index)];
		out.hydrogen_whole = state.amount[static_cast<size_t>(hydrogen_ion.index)];
		// what takes part in nothing is whole in it, and every amount is the cell's to a few quanta or a part in 1e5 of
		// it (a film's water and its vapour are whole by the second tier: against the film's ions made whole, some
		// quanta from where the real answer has them: Stage 158)
		CHECK(real[static_cast<size_t>(nitrogen.index)] == static_cast<double>(state.amount[static_cast<size_t>(nitrogen.index)]));
		for (size_t k = 0; k < real.size(); ++k) {
			CHECK(std::fabs(real[k] - static_cast<double>(state.amount[k])) < 3.0 + 1e-5 * static_cast<double>(state.amount[k]));
		}
		return out;
	};
	const Read film = read(1.0e-4 / 18.015), litre = read(1000.0 / 18.015); // 0.1 mg, a kilogram
	MESSAGE("a film of 0.1 mg: " << film.hydrogen << " quanta of hydrogen ions (" << film.hydrogen_whole << " whole), pH " << film.ph_real << " (of its whole amounts " << film.ph_whole
								 << "), " << film.kappa_real * 1e4 << " uS/cm (" << film.kappa_whole * 1e4 << "); a kilogram: pH " << litre.ph_real << ", " << litre.kappa_real * 1e4 << " uS/cm");
	// a kilogram's ions are 1e9 quanta: whole or real, the same reading
	CHECK(litre.ph_real == doctest::Approx(litre.ph_whole).epsilon(1e-6));
	CHECK(litre.kappa_real == doctest::Approx(litre.kappa_whole).epsilon(1e-6));
	// the film holds under a quantum of each ion: no whole number says how much
	CHECK(film.hydrogen > 0.0);
	CHECK(film.hydrogen < 1.0);
	// and read of its speciation it is the same water
	CHECK(film.ph_real == doctest::Approx(litre.ph_real).epsilon(2e-3));
	CHECK(film.kappa_real == doctest::Approx(litre.kappa_real).epsilon(0.02));
}

TEST_CASE("measured: starch holds iodine by Khan's constants and Takahashi's heat: a kilogram of water half saturated at his free iodine, 1.4 to 20.4 C, settles there; -16,800 cal a mole; 19.5 mg to 100 mg of amylose (Stage 572)") {
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	// Takahashi and Ono 1972: dH -16,800 cal per mol of I2, by calorimetry at 25 C
	const double dh = table.species(starch_iodine_aq).hf - table.species(starch_aq).hf - table.species(iodine_aq).hf;
	CHECK(dh == doctest::Approx(-16800.0 * 4.184).scale(0.0).epsilon(1e-3));
	// a segment holds one I2: 19.5 mg to 100 mg of amylose (Khan 1970 at 20.4 C)
	CHECK(100.0 * static_cast<double>(table.molar_mass_ug(iodine_aq)) / static_cast<double>(table.molar_mass_ug(starch_aq)) == doctest::Approx(19.5).scale(0.0).epsilon(0.01));
	// Khan 1970, Table 5.12: the free iodine at half saturation, its reciprocal the constant
	struct Point {
		double celsius, free_m;
	};
	const double segments = 1e-5; // mol in a kilogram of water
	double last = 0.0;
	for (const Point &p : { Point{ 1.4, 0.25e-6 }, Point{ 7.7, 0.50e-6 }, Point{ 14.2, 0.92e-6 }, Point{ 20.4, 1.50e-6 } }) {
		const Both x = both([&](World::Builder &b, CellId c) {
			b.set_amount(c, water, mol(55.508));
			b.set_amount(c, nitrogen, mol(0.02));
			b.set_amount(c, starch_aq, mol(segments));
			b.set_amount(c, iodine_aq, mol(0.5 * segments + p.free_m));
		},
				p.celsius + 273.15);
		const auto held = [&](SpeciesId s) { return static_cast<double>(x.settled.amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM; };
		const double bound = held(starch_iodine_aq), free_segments = held(starch_aq), free_iodine = held(iodine_aq);
		const double k = bound / (free_segments * free_iodine);
		MESSAGE(p.celsius << " C: " << bound / segments << " of the segments hold iodine, the free " << free_iodine * 1e6 << " uM; K " << k << " against Khan's " << 1.0 / p.free_m);
		CHECK(k == doctest::Approx(1.0 / p.free_m).scale(0.0).epsilon(0.15));
		CHECK(bound / segments == doctest::Approx(0.5).scale(0.0).epsilon(0.1));
		CHECK((last == 0.0 || k < last)); // looser as it warms
		last = k;
	}
}

// (Stage 562) Cells the experiments hold (quanta, 1e-12 mol) whose last liquid is going: the spirit burner's hot gas with a
// trace of ethanol and water (it took 24 rounds to no answer), the Dumas flask's vapour with its last quanta of acetone, and
// the burned magnesium's steam with a film that holds one magnesium ion
TEST_CASE("equilibrium: a cell whose liquid goes whole is answered without it, what was dissolved a solid; one whose liquid stays keeps it (Stage 562)") {
	using namespace builtin;
	const SpeciesTable &table = builtin_species();
	struct Case {
		std::string name;
		std::vector<std::pair<SpeciesId, int64_t>> holds;
		double kelvin; // with its liquid as it is
		bool dry;
	};
	const std::vector<Case> cases = {
		{ "a spirit burner's", { { water, 16 }, { steam, 28 }, { ethanol, 1089314 }, { ethanol_vapour, 2012998 } }, 729.1, true },
		{ "a Dumas flask's", { { carbon_dioxide, 267462 }, { water, 1 }, { steam, 58367825 }, { nitrogen, 496352659 }, { oxygen, 131940952 }, { acetone, 32 }, { acetone_vapour, 12338894320 } }, 335.0, true },
		{ "burned magnesium's", { { carbon_dioxide, 3468 }, { water, 95 }, { steam, 926603133 }, { nitrogen, 4711773 }, { oxygen, 1253605 }, { hydroxide_ion, 2 }, { magnesium_ion, 1 }, { magnesium_oxide, 10285949392 } }, 390.0, true },
		{ "water under its steam", { { water, 2000000000 }, { steam, 900000000 }, { nitrogen, 4711773 } }, 390.0, false },
		{ "ethanol that boils in part", { { ethanol, 500000000 }, { ethanol_vapour, 20000000 }, { nitrogen, 20000000 } }, 400.0, false },
	};
	const std::vector<Reaction> fast = fast_reactions();
	for (const Case &x : cases) {
		CAPTURE(x.name);
		World::Builder b(table);
		const CellId cell = b.add_cell("cell");
		for (const auto &[s, n] : x.holds) {
			b.set_amount(cell, s, Amount{ n });
		}
		b.set_temperature(cell, x.kelvin);
		std::string why;
		const std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		const CellState before = world->snapshot_cell(cell);
		const Settling s = settle_open(table, fast, before);
		REQUIRE_MESSAGE(s.solved, s.why);
		int64_t liquid = 0;
		for (int k = 0; k < table.species_count(); ++k) {
			const Phase phase = table.species(SpeciesId{ k }).phase;
			liquid += phase == Phase::Liquid || phase == Phase::Aqueous ? s.after.amount[static_cast<size_t>(k)] : 0;
		}
		MESSAGE(x.name << ": " << s.solve.rounds << " rounds, " << s.solve.temperature << " K, " << liquid << " quanta of liquid");
		CHECK((liquid == 0) == x.dry);
		CHECK(s.solve.rounds <= 16);
		CHECK(s.gained >= -1e-15 * std::fabs(s.entropy));
		CHECK(s.after.energy == before.energy);
		// at rest there: solved again it does not move, and the elements are as they were
		CHECK_FALSE(settle_open(table, fast, s.after).moved);
		std::vector<int64_t> atoms(std::tuple_size_v<Atoms>, 0);
		for (int k = 0; k < table.species_count(); ++k) {
			const auto at = static_cast<size_t>(k);
			for (size_t e = 0; e < atoms.size(); ++e) {
				atoms[e] += static_cast<int64_t>(table.species(SpeciesId{ k }).atoms[e]) * (s.after.amount[at] - before.amount[at]);
			}
		}
		CHECK(std::all_of(atoms.begin(), atoms.end(), [](int64_t change) { return change == 0; }));
	}
}

TEST_CASE("equilibrium: a pour of manganese sulfate and phosphate into a little lye is solved at every amount of its last hydroxide, and its whole amounts make no species that is not there (Stage 1532)") {
	// The review's C-32 (Critic, 2026-12-25): one recipe in some thirty left its cell 14 kJ/mol from neutralisation's balance
	// (P1), one in eight settled to less entropy (T1). The cells as the steps met them
	const SpeciesTable &table = builtin_species();
	const std::vector<std::pair<std::string, int64_t>> spent = { { "carbon_dioxide", 701 }, { "water", 460557562186 }, { "steam", 837339285 }, { "nitrogen", 20489382346 }, { "oxygen", 5446544667 }, { "hydrogen_ion", 3312 }, { "hydroxide_ion", 61542 }, { "sulfate_ion", 119723320 }, { "hydrogen_sulfate_ion", 2263 }, { "sodium_ion", 40300000 }, { "chloride_ion", 6400000 }, { "potassium_ion", 13426465 }, { "carbonate_ion", 118 }, { "bicarbonate_ion", 2326 }, { "carbon_dioxide_aq", 2714 }, { "phosphate_ion", 9422 }, { "hydrogen_phosphate_ion", 10609485 }, { "dihydrogen_phosphate_ion", 674265 }, { "phosphoric_acid_aq", 682 }, { "iron_ii_ion", 1005 }, { "nitrate_ion", 2100000 }, { "iron_iii_hydroxide", 700000 }, { "manganese_ion", 107745506 }, { "manganese_carbonate", 11234651 }, { "manganese_hydroxide", 33803 }, { "iron_ii_phosphate", 1066296 }, { "iron_ii_hydroxo_ion", 107 }, { "manganese_hydroxo_ion", 711602 } };
	const std::vector<std::pair<std::string, int64_t>> led = { { "carbon_dioxide", 1928588 }, { "water", 794564749028 }, { "steam", 828739508 }, { "nitrogen", 20294167412 }, { "oxygen", 5394652090 }, { "hydrogen_ion", 1921 }, { "hydroxide_ion", 1799 }, { "sulfate_ion", 264242963 }, { "hydrogen_sulfate_ion", 1117 }, { "sodium_ion", 40300000 }, { "chloride_ion", 6400000 }, { "potassium_ion", 29633320 }, { "carbonate_ion", 180 }, { "bicarbonate_ion", 193789 }, { "carbon_dioxide_aq", 35776 }, { "phosphate_ion", 253 }, { "hydrogen_phosphate_ion", 15439006 }, { "dihydrogen_phosphate_ion", 12085372 }, { "phosphoric_acid_aq", 133 }, { "iron_ii_ion", 37107 }, { "nitrate_ion", 2100000 }, { "iron_iii_hydroxide", 700000 }, { "manganese_ion", 255055499 }, { "manganese_carbonate", 9161959 }, { "iron_ii_phosphate", 1054278 }, { "iron_ii_hydroxo_ion", 59 }, { "manganese_hydroxo_ion", 26622 } };
	const std::vector<Reaction> fast = fast_reactions();
	const auto settled = [&](const std::vector<std::pair<std::string, int64_t>> &holds, const std::string &varied, int64_t more, double kelvin, CellState &before) {
		World::Builder b(table);
		const CellId cell = b.add_cell("cell");
		for (const auto &[id, n] : holds) {
			b.set_amount(cell, table.find(id), Amount{ n + (id == varied ? more : 0) });
		}
		b.set_temperature(cell, kelvin);
		std::string why;
		const std::optional<World> world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		before = world->snapshot_cell(cell);
		return settle_open(table, fast, before);
	};
	// a solid that runs out in a part step: what is left of it is nought, or its numbers' last place, by the amount
	int unsolved = 0;
	for (int64_t k = 0; k < 400; ++k) {
		CellState before;
		unsolved += !settled(spent, "manganese_hydroxide", 7 * k, 298.169, before).solved;
	}
	CHECK(unsolved == 0);
	// a sum brought to divide by its species' rounding: never by a quantum of one neither the cell nor the answer holds
	// (the temperature sets what the rounding meets: main's solver made it in one cell in nine of these 0.2 K)
	const auto permanganate = static_cast<size_t>(table.find("permanganate_ion").index);
	int made = 0, fell = 0;
	for (int64_t k = 0; k < 400; ++k) {
		CellState before;
		const Settling s = settled(led, "", 0, 298.0 + 0.0005 * static_cast<double>(k), before);
		REQUIRE_MESSAGE(s.solved, s.why);
		made += s.after.amount[permanganate] != 0;
		fell += s.gained < -(1e-9 + 8e-16 * std::fabs(s.entropy)); // (T1's own allowance)
	}
	CHECK(made == 0);
	CHECK(fell == 0);
}

namespace {
// (Stage 1600) a sealed two litres of sodium iodide and bromide with iodine in it, as the 75th joint solve of the
// solution, equilibrium and iodide tests had it (its temperature taken as 20 C); the iodine's second liquid and the
// bromine's amounts as given
std::optional<World> iodide_flask(CellId &flask, int64_t iodine_l, int64_t bromine) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	flask = b.add_rigid_cell("flask", 2e-3);
	const auto put = [&](const char *id, int64_t q) { b.set_amount(flask, table.find(id), Amount{ q }); };
	put("water", 55508013481004);
	put("steam", 1284143535);
	put("hydrogen_ion", 185739);
	put("hydroxide_ion", 77898);
	put("sodium_ion", 100000000000);
	put("iodide_ion", 70190862532);
	put("iodine_aq", 188205616);
	put("triiodide_ion", 9809393598);
	put("iodine_vapour", 2272719);
	put("iodine_l", iodine_l);
	put("bromine_vapour", bromine);
	put("bromine_aq", bromine);
	put("bromide_ion", 19999825699);
	put("tribromide_ion", 23117);
	put("hypobromite_ion", 2895);
	put("hypobromous_acid", 102051);
	b.set_temperature(flask, 293.15);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	return world;
}
int64_t amount_of(const Simulation &sim, CellId cell, const char *id) {
	return static_cast<int64_t>(sim.world().snapshot_cell(cell).amount[static_cast<size_t>(builtin_species().find(id).index)]);
}
} // namespace

TEST_CASE("equilibrium: a sealed two litres of sodium iodide and bromide with a trace of iodine, whose iodine has a second liquid of two quanta, is joined by solves that settle (Stage 1600)") {
	// Stage 1600: the joint solve's matrix summed Aqueous and Gas species only, so a solute with a share in a liquid of
	// its own (iodine_l) had no slope of its own there: the matrix held a thirteenth of it (in the funnel's flask, where the liquid is
	// a thirteenth of the aqueous; in this cell, whose liquid holds two quanta, far less), so the step was far too long, the Newton overshot, and 22,636 of triiodide's 23,008 solves ran their 32 iterations and settled
	// nothing. This cell: 0 of 45 settled before the mend
	CellId flask;
	std::optional<World> world = iodide_flask(flask, 2, 1);
	Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	const auto iodine_atoms = [&]() {
		return 2 * (amount_of(sim, flask, "iodine_aq") + amount_of(sim, flask, "iodine_l") + amount_of(sim, flask, "iodine_vapour")) + amount_of(sim, flask, "iodide_ion") + 3 * amount_of(sim, flask, "triiodide_ion");
	};
	const int64_t atoms_before = iodine_atoms();
	sim.equilibrate();
	INFO("joint solves tried ", sim.joint_tried(), ", settled and moved ", sim.joint_settled());
	REQUIRE(sim.joint_tried() > 0);
	CHECK(2 * sim.joint_settled() >= sim.joint_tried());
	// the end state: the iodine's atoms as they were; the cell settled to the answer the mended matrix reaches (the
	// amounts in quanta, to a millionth)
	CHECK(iodine_atoms() == atoms_before);
	for (const auto &[id, expected] : std::initializer_list<std::pair<const char *, int64_t>>{ { "iodine_aq", 164699144 }, { "iodine_l", 2 }, { "iodine_vapour", 1517375 }, { "iodide_ion", 70166216527 }, { "triiodide_ion", 9833783477 } }) {
		const int64_t got = amount_of(sim, flask, id);
		INFO(id, ": ", got, " against ", expected);
		CHECK(std::llabs(got - expected) <= 2 + expected / 1000000);
	}
}

TEST_CASE("equilibrium: the joint solve's matrix is the affinities' slope, as central differences read it, in a flask whose iodine has a second liquid (Stage 1600)") {
	// the stage's evidence: each slope of the first matrix of one joint solve, beside a central difference of the same
	// reactions' affinities (Simulation::probe_joint: Richardson's of two steps, a thousandth of the scarcest species,
	// whose own error is 0.8 (h / n)^4, JointProbe::bound). EVERY entry whose affinities are defined at the steps is
	// held, the near-zero ones too: |slope - difference| <= abs + (3 % + the step's bound) |difference|, the 3 % set
	// before the numbers (the matrix leaves out an ionic strength's slope and the mixture's excess one); abs, a
	// millionth of the entry's two diagonals' geometric mean, is what a rounding of the affinities reads as; the iodine's own
	// diagonal, iodine_aq to iodine_l (it was 13 times short), within 3 % as well. And the same held to a matrix with one
	// coupling taken out, which must fail
	CellId flask;
	std::optional<World> world = iodide_flask(flask, 5000000000, 1000000);
	Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	sim.probe_joint(true);
	sim.equilibrate();
	REQUIRE(!sim.joint_probes().empty());
	const auto liquid_of = [](const Simulation::JointProbe &candidate) {
		for (size_t i = 0; i < candidate.reaction.size(); ++i) {
			if (candidate.reaction[i].find("iodine_l") != std::string::npos && candidate.reaction[i].find("iodine_aq") != std::string::npos) {
				return i;
			}
		}
		return candidate.reaction.size();
	};
	// the solve with the most differences to read, the iodine's diagonal among them (a scarce species of a few quanta takes the rest)
	const auto readable = [&](const Simulation::JointProbe &candidate) {
		const size_t m = candidate.reaction.size(), row = liquid_of(candidate);
		size_t count = 0;
		for (size_t q = 0; q < m * m; ++q) {
			count += candidate.defined[q] ? 1 : 0;
		}
		return row < m && candidate.defined[row * m + row] ? count : 0;
	};
	const Simulation::JointProbe *probe = &sim.joint_probes().front();
	for (const Simulation::JointProbe &candidate : sim.joint_probes()) {
		probe = readable(candidate) > readable(*probe) ? &candidate : probe;
	}
	REQUIRE(readable(*probe) > 0);
	const size_t n = probe->reaction.size();
	const size_t liquid_row = liquid_of(*probe);
	struct Held {
		size_t compared = 0, failed = 0;
		double worst = 0.0; // the largest |slope - difference| in units of its limit
	};
	const auto hold = [&](const std::vector<double> &slope, bool say) {
		Held held;
		for (size_t i = 0; i < n; ++i) {
			for (size_t j = 0; j < n; ++j) {
				if (!probe->defined[i * n + j]) {
					continue;
				}
				const double m = slope[i * n + j], d = probe->central[i * n + j];
				const double abs_tol = 1e-6 * std::sqrt(std::fabs(probe->slope[i * n + i] * probe->slope[j * n + j]));
				const double limit = abs_tol + (0.03 + probe->bound[j]) * std::fabs(d);
				++held.compared;
				held.worst = std::max(held.worst, std::fabs(m - d) / limit);
				if (std::fabs(m - d) > limit) {
					++held.failed;
					if (say) {
						FAIL_CHECK("[", probe->reaction[i], "] | [", probe->reaction[j], "]: slope ", m, ", difference ", d, ", limit ", limit);
					}
				}
			}
		}
		return held;
	};
	const Held real = hold(probe->slope, true);
	INFO("n ", n, ", compared ", real.compared, ", the worst ", real.worst, " of its limit");
	CHECK(real.compared >= 20);
	CHECK(real.failed == 0);
	// the iodine's diagonal on its own, within the 3 % and the step's own bound
	const double m = probe->slope[liquid_row * n + liquid_row], d = probe->central[liquid_row * n + liquid_row];
	INFO("the iodine's diagonal: slope ", m, ", difference ", d, ", bound ", probe->bound[liquid_row]);
	CHECK(std::fabs(d / m - 1.0) <= 0.03 + probe->bound[liquid_row]);
	// a self-check: with one off-diagonal coupling zeroed in the matrix (the iodine's with the triiodide's, a coupling the
	// mend does not touch), the same hold fails
	std::vector<double> broken = probe->slope;
	size_t zeroed = 0;
	for (size_t j = 0; j < n && !zeroed; ++j) {
		if (j != liquid_row && probe->defined[liquid_row * n + j] && std::fabs(probe->central[liquid_row * n + j]) > 1e-6 * std::sqrt(std::fabs(probe->slope[liquid_row * n + liquid_row] * probe->slope[j * n + j]))) {
			broken[liquid_row * n + j] = 0.0;
			zeroed = j + 1;
		}
	}
	REQUIRE(zeroed > 0);
	CHECK(hold(broken, false).failed >= 1);
}
