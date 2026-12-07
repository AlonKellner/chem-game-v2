// The step's parts held off (GAME_SPEC §4.7, Stage 266): a part held off in a cell, or along an edge, moves nothing
// there (K0), every ledger entry names the part that made it, and a world with none held off steps as before.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>

#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double FLASK = 250e-6; // m^3

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

struct Rig {
	CellId flask, balloon, flame, room;
	EdgeId neck, burner, loss;
	Simulation sim;
};

// malachite in a flask over a flame, its gas into a balloon (test_flows.cpp's)
Rig heated() {
	World::Builder b(builtin_species());
	const CellId flask = b.add_rigid_cell("flask", FLASK);
	const CellId balloon = b.add_cell("balloon");
	const CellId flame = b.add_reservoir("flame", 2200.0);
	const CellId room = b.add_reservoir("room", 293.15);
	const EdgeId neck = b.add_edge(flask, balloon, PHASES_GAS);
	const EdgeId burner = b.add_edge(flask, flame, PHASES_NONE, 0.2);
	const EdgeId loss = b.add_edge(flask, room, PHASES_NONE, 0.9);
	b.add_edge(balloon, room, PHASES_NONE, 0.5);
	const double n = 5.0 / 221.114;
	b.set_amount(flask, builtin::malachite, mol(n)).set_amount(flask, builtin::glass, mol(100.0 / 60.083));
	const double air = P_ATMOSPHERE * (FLASK - n * 221.114 / 3.8 * 1e-6) / (GAS_CONSTANT * 293.15);
	b.set_amount(flask, builtin::nitrogen, mol(0.79 * air)).set_amount(flask, builtin::oxygen, mol(0.21 * air));
	b.set_temperature(flask, 293.15);
	b.set_amount(balloon, builtin::latex, mol(2.0 / 68.119)).set_temperature(balloon, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Rig{ flask, balloon, flame, room, neck, burner, loss, Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end())) };
}

double kelvin(const Simulation &sim, CellId c) {
	double t = 0.0;
	REQUIRE(sim.world().temperature(c, t));
	return t;
}

// steps, K0 checked on every one and every check on a second's, what the ledger's entries were made by counted
struct Seen {
	std::vector<long long> by_part = std::vector<long long>(PROCESS_PARTS + 1, 0); // the last: none
	int64_t heat_along_burner = 0;
	int64_t transforms_in_flask = 0, settle_transforms_in_flask = 0;
};
Seen run(Simulation &sim, int steps, const Rig &rig) {
	Seen seen;
	for (int k = 0; k < steps; ++k) {
		const StepTrace trace = sim.step();
		const Violations v = k % 60 == 0 ? check_all(builtin_species(), trace, sim.equilibria()) : check_K0(builtin_species(), trace); // (K0 every step)
		REQUIRE_MESSAGE(v.empty(), "step " << k << ": " << v.front());
		for (const LedgerEntry &e : trace.ledger) {
			const size_t p = e.process == Process::None ? PROCESS_PARTS : static_cast<size_t>(e.process);
			REQUIRE(p <= PROCESS_PARTS);
			++seen.by_part[p];
			if (e.kind == LedgerEntry::Kind::Transfer && e.edge == rig.burner) {
				seen.heat_along_burner += e.energy.quanta;
				REQUIRE(e.process == Process::Heat);
			}
			if (e.kind == LedgerEntry::Kind::Transform && e.from == rig.flask) {
				++seen.transforms_in_flask;
				seen.settle_transforms_in_flask += e.process == Process::Settle ? 1 : 0;
			}
		}
	}
	return seen;
}

} // namespace

TEST_CASE("masks: every ledger entry of a step names the step's part that made it (Stage 266)") {
	Rig rig = heated();
	const Seen seen = run(rig.sim, 60 * 30, rig);
	CHECK(seen.by_part[static_cast<size_t>(Process::Heat)] > 0);
	CHECK(seen.by_part[static_cast<size_t>(Process::Settle)] > 0);
	CHECK(seen.by_part[PROCESS_PARTS] == 0); // (nothing in a step is made outside its parts)
	CHECK(seen.heat_along_burner != 0);
	CHECK(std::string(PROCESS_NAMES[static_cast<size_t>(Process::Circuit)]) == "circuit");
}

TEST_CASE("masks: heat held off along the burner's edge, or in the flame, warms the flask by none of the flame's (Stage 266)") {
	for (const bool in_cell : { false, true }) {
		Rig rig = heated();
		if (in_cell) {
			REQUIRE(rig.sim.world().set_off(rig.flame, process_bit(Process::Heat)) == Refusal::None);
		} else {
			REQUIRE(rig.sim.world().set_edge_off(rig.burner, process_bit(Process::Heat)) == Refusal::None);
		}
		const Seen seen = run(rig.sim, 60 * 30, rig);
		CHECK(seen.heat_along_burner == 0);
		CHECK(kelvin(rig.sim, rig.flask) == doctest::Approx(293.15).epsilon(1e-5)); // (and its loss to the room, at the room's own temperature, none)
	}
}

TEST_CASE("masks: the flask's rated reactions held off, its malachite stays as the flame heats it past where it decomposes (Stage 266)") {
	Rig on = heated(), off = heated();
	REQUIRE(off.sim.world().set_off(off.flask, process_bit(Process::Reaction)) == Refusal::None);
	const auto malachite = [](const Rig &r) { return r.sim.world().snapshot_cell(r.flask).amount[static_cast<size_t>(builtin::malachite.index)]; };
	const int64_t was = malachite(off);
	run(on.sim, 60 * 300, on);
	run(off.sim, 60 * 300, off);
	CHECK(malachite(on) < was); // (as it does with every part on)
	CHECK(malachite(off) == was);
	CHECK(kelvin(off.sim, off.flask) > 600.0);
}

TEST_CASE("masks: the flask's fast equilibria held off, the settling transforms nothing in it and still fills it (Stage 266)") {
	Rig rig = heated();
	REQUIRE(rig.sim.world().set_off(rig.flask, process_bit(Process::Settle)) == Refusal::None);
	const Seen seen = run(rig.sim, 60 * 300, rig);
	CHECK(seen.settle_transforms_in_flask == 0);
	CHECK(seen.by_part[static_cast<size_t>(Process::Settle)] > 0); // (the gas it makes still goes to the balloon)
}

TEST_CASE("masks: K0 fires on a part that moved where it is held off, and on nothing else (Stage 266)") {
	Rig rig = heated();
	rig.sim.step();
	StepTrace trace = rig.sim.step();
	REQUIRE(check_K0(builtin_species(), trace).empty());
	bool heat = false, settled = false;
	for (const LedgerEntry &e : trace.ledger) {
		heat = heat || (e.kind == LedgerEntry::Kind::Transfer && e.edge == rig.burner && e.process == Process::Heat);
		settled = settled || (e.kind == LedgerEntry::Kind::Transform && e.process == Process::Settle);
	}
	REQUIRE(heat);
	SUBCASE("the edge's own bit") {
		trace.edges[static_cast<size_t>(rig.burner.index)].off = process_bit(Process::Heat);
		CHECK(!check_K0(builtin_species(), trace).empty());
	}
	SUBCASE("an end's bit") {
		trace.meta[static_cast<size_t>(rig.flame.index)].off = process_bit(Process::Heat);
		CHECK(!check_K0(builtin_species(), trace).empty());
	}
	SUBCASE("another part's bit") {
		trace.edges[static_cast<size_t>(rig.burner.index)].off = static_cast<uint16_t>(ALL_PROCESSES & ~process_bit(Process::Heat));
		CHECK(check_K0(builtin_species(), trace).empty());
	}
	SUBCASE("a transform where the part that made it is held off") {
		for (LedgerEntry &e : trace.ledger) {
			if (e.kind == LedgerEntry::Kind::Transform) {
				e.process = Process::Reaction;
				trace.meta[static_cast<size_t>(e.from.index)].off = process_bit(Process::Reaction);
			}
		}
		const bool any = std::any_of(trace.ledger.begin(), trace.ledger.end(), [](const LedgerEntry &e) { return e.kind == LedgerEntry::Kind::Transform; });
		CHECK(check_K0(builtin_species(), trace).empty() == !any);
	}
	SUBCASE("the settling's transfers: its mask is its equilibria's") {
		for (LedgerEntry &e : trace.ledger) {
			if (e.kind == LedgerEntry::Kind::Transfer) {
				e.process = Process::Settle;
				trace.edges[static_cast<size_t>(e.edge.index)].off = process_bit(Process::Settle);
			}
		}
		for (LedgerEntry &e : trace.ledger) {
			if (e.kind == LedgerEntry::Kind::Transform) {
				e.process = Process::Reaction; // (none of the settling's left in a cell held off)
			}
		}
		CHECK(check_K0(builtin_species(), trace).empty());
	}
	SUBCASE("an entry made outside the step's parts") {
		for (LedgerEntry &e : trace.ledger) {
			e.process = Process::None;
		}
		trace.edges[static_cast<size_t>(rig.burner.index)].off = ALL_PROCESSES;
		CHECK(check_K0(builtin_species(), trace).empty());
	}
	(void)settled;
}

TEST_CASE("masks: set between steps, of the parts there are, never on the world's own cells; a build refuses the same (Stage 266)") {
	Rig rig = heated();
	World &w = rig.sim.world();
	CHECK(w.set_off(rig.flask, static_cast<uint16_t>(ALL_PROCESSES + 1)) == Refusal::BadValue);
	CHECK(w.set_off(CellId{ 99 }, 1) == Refusal::UnknownCell);
	CHECK(w.set_edge_off(EdgeId{ 99 }, 1) == Refusal::UnknownEdge);
	CHECK(w.set_off(rig.flask, ALL_PROCESSES) == Refusal::None);
	CHECK(w.meta(rig.flask).off == ALL_PROCESSES);
	CHECK(w.held_off(Process::Circuit, rig.flask));
	CHECK(w.held_off(Process::Heat, w.edges()[static_cast<size_t>(rig.burner.index)])); // (an end's)
	CHECK(!w.held_off(Process::None, rig.flask));

	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("cell");
	const CellId gravity = b.add_reservoir("gravity", 293.15);
	b.set_gravity(gravity);
	b.set_amount(cell, builtin::nitrogen, mol(0.01)).set_temperature(cell, 293.15);
	b.set_off(gravity, process_bit(Process::Work));
	std::string why;
	CHECK(!b.build(&why).has_value());
	b.set_off(gravity, 0);
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	CHECK(built->set_off(gravity, process_bit(Process::Work)) == Refusal::BadValue);
	CHECK(built->set_off(cell, process_bit(Process::Work)) == Refusal::None);
}

TEST_CASE("masks: a world whose parts were held off and are all on again steps as one never held off (Stage 266)") {
	Rig plain = heated(), was = heated();
	REQUIRE(was.sim.world().set_off(was.flask, ALL_PROCESSES) == Refusal::None);
	REQUIRE(was.sim.world().set_edge_off(was.neck, ALL_PROCESSES) == Refusal::None);
	REQUIRE(was.sim.world().set_off(was.flask, 0) == Refusal::None);
	REQUIRE(was.sim.world().set_edge_off(was.neck, 0) == Refusal::None);
	for (int k = 0; k < 60 * 60; ++k) {
		plain.sim.advance();
		was.sim.advance();
	}
	CHECK(plain.sim.world().snapshot() == was.sim.world().snapshot());
	CHECK(plain.sim.flows().energy == was.sim.flows().energy);
}
