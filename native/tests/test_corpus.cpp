// The settlings' corpus (Stage 149, GAME_SPEC §3, Speed across the board; docs/TDD_149_CORPUS.md): real cells as the
// step's settling met them and left them, kept from the experiments' plays (`chem_tool pace --corpus`,
// tools/corpus.py), each made again alone and held to what was left, to the quantum. What the equilibrium solver to
// come (docs/roadmap/REDESIGN.md, T-CORE-5) is held to.
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace chem;
using json = nlohmann::json;

namespace {

// the corpus checked in: a JSON line a settling
std::vector<json> corpus() {
	std::vector<json> out;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/native/tests/data/corpus/settled.jsonl");
	for (std::string line; std::getline(in, line);) {
		if (!line.empty()) {
			out.push_back(json::parse(line));
		}
	}
	return out;
}

int64_t whole(const json &text) {
	return std::stoll(text.get<std::string>());
}

// A line's cell made again, alone, as it stood: the cell by itself where it is elastic or sealed; a rigid cell that
// was open beside an empty elastic one, a gas edge between them (the world keeps `sealed` from its edges, V3); a
// layer under an empty top, the top sealed where the layer was pressed (the world keeps `pressed` so), else open. Its
// amounts, its energy as quanta (Builder::set_energy, as a save's loader sets it) and its particles as the line has
// them. A reservoir beside them makes the world one with temperatures.
struct Made {
	std::optional<World> world;
	CellId cell;
	std::string why;
};

Made make(const json &line) {
	const SpeciesTable &table = builtin_species();
	const json &m = line.at("meta");
	const bool rigid = m.at("rigid").get<bool>(), sealed = m.at("sealed").get<bool>(), layer = m.at("layer").get<bool>(), pressed = m.at("pressed").get<bool>();
	const double volume = m.at("volume").get<double>(), room = m.at("room").get<double>(), over = m.at("over").get<double>(), cushion = m.at("cushion").get<double>();
	const double head = m.value("head", 0.0); // (Stage 428) a layer's head, as it was weighed in its column
	Made out;
	World::Builder b(table);
	b.set_room_pressure(room);
	b.add_reservoir("bath", T0);
	if (layer) {
		const CellId top = b.add_rigid_cell("top", 1.0e-3);
		out.cell = b.add_layer_cell("cell");
		b.add_column_edge(out.cell, top);
		b.set_column(top, 1.0e-2);
		if (pressed) {
			b.set_layer_pressure(out.cell, over, volume, cushion);
		} else {
			b.add_edge(top, b.add_cell("room"), PHASES_GAS);
		}
		if (head != 0.0) {
			b.set_head(out.cell, head); // (settle_cell keeps a cell's head as it stands: the line's)
		}
	} else if (rigid) {
		out.cell = b.add_rigid_cell("cell", volume);
		if (m.at("tube").get<bool>()) {
			b.set_slug(out.cell); // (a tube's: its span as it was, a pressed slug's less than it takes unpressed)
		}
		if (!sealed) {
			const CellId beside = b.add_cell("room");
			b.add_edge(out.cell, beside, PHASES_GAS);
			b.set_spill(beside).set_saved(); // (mid-step it may hold more than fits: its overflow comes after its settling)
		}
	} else {
		out.cell = b.add_cell("cell");
	}
	for (const auto &[id, quanta] : line.at("before").items()) {
		const SpeciesId s = table.find(id);
		if (!table.has(s) || table.species(s).retired) {
			out.why = "no species \"" + id + "\" to hold";
			return out;
		}
		b.set_amount(out.cell, s, Amount{ whole(quanta) });
	}
	for (const auto &[id, count] : line.at("particles_before").items()) {
		b.set_particles(out.cell, table.find(id), count.get<int64_t>());
	}
	b.set_energy(out.cell, Energy{ whole(line.at("energy")) });
	out.world = b.build(&out.why);
	if (out.world) {
		// the world's own record of the cell is the line's: what its settling reads of it
		const CellMeta &made = out.world->meta(out.cell);
		if (made.rigid != rigid || made.sealed != sealed || made.layer != layer || made.pressed != pressed || made.volume != volume || made.room != room || made.over != over ||
				made.cushion != cushion || made.head != head) {
			out.why = "the cell made again does not stand as the line's";
			out.world.reset();
		}
	}
	return out;
}

// what of a state is not the line's `amounts` and `particles` (and `energy`): "" where it is the same, to the quantum
std::string differs(const CellState &state, const json &line, const char *amounts, const char *particles, const char *energy) {
	const SpeciesTable &table = builtin_species();
	for (size_t k = 0; k < state.amount.size(); ++k) {
		const std::string id(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
		const int64_t want = line.at(amounts).contains(id) ? whole(line.at(amounts).at(id)) : 0;
		if (state.amount[k] != want) {
			return id + ": " + std::to_string(state.amount[k]) + ", the line's " + std::to_string(want);
		}
		const int64_t grains = line.at(particles).contains(id) ? line.at(particles).at(id).get<int64_t>() : 0;
		if (state.particles[k] != grains) {
			return id + "'s particles: " + std::to_string(state.particles[k]) + ", the line's " + std::to_string(grains);
		}
	}
	const int64_t want = whole(line.at(energy));
	if (state.energy != want) {
		return "energy: " + std::to_string(state.energy) + ", the line's " + std::to_string(want);
	}
	return "";
}

// A line's settling made again: its cell alone, settled (Simulation::settle_cell), held to the state the line says
// was left, and to its rounds and whether the joint solve took part (as the observer tells them). "" where it is
// the line's exactly.
std::string settles(const json &line) {
	Made made = make(line);
	if (!made.world) {
		return "not built: " + made.why;
	}
	if (const std::string was = differs(made.world->snapshot_cell(made.cell), line, "before", "particles_before", "energy"); !was.empty()) {
		return "as built, " + was;
	}
	Simulation sim(std::move(*made.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	sim.set_solving(false); // (Stage 160: the corpus is the step's own settling's, kept as the solve's oracle)
	int told = 0, rounds = 0;
	bool joint = false;
	std::string met;
	sim.set_settle_observer([&](const Settled &s) {
		++told;
		rounds = s.rounds;
		joint = s.joint;
		met = s.cell == made.cell ? differs(*s.before, line, "before", "particles_before", "energy") : "another cell";
	});
	if (!sim.settle_cell(made.cell)) {
		return "it did not move";
	}
	if (const std::string left = differs(sim.world().snapshot_cell(made.cell), line, "after", "particles_after", line.contains("energy_after") ? "energy_after" : "energy"); !left.empty()) {
		return left;
	}
	if (told != 1 || !met.empty()) {
		return "the observer was told " + std::to_string(told) + " times" + (met.empty() ? "" : ", of " + met);
	}
	if (rounds != line.at("rounds").get<int>() || joint != line.at("joint").get<bool>()) {
		return "in " + std::to_string(rounds) + " rounds" + (joint ? ", the joint solve in them" : "") + ": the line's " + std::to_string(line.at("rounds").get<int>());
	}
	return "";
}

// (scratch) the line's settling made again: its outcome as JSON
std::string remade(const json &line) {
	Made made = make(line);
	if (!made.world) {
		return "";
	}
	Simulation sim(std::move(*made.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(false);
	sim.set_solving(false);
	int rounds = 0;
	bool joint = false;
	sim.set_settle_observer([&](const Settled &s) {
		rounds = s.rounds;
		joint = s.joint;
	});
	if (!sim.settle_cell(made.cell)) {
		return "";
	}
	const SpeciesTable &table = builtin_species();
	const CellState &st = sim.world().snapshot_cell(made.cell);
	json out;
	json am = json::object(), pa = json::object();
	for (size_t k = 0; k < st.amount.size(); ++k) {
		const std::string id(table.species(SpeciesId{ static_cast<int32_t>(k) }).id);
		if (st.amount[k] != 0) {
			am[id] = std::to_string(st.amount[k]);
		}
		if (k < st.particles.size() && st.particles[k] != 0) {
			pa[id] = st.particles[k];
		}
	}
	out["after"] = am;
	out["particles_after"] = pa;
	out["energy_after"] = std::to_string(st.energy);
	out["rounds"] = rounds;
	out["joint"] = joint;
	return out.dump();
}

} // namespace

TEST_CASE("corpus: every settling kept from the experiments, its cell made again alone, settles to the state that was left, to the quantum (Stage 149)") {
	const std::vector<json> lines = corpus();
	REQUIRE(lines.size() >= 100);
	std::map<std::string, int> standings;
	int wrong = 0, joint = 0;
	for (size_t k = 0; k < lines.size(); ++k) {
		const json &line = lines[k];
		++standings[line.at("standing").get<std::string>()];
		joint += line.at("joint").get<bool>() ? 1 : 0;
		const std::string why = settles(line);
		if (!why.empty()) {
			std::fprintf(stderr, "CORPUS_REMADE %zu %s\n", k, remade(line).c_str());
		}
		if (!why.empty() && ++wrong <= 10) {
			FAIL_CHECK("line " << k + 1 << " (" << line.at("experiment").get<std::string>() << ", " << line.at("at").get<std::string>() << ", " << line.at("standing").get<std::string>()
							   << "): " << why);
		}
	}
	CHECK(wrong == 0);
	// every standing is among them, and settlings the joint solve took part in
	CHECK(standings["open"] > 0);
	CHECK(standings["sealed"] > 0);
	CHECK(standings["pressed"] > 0);
	CHECK(joint > 0);
}

TEST_CASE("corpus: the comparison fires: a line with one amount a quantum off, a grain off, its energy a quantum off, or its rounds, is not what its cell settles to (Stage 149)") {
	const std::vector<json> lines = corpus();
	REQUIRE(!lines.empty());
	// a line with a solid's grains in what was left, and any line
	const json *grained = nullptr;
	for (const json &line : lines) {
		if (grained == nullptr && !line.at("particles_after").empty()) {
			grained = &line;
		}
	}
	REQUIRE(grained != nullptr);
	for (const json *line : { &lines.front(), grained }) {
		REQUIRE(settles(*line).empty());
		REQUIRE(!line->at("after").empty());
		json off = *line;
		const std::string id = off.at("after").begin().key();
		off["after"][id] = std::to_string(whole(off.at("after").at(id)) + 1);
		CHECK(!settles(off).empty());
		off = *line;
		off["energy_after"] = std::to_string(whole(off.at("energy")) + 1);
		CHECK(!settles(off).empty());
		off = *line;
		off["rounds"] = off.at("rounds").get<int>() + 1;
		CHECK(!settles(off).empty());
		off = *line;
		off["before"][id] = std::to_string(whole(off.at("before").value(id, std::string("0"))) + 1); // (another cell: charged, or settling elsewhere)
		CHECK(!settles(off).empty());
	}
	json off = *grained;
	const std::string solid = off.at("particles_after").begin().key();
	off["particles_after"][solid] = off.at("particles_after").at(solid).get<int64_t>() + 1;
	CHECK(!settles(off).empty());
}

TEST_CASE("corpus: an observer of the settlings and a clock on the step's parts change nothing of a step, and the clock's time is all given to the parts (Stage 149)") {
	const std::vector<json> lines = corpus();
	REQUIRE(!lines.empty());
	static int ticks = 0; // a clock that counts its readings
	int checked = 0;
	for (size_t k = 0; k < lines.size() && checked < 12; k += lines.size() / 12 + 1, ++checked) {
		Made plain = make(lines[k]), watched = make(lines[k]);
		REQUIRE(plain.world);
		REQUIRE(watched.world);
		Simulation a(std::move(*plain.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		Simulation b(std::move(*watched.world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		a.set_checking(false);
		b.set_checking(false);
		int told = 0;
		b.set_settle_observer([&](const Settled &) { ++told; });
		ticks = 0;
		b.set_cost_clock([] { return static_cast<double>(++ticks); });
		for (const double c : a.costs()) {
			CHECK(c == 0.0);
		}
		for (int step = 0; step < 3; ++step) {
			a.advance();
			b.step();
			for (int c = 0; c < a.world().cell_count(); ++c) {
				CHECK(a.world().snapshot_cell(CellId{ c }) == b.world().snapshot_cell(CellId{ c }));
			}
		}
		CHECK(told >= 1); // (the first step's settling, at the least)
		// every reading but each step's first closes a lap: the laps' sum is the readings less the steps
		double sum = 0.0;
		for (const double c : b.costs()) {
			sum += c;
		}
		CHECK(sum == static_cast<double>(ticks - 3));
		CHECK(b.costs()[static_cast<size_t>(Cost::Equilibria)] > 0.0);
		for (const double c : a.costs()) {
			CHECK(c == 0.0); // (no clock: nothing measured)
		}
		b.clear_costs();
		for (const double c : b.costs()) {
			CHECK(c == 0.0);
		}
	}
	CHECK(std::string(cost_name(Cost::Begin)) == "begin");
	CHECK(std::string(cost_name(Cost::Equilibria)) == "equilibria");
	CHECK(std::string(cost_name(Cost::Close)) == "close");
	for (size_t k = 0; k < COSTS; ++k) {
		CHECK(std::string(cost_name(static_cast<Cost>(k))) != "");
	}
}
