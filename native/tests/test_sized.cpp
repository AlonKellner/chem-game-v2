// chem::Sized (Stage 575, T-FND-6, docs/TDD_575_CAPS_IN_PLAY.md): what a table has as many of as it has, held in place
// up to a bound and on the heap past it.
#include "doctest/doctest.h"

#include "chem/sized.hpp"

#include <utility>

using chem::Sized;

TEST_CASE("sized: in place to its bound, zeroed; grown past it, the old kept and the new zeroed (Stage 575)") {
	Sized<double, 4> a;
	CHECK(a.size() == 4);
	CHECK(!a.spilled());
	for (const double v : a) {
		CHECK(v == 0.0);
	}
	a[3] = 7.0;
	a.grow(3); // (never less)
	CHECK(a.size() == 4);
	CHECK(!a.spilled());
	a.grow(10);
	CHECK(a.size() == 10);
	CHECK(a.spilled());
	CHECK(a[3] == 7.0);
	for (size_t i = 4; i < 10; ++i) {
		CHECK(a[i] == 0.0);
	}
	a.fill(2.0);
	CHECK(a[9] == 2.0);
	const Sized<int, 4> b(6);
	CHECK(b.size() == 6);
	CHECK(b[5] == 0);
}

TEST_CASE("sized: a copy is its own, in place or on the heap; a move takes the heap's (Stage 575)") {
	Sized<int, 2> small;
	small[1] = 5;
	Sized<int, 2> big(5);
	big[4] = 9;
	Sized<int, 2> c = big;
	c[4] = 1;
	CHECK(big[4] == 9);
	CHECK(c.spilled());
	CHECK(c.data() != big.data());
	c = small; // (back in place)
	CHECK(c.size() == 2);
	CHECK(!c.spilled());
	CHECK(c[1] == 5);
	const int *heap = big.data();
	Sized<int, 2> moved = std::move(big);
	CHECK(moved.data() == heap);
	CHECK(moved[4] == 9);
	Sized<int, 2> in_place = std::move(small);
	CHECK(!in_place.spilled());
	CHECK(in_place.data() != small.data());
	CHECK(in_place[1] == 5);
	Sized<int, 2> assigned;
	assigned = std::move(moved);
	CHECK(assigned.data() == heap);
	CHECK(assigned.size() == 5);
}

TEST_CASE("sized: equal where as many are held and each is the same (Stage 575)") {
	Sized<int, 2> a, b;
	CHECK(a == b);
	b[1] = 3;
	CHECK(!(a == b));
	a[1] = 3;
	CHECK(a == b);
	Sized<int, 2> c(3);
	c[1] = 3;
	CHECK(!(a == c)); // (as many held: 2 and 3)
	a.grow(3);
	CHECK(a == c);
}
