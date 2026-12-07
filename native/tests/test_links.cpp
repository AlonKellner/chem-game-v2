// Typed links (GAME_SPEC §4.8, Stage 267): what each edge is a link of, from its own fields; each kind's edges and each
// cell's, in index order, kept by every call that makes an edge or changes what it is; a circuit's elements as links of
// the graph.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

std::vector<int32_t> listed(const World &w, LinkKind k) {
	const std::span<const int32_t> s = w.links(k);
	return { s.begin(), s.end() };
}

// every edge of a kind, by a scan: what the lists must be
std::vector<int32_t> scanned(const World &w, LinkKind k) {
	std::vector<int32_t> out;
	for (size_t e = 0; e < w.edges().size(); ++e) {
		if ((link_kinds(w.edges()[e]) & link_bit(k)) != 0) {
			out.push_back(static_cast<int32_t>(e));
		}
	}
	return out;
}

World three_beakers() {
	World::Builder b(builtin_species());
	for (const char *name : { "a", "b", "c" }) {
		const CellId c = b.add_cell(name);
		b.set_amount(c, builtin::water, mol(5.0)).set_temperature(c, 293.15);
	}
	b.add_reservoir("room", 293.15);
	std::string why;
	auto w = b.build(&why);
	REQUIRE_MESSAGE(w.has_value(), why);
	return std::move(*w);
}

} // namespace

TEST_CASE("links: each kind's edges and each cell's, kept in index order as edges are made and changed (Stage 267)") {
	World w = three_beakers();
	const CellId a{ 0 }, b{ 1 }, c{ 2 }, room{ 3 };
	EdgeId heat, stir, mouth, drain;
	REQUIRE(w.connect(a, room, PHASES_NONE, &heat, 0.5) == Refusal::None);
	REQUIRE(w.connect(room, b, PHASES_NONE, &stir) == Refusal::None);
	REQUIRE(w.connect(c, room, PHASES_GAS, &mouth) == Refusal::None);
	REQUIRE(w.connect_drain(a, c, &drain) == Refusal::None);
	CHECK(listed(w, LinkKind::Drain) == std::vector<int32_t>{ drain.index });
	CHECK(listed(w, LinkKind::Work).empty());
	REQUIRE(w.set_power(stir, 2.0) == Refusal::None);
	REQUIRE(w.set_exchange(mouth, 1e-3) == Refusal::None);
	CHECK(listed(w, LinkKind::Work) == std::vector<int32_t>{ stir.index });
	CHECK(listed(w, LinkKind::Mouth) == std::vector<int32_t>{ mouth.index });
	CHECK(w.listed_kinds(heat) == 0); // (heat is any edge's)
	// a value set to nought: off its kind's list, as a build of the same edges makes it
	REQUIRE(w.set_power(stir, 0.0) == Refusal::None);
	CHECK(listed(w, LinkKind::Work).empty());
	CHECK(w.links_kept());
	// each cell's own, in index order
	const std::span<const int32_t> of_room = w.edges_of(room);
	CHECK(std::vector<int32_t>(of_room.begin(), of_room.end()) == std::vector<int32_t>{ heat.index, stir.index, mouth.index });
	const std::span<const int32_t> of_a = w.edges_of(a);
	CHECK(std::vector<int32_t>(of_a.begin(), of_a.end()) == std::vector<int32_t>{ heat.index, drain.index });
	CHECK(w.edges_of(CellId{ 99 }).empty());
	// a copy keeps them; a build from the same edges makes the same
	const World copy = w;
	CHECK(copy.links_kept());
	for (size_t k = 0; k < LINK_KINDS; ++k) {
		CHECK(listed(copy, static_cast<LinkKind>(k)) == scanned(w, static_cast<LinkKind>(k)));
	}
}

TEST_CASE("links: a circuit's elements are links of the graph, and join what they wire into one part of the bench (Stage 267)") {
	World w = three_beakers();
	const CellId a{ 0 }, b{ 1 }, c{ 2 }, room{ 3 };
	REQUIRE(w.connect(a, room, PHASES_NONE, nullptr, 0.5) == Refusal::None);
	REQUIRE(w.connect(b, room, PHASES_NONE, nullptr, 0.5) == Refusal::None);
	// the room bounds each: a and b are not one part through it
	CHECK(w.joined(a) == std::vector<CellId>{ a, room });
	Circuit circuit;
	circuit.electrodes.push_back(Circuit::Electrode{ a, CellId{}, 0, 0 });
	circuit.electrodes.push_back(Circuit::Electrode{ c, CellId{}, 0, 0 });
	circuit.terminals = 3; // the third a junction
	circuit.room = room;
	Circuit::Element lead;
	lead.a = 0;
	lead.b = 2;
	circuit.elements.push_back(lead);
	lead.a = 2;
	lead.b = 1;
	circuit.elements.push_back(lead);
	REQUIRE(w.set_circuit(circuit) == Refusal::None);
	const std::vector<World::CircuitLink> wires = w.circuit_links();
	REQUIRE(wires.size() == 2);
	CHECK(wires[0].a == a.index);
	CHECK(wires[0].b == w.cell_count() + 2); // (the junction: past the cells)
	CHECK(wires[1].b == c.index);
	// a to c through the junction's two leads; b stays its own
	CHECK(w.joined(a) == std::vector<CellId>{ a, c, room });
	CHECK(w.joined(b) == std::vector<CellId>{ b, room });
}

TEST_CASE("links: kept through the random sweep's topology and values, the same as a build makes (Stage 267)") {
	// every step's lists against a scan of the edges: the sweep of Stage 266, its parts held off, runs links_kept() too
	// (test_sweeps.cpp); here the world's own setters at random
	World w = three_beakers();
	uint64_t x = 0x267;
	const auto next = [&](uint64_t n) {
		x ^= x << 13;
		x ^= x >> 7;
		x ^= x << 17;
		return x % n;
	};
	for (int k = 0; k < 400; ++k) {
		const auto e = static_cast<int32_t>(w.edges().empty() ? 0 : next(w.edges().size()));
		switch (next(7)) {
		case 0: {
			const auto p = static_cast<int32_t>(next(4)), q = static_cast<int32_t>((p + 1 + next(3)) % 4);
			w.connect(CellId{ p }, CellId{ q }, next(2) != 0 ? PHASES_GAS : PHASES_NONE, nullptr, 0.1);
			break;
		}
		case 1:
			if (!w.edges().empty()) {
				w.set_power(EdgeId{ e }, next(2) != 0 ? 1.0 : 0.0);
			}
			break;
		case 2:
			if (!w.edges().empty()) {
				w.set_exchange(EdgeId{ e }, next(2) != 0 ? 1e-3 : 0.0);
			}
			break;
		case 3:
			if (!w.edges().empty()) {
				w.disconnect(EdgeId{ e });
			}
			break;
		case 4: {
			const auto p = static_cast<int32_t>(next(3)), q = static_cast<int32_t>((p + 1 + next(2)) % 3);
			w.connect_drain(CellId{ p }, CellId{ q });
			break;
		}
		default:
			break;
		}
		REQUIRE_MESSAGE(w.links_kept(), "after change " << k);
	}
	CHECK(w.edges().size() > 20);
}
