// The components of a set of reactions (Stage 150, GAME_SPEC §8, Components; chem/components.hpp): what every one
// of them conserves, in whole numbers
#include "chem/components.hpp"
#include "chem/species.hpp"

#include <doctest/doctest.h>

#include <limits>
#include <vector>

using namespace chem;

namespace {

using Matrix = std::vector<std::vector<int64_t>>;

// every row of `conserved` is kept by every row of `reactions`: their products are nought
bool kept(const Matrix &reactions, const Matrix &conserved) {
	for (const auto &c : conserved) {
		for (const auto &r : reactions) {
			int64_t sum = 0;
			for (size_t k = 0; k < r.size(); ++k) {
				sum += r[k] * c[k];
			}
			if (sum != 0) {
				return false;
			}
		}
	}
	return true;
}

} // namespace

TEST_CASE("components: of small sets: how many reactions are independent and which, what they conserve, their invariant factors (Stage 150)") {
	// a -> b, b -> c and their sum a -> c: two are independent, the third their combination; a + b + c is conserved
	Matrix m = { { -1, 1, 0 }, { 0, -1, 1 }, { -1, 0, 1 } };
	Components c = components_of(m);
	REQUIRE(c.ok);
	CHECK(c.rank == 2);
	CHECK(c.independent == std::vector<size_t>{ 0, 1 });
	REQUIRE(c.conserved.size() == 1);
	CHECK(c.conserved[0] == std::vector<int64_t>{ 1, 1, 1 });
	CHECK(c.factors == std::vector<int64_t>{ 1, 1 });
	CHECK(c.whole);

	// 2 a -> b: what it conserves is a + 2 b (and c, which it does not name)
	m = { { -2, 1, 0 } };
	c = components_of(m);
	REQUIRE(c.ok);
	CHECK(c.rank == 1);
	REQUIRE(c.conserved.size() == 2);
	CHECK(kept(m, c.conserved));
	CHECK(components_of(c.conserved).rank == 2); // (independent)
	CHECK(c.conserved[0] == std::vector<int64_t>{ 1, 2, 0 });
	CHECK(c.conserved[1] == std::vector<int64_t>{ 0, 0, 1 });

	// a leading number that the others do not divide: 4 a + 2 b, kept by a - 2 b
	m = { { 4, 2, 0 } };
	c = components_of(m);
	REQUIRE(c.ok);
	REQUIRE(c.conserved.size() == 2);
	CHECK(kept(m, c.conserved));
	CHECK(c.conserved[0] == std::vector<int64_t>{ 1, -2, 0 });
	CHECK(c.factors == std::vector<int64_t>{ 2 }); // its extents reach every second point only
	CHECK(!c.whole);

	// a reaction written twice over, and once: the first is kept as the independent one, and together they reach
	// every point (the single one does)
	c = components_of(Matrix{ { 2, -2 }, { 1, -1 } });
	REQUIRE(c.ok);
	CHECK(c.rank == 1);
	CHECK(c.independent == std::vector<size_t>{ 0 });
	CHECK(c.factors == std::vector<int64_t>{ 1 });
	CHECK(c.whole);
	// alone it does not
	c = components_of(Matrix{ { 2, -2 } });
	CHECK(c.factors == std::vector<int64_t>{ 2 });
	CHECK(!c.whole);

	// two reactions that each reach every second point, and nothing conserved
	c = components_of(Matrix{ { 2, 0 }, { 0, 2 } });
	REQUIRE(c.ok);
	CHECK(c.rank == 2);
	CHECK(c.conserved.empty());
	CHECK(c.factors == std::vector<int64_t>{ 2, 2 });
	CHECK(!c.whole);

	// factors that divide each other in turn: 2 and 6 from 2 and 3 where they share a species
	c = components_of(Matrix{ { 2, 0, 0 }, { 0, 6, 0 } });
	CHECK(c.factors == std::vector<int64_t>{ 2, 6 });
	c = components_of(Matrix{ { 2, 0 }, { 0, 3 } });
	CHECK(c.factors == std::vector<int64_t>{ 1, 6 });

	// no reaction: everything is conserved
	c = components_of(Matrix{});
	CHECK(c.ok);
	CHECK(c.rank == 0);
	CHECK(c.whole);

	// rows of other lengths, and numbers that pass int64 on the way, are refused
	CHECK(!components_of(Matrix{ { 1, -1 }, { 1 } }).ok);
	const int64_t big = std::numeric_limits<int64_t>::max() / 2;
	CHECK(!components_of(Matrix{ { big, 1 }, { 1, big } }).ok);
}

TEST_CASE("components: the table's fast reactions: some are combinations of others, each conserved sum is kept by every one, and their whole extents reach every point that keeps them (Stage 150)") {
	std::vector<Reaction> fast;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			fast.push_back(r);
		}
	}
	REQUIRE(!fast.empty());
	const Components c = components_of(fast);
	REQUIRE(c.ok);
	MESSAGE(fast.size() << " fast reactions over " << c.species.size() << " species: " << c.rank << " independent, " << c.conserved.size() << " conserved sums");
	// what the solve of a cell's equilibrium rests on (GAME_SPEC §8, Components)
	CHECK(c.whole);
	CHECK(c.rank < static_cast<int>(fast.size())); // (the equilibria of hydrogen and of hydroxide ions say some things twice)
	CHECK(static_cast<int>(c.conserved.size()) == static_cast<int>(c.species.size()) - c.rank);
	CHECK(static_cast<int>(c.independent.size()) == c.rank);
	// each conserved sum is unchanged by every one of the reactions, the ones left out as combinations too
	for (const auto &sum : c.conserved) {
		for (const Reaction &r : fast) {
			int64_t change = 0;
			for (const Term &t : r.terms()) {
				for (size_t k = 0; k < c.species.size(); ++k) {
					if (c.species[k] == t.species) {
						change += sum[k] * t.nu;
					}
				}
			}
			CHECK_MESSAGE(change == 0, std::string(r.id()));
		}
	}
	// and the sums are independent of each other
	CHECK(components_of(c.conserved).rank == static_cast<int>(c.conserved.size()));
	// the independent reactions alone are of the same rank, and conserve the same
	std::vector<Reaction> independent;
	for (const size_t k : c.independent) {
		independent.push_back(fast[k]);
	}
	const Components alone = components_of(independent);
	REQUIRE(alone.ok);
	CHECK(alone.rank == c.rank);
	CHECK(alone.conserved == c.conserved);
}
