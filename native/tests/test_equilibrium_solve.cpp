// The solve by the activities' own slopes (Stage 1589, GAME_SPEC §8; docs/TDD_1589_THE_SOLVER_ALONE.md): held to the corpus of
// cells the step met, beside the solve the step asks today
#include "chem/equilibrium.hpp"
#include "chem/invariants.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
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

struct Line {
	int number = 0;
	std::string where, standing;
	CellState before, after;
	CellMeta meta;
};
std::vector<Line> corpus(const std::string &standing) {
	using json = nlohmann::json;
	const SpeciesTable &table = builtin_species();
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/corpus/settled.jsonl");
	REQUIRE(static_cast<bool>(in));
	std::vector<Line> out;
	int number = 0;
	for (std::string text; std::getline(in, text);) {
		if (text.empty()) {
			continue;
		}
		const json line = json::parse(text);
		++number;
		if (line.at("standing") != standing) {
			continue;
		}
		Line of;
		of.number = number;
		of.where = line.at("experiment").get<std::string>() + " " + line.at("at").dump();
		of.standing = standing;
		const auto cell = [&](const char *key) {
			CellState s;
			s.amount.assign(static_cast<size_t>(table.species_count()), 0);
			for (const auto &[id, quanta] : line.at(key).items()) {
				s.amount[static_cast<size_t>(table.find(id).index)] = std::stoll(quanta.get<std::string>());
			}
			s.energy = std::stoll(line.at("energy").get<std::string>());
			return s;
		};
		of.before = cell("before");
		of.after = cell("after");
		const json &m = line.at("meta");
		of.meta.sealed = m.at("sealed").get<bool>();
		of.meta.pressed = m.at("pressed").get<bool>();
		of.meta.layer = m.at("layer").get<bool>();
		of.meta.rigid = m.at("rigid").get<bool>();
		of.meta.volume = m.at("volume").get<double>();
		of.meta.over = m.at("over").get<double>();
		of.meta.cushion = m.at("cushion").get<double>();
		of.meta.room = m.at("room").get<double>();
		of.meta.head = m.value("head", 0.0);
		out.push_back(std::move(of));
	}
	return out;
}

// the entropy of a solve's amounts made whole over the settling's, J/K, by the step's own measure
double gained(const Line &line, const std::vector<double> &quanta) {
	const SpeciesTable &table = builtin_species();
	CellState solved = line.before;
	for (size_t k = 0; k < quanta.size(); ++k) {
		solved.amount[k] = std::llround(quanta[k]);
	}
	const Thermal a = thermal_state(table, line.after, &line.meta), b = thermal_state(table, solved, &line.meta);
	return a.defined && b.defined ? entropy(table, solved, b.temperature, &line.meta) - entropy(table, line.after, a.temperature, &line.meta) : -1.0;
}

// the step's own check that no fast reaction can go (invariant P1), asked of an answer as a cell alone
Violations at_rest(const CellState &cell, const CellMeta &meta, const std::vector<Reaction> &fast, const ReactionsBySpecies &by) {
	StepTrace trace;
	trace.thermal = true;
	trace.after.cells = { cell };
	trace.meta = { meta };
	return check_P1(builtin_species(), trace, fast, &by);
}

double liquid_quanta(const CellState &cell) {
	double sum = 0.0;
	cell.amount.each([&](size_t s, int64_t n) { sum += builtin_species().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid ? static_cast<double>(n) : 0.0; });
	return sum;
}

int percentile(std::vector<int> &rounds, double p) {
	std::sort(rounds.begin(), rounds.end());
	return rounds.empty() ? 0 : rounds[std::min(rounds.size() - 1, static_cast<size_t>(p * static_cast<double>(rounds.size())))];
}

} // namespace

TEST_CASE("solve: every open cell of the corpus has an answer, of no less entropy than the settling's, a film in as few rounds as a beaker (Stage 1589)") {
	const SpeciesTable &table = builtin_species();
	EquilibriumSolver solver(fast_reactions());
	std::map<std::string, std::vector<int>> rounds, today;
	std::map<std::string, int> whys;
	std::string unsolved, low;
	int lines = 0, none = 0, lower = 0;
	double lowest = 0.0, affinity = 0.0, imbalance = 0.0;
	for (const Line &line : corpus("open")) {
		if (const char *only = std::getenv("CHEM_EQ_ONLY"); only != nullptr && std::atoi(only) != line.number) {
			continue; // (one line, for a look: CHEM_EQ_TRACE=1 beside it)
		}
		++lines;
		const double p = line.meta.room + line.meta.head, liquid = liquid_quanta(line.before);
		const std::string kind = liquid <= 0.0 ? "dry" : liquid < 1e9 ? "film" : "beaker";
		const Equilibrium was = solver.open(table, line.before, p, nullptr, line.meta.head), is = solver.solve(table, line.before, &line.meta);
		today[kind].push_back(was.rounds);
		rounds[kind].push_back(is.rounds);
		if (std::getenv("CHEM_EQ_ROUNDS") != nullptr && is.rounds > 13) { // (a look at the slow ones)
			MESSAGE("slow: " << line.number << " " << kind << " " << line.where << ": " << is.rounds << " rounds, today " << was.rounds);
		}
		if (!is.converged) {
			++none;
			++whys[is.why];
			unsolved += none <= 40 ? "  line " + std::to_string(line.number) + " " + kind + " " + line.where + ": " + is.why + (was.converged ? " (today " + std::to_string(was.rounds) + ")" : " (nor today)") + "\n" : "";
			continue;
		}
		affinity = std::fmax(affinity, is.affinity);
		imbalance = std::fmax(imbalance, is.imbalance);
		const double by = gained(line, is.quanta);
		if (by < -2e-8 && !is.bounded) {
			++lower;
			char row[200];
			std::snprintf(row, sizeof row, "  line %d %s: %.3e J/K, %d rounds\n", line.number, line.where.c_str(), by, is.rounds);
			low += lower <= 20 ? row : "";
		}
		lowest = is.bounded ? lowest : std::fmin(lowest, by);
	}
	for (auto &[kind, r] : rounds) {
		double sum = 0.0, then = 0.0;
		for (size_t k = 0; k < r.size(); ++k) {
			sum += r[k];
			then += today[kind][k];
		}
		const auto n = static_cast<double>(r.size());
		MESSAGE(kind << ": " << r.size() << " cells, " << sum / n << " rounds each (p90 " << percentile(r, 0.9) << ", most " << r.back() << "); today " << then / n << " (p90 " << percentile(today[kind], 0.9)
					 << ", most " << today[kind].back() << ")");
	}
	for (const auto &[why, n] : whys) {
		MESSAGE(n << " of them: " << why);
	}
	MESSAGE(lines << " cells, " << none << " with no answer:\n" << unsolved);
	MESSAGE("of less entropy: " << lower << ", at most by " << lowest << " J/K; affinity left " << affinity << " RT, imbalance " << imbalance << "\n" << low);
	CHECK(lines > 1000);
	CHECK(none == 0);
	CHECK(lower == 0);
	CHECK(percentile(rounds["film"], 0.9) <= 13);
}

TEST_CASE("solve: every sealed and pressed cell of the corpus has an answer, of no less entropy than the settling's (Stage 1589)") {
	const SpeciesTable &table = builtin_species();
	EquilibriumSolver solver(fast_reactions());
	for (const char *standing : { "sealed", "pressed" }) {
		std::vector<int> rounds;
		std::string unsolved, low;
		int none = 0, lower = 0;
		double lowest = 0.0, highest = 0.0, affinity = 0.0, imbalance = 0.0, sum = 0.0;
		for (const Line &line : corpus(standing)) {
			if (const char *only = std::getenv("CHEM_EQ_ONLY"); only != nullptr && std::atoi(only) != line.number) {
				continue;
			}
			const Equilibrium is = solver.solve(table, line.before, &line.meta);
			rounds.push_back(is.rounds);
			sum += is.rounds;
			if (!is.converged) {
				++none;
				unsolved += "  line " + std::to_string(line.number) + " " + line.where + ": " + is.why + "\n";
				continue;
			}
			affinity = is.bounded ? affinity : std::fmax(affinity, is.affinity);
			imbalance = std::fmax(imbalance, is.imbalance);
			const double by = gained(line, is.quanta);
			highest = std::fmax(highest, by);
			lowest = std::fmin(lowest, by);
			if (by < -2e-8) {
				++lower;
				char row[200];
				std::snprintf(row, sizeof row, "  line %d %s: %.3e J/K, %d rounds, at %.0f Pa\n", line.number, line.where.c_str(), by, is.rounds, is.pressure);
				low += row;
			}
		}
		const int p90 = percentile(rounds, 0.9);
		MESSAGE(std::string(standing) << ": " << rounds.size() << " cells, " << sum / static_cast<double>(rounds.size()) << " rounds each (p90 " << p90 << ", most " << (rounds.empty() ? 0 : rounds.back()) << "); " << none
						 << " with no answer\n" << unsolved);
		MESSAGE(std::string(standing) << ": of less entropy " << lower << ", from " << lowest << " to " << highest << " J/K; affinity left " << affinity << " RT, imbalance " << imbalance << "\n" << low);
		CHECK(rounds.size() >= 25);
		CHECK(none == 0);
		CHECK(lower == 0);
	}
}

TEST_CASE("solve: at each answer no fast reaction can go, by the step's own invariant; an answer with its solids left out is caught (P1, Stage 1589)") {
	const SpeciesTable &table = builtin_species();
	const std::vector<Reaction> fast = fast_reactions();
	const ReactionsBySpecies by = equilibria_by_species(table, fast);
	EquilibriumSolver solver(fast);
	std::vector<Reaction> without; // the same, no solid in any
	for (const Reaction &r : fast) {
		if (std::none_of(r.terms().begin(), r.terms().end(), [&](const Term &t) { return table.species(t.species).phase == Phase::Solid; })) {
			without.push_back(r);
		}
	}
	EquilibriumSolver blind(without);
	int lines = 0, moving = 0, missing = 0, caught = 0, by_rest = 0, unmade = 0;
	std::string which, whys, uncaught;
	for (const char *standing : { "open", "sealed", "pressed" }) {
		for (const Line &line : corpus(standing)) {
			if (const char *only = std::getenv("CHEM_EQ_ONLY"); only != nullptr && std::atoi(only) != line.number) {
				continue;
			}
			// (whole amounts as the step's settling makes them: a trace's rounding first, the mixtures' own solved again to it)
			const Settling is = solver.settle_by_slopes(table, line.before, &line.meta);
			++lines;
			if (!is.solved) {
				++unmade;
				whys += "  line " + std::to_string(line.number) + " " + line.where + ": " + is.why + "\n";
				continue;
			}
			const Violations moves = at_rest(is.after, line.meta, fast, by);
			moving += moves.empty() ? 0 : 1;
			which += moves.empty() || moving > 20 ? "" : "  line " + std::to_string(line.number) + " " + line.where + ": " + moves.front() + "\n";
			const Settling short_of = blind.settle_by_slopes(table, line.before, &line.meta);
			double left_out = 0.0; // quanta of solid the answer has and this one can not
			for (size_t k = 0; k < static_cast<size_t>(table.species_count()); ++k) {
				left_out += table.species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Solid ? std::fmax(static_cast<double>(is.after.amount[k] - short_of.after.amount[k]), 0.0) : 0.0;
			}
			if (short_of.solved && left_out > 1e4) {
				// (by P1, or by the entropy the tests above hold an answer to: P1 is blind where a reaction's own ion is less than a
				// quantum, as the free copper of a film of its ammines is)
				++missing;
				const bool moves_on = !at_rest(short_of.after, line.meta, fast, by).empty();
				by_rest += moves_on ? 1 : 0;
				const bool seen = moves_on || short_of.gained < is.gained - 2e-8;
				caught += seen ? 1 : 0;
				uncaught += seen ? "" : "  line " + std::to_string(line.number) + " " + line.where + ": " + std::to_string(left_out) + " quanta, " + std::to_string((short_of.gained - is.gained) * 1e9) + " nJ/K\n";
			}
		}
	}
	MESSAGE(lines << " answers, " << moving << " where a reaction could go; " << missing << " with their solids left out, " << caught << " of them caught (" << by_rest << " by P1)\n" << which << uncaught << unmade << " with no whole amounts:\n" << whys);
	CHECK(lines > 1000);
	CHECK(moving == 0);
	CHECK(unmade == 0);
	CHECK(missing > 0);
	CHECK(caught == missing);
	CHECK(by_rest > 0);
}

TEST_CASE("solve: a cell a thousand and a million times as large has an answer as many times as large, its phases the same (Stage 1589)") {
	const SpeciesTable &table = builtin_species();
	EquilibriumSolver solver(fast_reactions());
	int lines = 0, off = 0;
	double most = 0.0;
	std::string which;
	for (const char *standing : { "open", "sealed" }) {
		for (const Line &line : corpus(standing)) {
			if (const char *only = std::getenv("CHEM_EQ_ONLY"); only != nullptr && std::atoi(only) != line.number) {
				continue;
			}
			std::vector<Equilibrium> of;
			for (const int64_t times : { int64_t{ 1 }, int64_t{ 1000 }, int64_t{ 1000000 } }) {
				CellState cell = line.before; // a millionth of it in whole quanta, so many times
				line.before.amount.each([&](size_t s, int64_t n) { cell.amount[s] = (n + 500000) / 1000000 * times; });
				cell.energy = (line.before.energy - 500000) / 1000000 * times;
				CellMeta meta = line.meta;
				meta.volume *= 1e-6 * static_cast<double>(times);
				of.push_back(solver.solve(table, cell, &meta));
			}
			if (!of[0].converged && !of[1].converged && !of[2].converged) {
				continue; // (what is left of it in a millionth is no cell)
			}
			++lines;
			double apart = of[0].converged && of[1].converged && of[2].converged ? 0.0 : 1e300;
			for (size_t s = 0; s < of[0].quanta.size() && apart < 1e300; ++s) {
				apart = std::fmax(apart, std::fmax(std::fabs(of[1].quanta[s] / 1e3 - of[0].quanta[s]), std::fabs(of[2].quanta[s] / 1e6 - of[0].quanta[s])));
			}
			most = std::fmax(most, apart);
			if (apart > 0.1) {
				++off;
				char row[260];
				std::snprintf(row, sizeof row, "  line %d %s: %.3g quanta apart (%s; %s; %s)\n", line.number, line.where.c_str(), apart, of[0].why.c_str(), of[1].why.c_str(), of[2].why.c_str());
				which += off <= 20 ? row : "";
			}
		}
	}
	MESSAGE(lines << " cells, " << off << " that do not scale, by " << most << " quanta at most\n" << which);
	CHECK(lines > 1000);
	CHECK(off == 0);
}
