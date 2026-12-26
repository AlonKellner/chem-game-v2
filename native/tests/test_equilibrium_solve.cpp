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

namespace {

const Reaction &reaction_of(const std::string &id) {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == id) {
			return r;
		}
	}
	FAIL("no reaction " << id);
	return builtin_reactions()[0];
}

// air over a solid at 25 C and one atmosphere: a mole of nitrogen, steam at `humidity` of what pure water gives (the rows' own)
CellState air_over(const char *solid, double mol, double humidity) {
	const SpeciesTable &table = builtin_species();
	const SpeciesDef &l = table.species(table.find("water")), &v = table.species(table.find("steam"));
	const double t = 298.15, pure = std::exp(((l.hf - v.hf) - t * (l.s0 - v.s0)) / (GAS_CONSTANT * t)); // (bar: both rows are given at 25 C)
	const double share = humidity * pure / 1.01325;
	CellState s;
	s.amount.assign(static_cast<size_t>(table.species_count()), 0);
	const auto put = [&](const char *id, double n) { s.amount[static_cast<size_t>(table.find(id).index)] = std::llround(n * 1e12); };
	put("nitrogen", 1.0);
	put("steam", share / (1.0 - share));
	if (mol > 0.0) {
		put(solid, mol);
	}
	bool ok = false;
	s.energy = std::llround(enthalpy_at(table, s, t, ok) * 1e9);
	REQUIRE(ok);
	return s;
}

double quanta_of(const Equilibrium &e, const char *id) { return e.quanta[static_cast<size_t>(builtin_species().find(id).index)]; }

// a salt, its crystallization, and the humidity over its saturated solution at 25 C by Greenspan's equation for it (Table 1)
struct Damp {
	const char *solid, *reaction;
	double humidity;
	double miss = 0.0; // (nought: held to him. Else a known miss of the data's, its size; docs/TDD_1593_A_SALT_IN_DAMP_AIR.md, 5)
};
const Damp DAMP[] = {
	{ "magnesium_chloride_hexahydrate", "magnesium_chloride_hexahydrate_precipitation", 0.3279, 0.0336 },
	{ "cobalt_chloride_hexahydrate", "cobalt_chloride_hexahydrate_precipitation", 0.6492 },
	{ "potassium_iodide", "potassium_iodide_precipitation", 0.6887 },
	{ "strontium_chloride_hexahydrate", "strontium_chloride_hexahydrate_precipitation", 0.7086, 0.0255 },
	{ "sodium_nitrate", "sodium_nitrate_precipitation", 0.7425 },
	{ "sodium_chloride", "sodium_chloride_crystallization", 0.7529 },
	{ "ammonium_chloride", "ammonium_chloride_crystallization", 0.7857, 0.0401 },
	{ "potassium_chloride", "potassium_chloride_crystallization", 0.8435 },
	{ "potassium_nitrate", "potassium_nitrate_crystallization", 0.9359 },
	{ "potassium_sulfate", "potassium_sulfate_crystallization", 0.9730 },
};

EquilibriumSolver damp_solver(const Damp &salt) {
	std::vector<Reaction> fast = fast_reactions();
	fast.push_back(reaction_of(salt.reaction));
	return EquilibriumSolver(std::move(fast));
}

// the humidity over the model's own saturated solution of a salt at 25 C, begun as water over plenty of it, and its molality
double saturated_humidity(const Damp &salt, double &molality) {
	const SpeciesTable &table = builtin_species();
	const SpeciesDef &l = table.species(table.find("water")), &v = table.species(table.find("steam"));
	const auto crystal = static_cast<size_t>(table.find(salt.solid).index), water = static_cast<size_t>(table.find("water").index);
	EquilibriumSolver solver = damp_solver(salt);
	CellState s = air_over(salt.solid, 0.1, salt.humidity);
	s.amount[water] = 100'000'000'000; // (0.1 mol)
	bool ok = false;
	s.energy = std::llround(enthalpy_at(table, s, 298.15, ok) * 1e9);
	REQUIRE(ok);
	Equilibrium e = solver.solve(table, s);
	double slope = 50.0; // (J/K: the cell's own, made better as it goes; dissolving cools it)
	for (int i = 0; i < 20 && e.converged && std::fabs(e.temperature - 298.15) > 1e-6; ++i) {
		const double by = slope * (298.15 - e.temperature), was = e.temperature;
		s.energy += std::llround(by * 1e9);
		e = solver.solve(table, s);
		slope = std::fabs(e.temperature - was) > 1e-9 ? by / (e.temperature - was) : slope;
	}
	REQUIRE_MESSAGE(e.converged, e.why);
	REQUIRE(std::fabs(e.temperature - 298.15) < 1e-5);
	REQUIRE(e.quanta[crystal] > 0.0);
	const double t = 298.15, pure = std::exp(((l.hf - v.hf) - t * (l.s0 - v.s0)) / (GAS_CONSTANT * t));
	double gas = quanta_of(e, "nitrogen");
	for (const char *id : { "steam", "ammonia", "hydrogen_chloride" }) {
		gas += quanta_of(e, id);
	}
	molality = (0.1e12 - e.quanta[crystal]) / (quanta_of(e, "water") * 0.018015);
	return quanta_of(e, "steam") / gas * 1.01325 / pure;
}

} // namespace

TEST_CASE("solve: a dry salt takes up the air's water from its saturated solution's humidity on, as Greenspan evaluated it at 25 C (C-9, Stage 1593)") {
	// L. Greenspan, J. Res. NBS 81A, 89 (1977), Table 1. The limit, two parts in a hundred of humidity, was set before the first run:
	// his own uncertainties are up to one, and our solubilities and activities make the rest
	for (const Damp &salt : DAMP) {
		CAPTURE(salt.solid);
		EquilibriumSolver solver = damp_solver(salt);
		const auto wets = [&](double humidity) {
			const Equilibrium e = solver.solve(builtin_species(), air_over(salt.solid, 1e-5, humidity));
			CAPTURE(humidity);
			if (!e.converged) {
				MESSAGE(std::string(salt.solid) << " at " << humidity << ": " << e.why);
			}
			CHECK(e.converged);
			return quanta_of(e, "water") > 0.0;
		};
		double dry = 0.05, wet = 0.999;
		CHECK(!wets(dry));
		CHECK(wets(wet));
		for (int i = 0; i < 14; ++i) {
			const double middle = 0.5 * (dry + wet);
			(wets(middle) ? wet : dry) = middle;
		}
		// the model's own saturated solution stands at that humidity: a birth is exact, whatever its data are (limit set before the run)
		double molality = 0.0;
		const double over = saturated_humidity(salt, molality);
		CHECK(std::abs(wet - over) < 1e-3);
		MESSAGE(std::string(salt.solid) << ": wet from " << 100.0 * wet << " % on, over its own solution " << 100.0 * over << " at " << molality
										<< " mol/kg, Greenspan " << 100.0 * salt.humidity);
		if (salt.miss == 0.0) {
			CHECK(std::abs(wet - salt.humidity) < 0.02);
		} else { // known wrong (saturated_salts_too_strong): three past the limit, no worse than they are, and no longer listed once within it
			CHECK(std::abs(wet - salt.humidity) < salt.miss + 0.001);
			CHECK(std::abs(wet - salt.humidity) >= 0.02);
		}
	}
	// air alone, and one with a solid that hardly dissolves, make no dew under a hundred
	EquilibriumSolver solver(fast_reactions());
	CHECK(quanta_of(solver.solve(builtin_species(), air_over("calcium_carbonate", 0.0, 0.99)), "water") == 0.0);
	CHECK(quanta_of(solver.solve(builtin_species(), air_over("calcium_carbonate", 1e-3, 0.99)), "water") == 0.0);
	CHECK(quanta_of(solver.solve(builtin_species(), air_over("calcium_carbonate", 0.0, 1.05)), "water") > 0.0);
}

TEST_CASE("solve: a cell of damp air and salt has one answer, begun dry or begun wet (C-9, Stage 1593)") {
	const SpeciesTable &table = builtin_species();
	for (const Damp &salt : DAMP) {
		for (const double above : { 0.9, 1.01, 1.05 }) {
			for (const double mol : { 1e-5, 1e-2 }) {
				const double humidity = std::min(salt.humidity * above, 0.99);
				CAPTURE(salt.solid);
				CAPTURE(humidity);
				CAPTURE(mol);
				EquilibriumSolver solver = damp_solver(salt);
				const CellState dry = air_over(salt.solid, mol, humidity);
				CellState wet = dry; // a tenth of the steam as water, at the same energy
				const auto l = static_cast<size_t>(table.find("water").index), v = static_cast<size_t>(table.find("steam").index);
				const int64_t some = wet.amount[v] / 10;
				wet.amount[l] = some;
				wet.amount[v] = wet.amount[v] - some;
				const Equilibrium a = solver.solve(table, dry), b = solver.solve(table, wet);
				REQUIRE_MESSAGE(a.converged, a.why);
				REQUIRE_MESSAGE(b.converged, b.why);
				double most = 0.0;
				for (size_t s = 0; s < a.quanta.size(); ++s) {
					most = std::max(most, std::fabs(a.quanta[s] - b.quanta[s]));
				}
				CHECK(most < 10.0); // (quanta of 1e12 a mole)
				CHECK(std::fabs(a.temperature - b.temperature) < 1e-6);
			}
		}
	}
}

TEST_CASE("solve: puzzle 40's film of hydrochloric acid, which the settling's solve does not close alone, has an answer (Stage 1593)") {
	// (its cell as dumped 2026-12-26: the first solve of the failing step whose matter is 3.03 mmol, with Stage 1577's rule off)
	const SpeciesTable &table = builtin_species();
	CellState s;
	s.amount.assign(static_cast<size_t>(table.species_count()), 0);
	const auto put = [&](const char *id, int64_t n) { s.amount[static_cast<size_t>(table.find(id).index)] = n; };
	put("water", 2'498'200'106);
	put("hydrogen_ion", 267'739'398);
	put("chloride_ion", 267'739'398);
	put("hydrogen_chloride", 1);
	s.energy = -757'266'408'075;
	EquilibriumSolver solver(fast_reactions());
	const Equilibrium was = solver.open(table, s, 101325.0), is = solver.solve(table, s);
	MESSAGE("the settling's: " << was.converged << " " << was.why << " in " << was.rounds << "; solve: " << is.converged << " " << is.why << " in " << is.rounds << " rounds, " << is.temperature << " K, affinity "
							   << is.affinity << " RT, water " << is.quanta[static_cast<size_t>(table.find("water").index)] << " steam " << is.quanta[static_cast<size_t>(table.find("steam").index)] << " HCl(g) "
							   << is.quanta[static_cast<size_t>(table.find("hydrogen_chloride").index)] << " bounded " << is.bounded);
	CHECK(is.converged);
	CHECK(is.affinity < 1e-6);
}
