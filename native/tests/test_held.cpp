// What a cell holds, kept and walked as what is held (Stage 525, docs/TDD_525_COST_BY_WHAT_IS_HELD.md; GAME_SPEC §19
// "Cost by what a cell holds"): a SparseCounts is a vector of one number a species in all it answers; and the reactions
// looked up by species miss none that could go.
#include "doctest/doctest.h"

#include "chem/builtin_ids.hpp"
#include "chem/reaction_index.hpp"
#include "chem/sparse_counts.hpp"
#include "chem/species.hpp"
#include "chem/thermo.hpp"

#include <algorithm>
#include <random>
#include <vector>

using namespace chem;

namespace {

// the species a dense vector holds, in order, as a loop over every one finds them
std::vector<size_t> held_of(const std::vector<int64_t> &n) {
	std::vector<size_t> out;
	for (size_t s = 0; s < n.size(); ++s) {
		if (n[s] != 0) {
			out.push_back(s);
		}
	}
	return out;
}

void same(const SparseCounts &n, const std::vector<int64_t> &dense) {
	REQUIRE(n.size() == dense.size());
	const std::vector<size_t> held = held_of(dense);
	CHECK(n.held() == held.size());
	CHECK(n.any() == !held.empty());
	CHECK(n.all() == dense);
	std::vector<size_t> walked, each;
	for (size_t s = n.first(); s < n.size(); s = n.after(s)) {
		walked.push_back(s);
	}
	n.each([&](size_t s, int64_t v) {
		each.push_back(s);
		CHECK(v == dense[s]);
	});
	CHECK(walked == held);
	CHECK(each == held);
	CHECK(n == SparseCounts(dense)); // (one state, one store, however it was come to)
}

} // namespace

TEST_CASE("what a cell holds is a vector of one number a species in all it answers (Stage 525)") {
	std::mt19937_64 random(525);
	for (const size_t size : { size_t{ 1 }, size_t{ 63 }, size_t{ 64 }, size_t{ 65 }, size_t{ 218 }, size_t{ 2180 } }) {
		CAPTURE(size);
		SparseCounts n(size);
		std::vector<int64_t> dense(size, 0);
		same(n, dense);
		for (int edit = 0; edit < 400; ++edit) {
			const size_t s = random() % size;
			const auto v = static_cast<int64_t>(random() % 7) - 3; // (noughts among them, and numbers under nought)
			switch (random() % 5) {
				case 0: n[s] = v; dense[s] = v; break;
				case 1: n[s] += v; dense[s] += v; break;
				case 2: n[s] -= v; dense[s] -= v; break;
				case 3: n.set(s, 0); dense[s] = 0; break;
				default: {
					const size_t other = random() % size; // (one place's number given to another: a number, not a place)
					n[s] = n[other];
					dense[s] = dense[other];
				}
			}
			CHECK(std::as_const(n)[s] == dense[s]);
			if (edit % 40 == 0) {
				same(n, dense);
			}
		}
		same(n, dense);
		n.resize(size + 70);
		dense.resize(size + 70, 0);
		same(n, dense);
		n.push_back(5);
		dense.push_back(5);
		same(n, dense);
		n.resize(size / 2 + 1);
		dense.resize(size / 2 + 1);
		same(n, dense);
	}
}

TEST_CASE("a walk over what is held goes on as what it walks is changed (Stage 525)") {
	SparseCounts n(200);
	for (const size_t s : { 3, 64, 65, 130, 199 }) {
		n[s] = 10;
	}
	std::vector<size_t> met;
	for (size_t s = n.first(); s < n.size(); s = n.after(s)) {
		met.push_back(s);
		n[s] = 0; // the one it stands at taken away
		if (s == 65) {
			n[2] = 1; // one before it: not gone back for, as a loop over every one would not
			n[100] = 1; // and one after: met
		}
	}
	CHECK(met == std::vector<size_t>{ 3, 64, 65, 100, 130, 199 });
	CHECK(n.held() == 1);
}

TEST_CASE("two holdings walked together miss nothing of either, one of fewer species too (Stage 525)") {
	const SparseCounts a(std::vector<int64_t>{ 0, 4, 0, 0, 1, 0 }), b(std::vector<int64_t>{ 0, 2, 3, 0, 0, 0 }), none;
	const auto walk = [](const SparseCounts &x, const SparseCounts &y, size_t size) {
		std::vector<size_t> met;
		for (size_t s = either_from(x, y, 0); s < size; s = either_from(x, y, s + 1)) {
			REQUIRE(met.size() < 10); // (it ends)
			met.push_back(s);
		}
		return met;
	};
	CHECK(walk(a, b, 6) == std::vector<size_t>{ 1, 2, 4 });
	CHECK(walk(a, none, 6) == std::vector<size_t>{ 1, 4 }); // (a cell that is not there holds nothing: no walk without end)
	CHECK(walk(none, b, 6) == std::vector<size_t>{ 1, 2 });
	CHECK(walk(none, none, 0).empty());
}

TEST_CASE("the reactions looked up by what a cell holds miss none that could go (Stage 525)") {
	const SpeciesTable &table = builtin_species();
	std::vector<Reaction> fast, rated;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			fast.push_back(r);
		} else if (r.kinetics().law != Kinetics::Law::None) {
			rated.push_back(r);
		}
	}
	const ReactionsBySpecies by_fast = equilibria_by_species(table, fast), by_rated = rated_by_species(table, rated);
	std::mt19937_64 random(5250);
	const auto species = static_cast<size_t>(table.species_count());
	size_t went = 0, asked = 0;
	for (int trial = 0; trial < 400; ++trial) {
		CellState cell;
		cell.amount.assign(species);
		cell.particles.assign(species);
		const size_t holds = 1 + random() % 60;
		for (size_t k = 0; k < holds; ++k) {
			cell.amount[random() % species] = 1 + static_cast<int64_t>(random() % 1000);
		}
		std::vector<uint64_t> could;
		by_fast.mark(cell.amount, could);
		for (size_t e = 0; e < fast.size(); ++e) {
			const bool can = feasible_extent(cell, fast[e].terms(), true) > 0 || feasible_extent(cell, fast[e].terms(), false) > 0;
			CHECK_MESSAGE((!can || bit_at(could.data(), e)), fast[e].id());
			went += can;
			asked += bit_at(could.data(), e);
		}
		by_rated.mark(cell.amount, could);
		for (size_t r = 0; r < rated.size(); ++r) {
			const Kinetics &k = rated[r].kinetics();
			bool ordered = true; // (all its rate goes with is there)
			for (int32_t o = 0; o < k.order_count; ++o) {
				const RateOrder &order = k.orders[static_cast<size_t>(o)];
				ordered = ordered && (!(order.order > 0.0) || cell.amount[static_cast<size_t>(order.species.index)] > 0);
			}
			const bool nucleates = k.law == Kinetics::Law::Surface && k.nucleation > 0.0 && feasible_extent(cell, rated[r].terms(), true) > 0;
			const bool can = ordered && (cell.amount[static_cast<size_t>(k.in.index)] > 0 || nucleates);
			CHECK_MESSAGE((!can || bit_at(could.data(), r)), rated[r].id());
		}
	}
	CHECK(went > 1000); // (the trials had something to find)
	CHECK(asked < 400 * fast.size() / 2); // (and most were never asked)
}

TEST_CASE("a species is found by its id, a particle's and a vapour's by theirs, as a search of the table finds them (Stage 525)") {
	const SpeciesTable &table = builtin_species();
	for (int s = 0; s < table.species_count(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ s });
		CHECK(table.find(d.id) == SpeciesId{ s });
		SpeciesId liquid;
		for (int l = 0; l < table.species_count() && liquid.index < 0 && d.phase == Phase::Gas && d.has_thermo; ++l) {
			const SpeciesDef &x = table.species(SpeciesId{ l });
			liquid = x.phase == Phase::Liquid && !x.wall && x.has_thermo && x.atoms == d.atoms && x.molar_volume > 0.0 ? SpeciesId{ l } : liquid;
		}
		CHECK(table.liquid_of(SpeciesId{ s }) == liquid);
	}
	CHECK(table.find("no such species").index < 0);
	CHECK(table.find("").index < 0);
	CHECK(table.liquid_of(builtin::steam) == builtin::water);
	for (int32_t p = 0; p < table.particle_count(); ++p) {
		const SpeciesId alone = table.species_of_particle(p);
		if (alone.index >= 0) {
			CHECK(table.species(alone).ions[0].ion == p);
			CHECK(table.species(alone).ions[0].count == 1);
		}
	}
	CHECK(table.species_of_particle(-1).index < 0);
	CHECK(table.species_of_particle(table.particle_count()).index < 0);
}
