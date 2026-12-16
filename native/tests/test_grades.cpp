// A solid's sizes (GAME_SPEC §9, Sizes; Stage 509, docs/TDD_509_SIZE_CLASSES.md): classes of equal spheres kept in its cell,
// each growing and dissolving by its own grains.
#include "chem/builtin_ids.hpp"
#include "chem/grades.hpp"
#include "chem/invariants.hpp"
#include "chem/math.hpp"
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

constexpr SpeciesId SALT = builtin::copper_sulfate_pentahydrate;

CellState holding(int64_t quanta) {
	CellState c;
	c.amount.assign(static_cast<size_t>(builtin_species().species_count()), 0);
	c.particles.assign(c.amount.size(), 0);
	c.amount[static_cast<size_t>(SALT.index)] = quanta;
	c.particles[static_cast<size_t>(SALT.index)] = 1;
	return c;
}

double held(const Grades &g) {
	double sum = 0.0;
	for (const Grade &x : g) {
		sum += x.quanta;
	}
	return sum;
}

std::vector<Reaction> reactions() {
	const auto all = builtin_reactions();
	return { all.begin(), all.end() };
}

} // namespace

TEST_CASE("sizes: a solid's classes are kept the widest first, the alike one, eight at most, their counts its particles and their quanta its amount; one class is its count alone (Stage 509)") {
	CellState c = holding(1000000);
	put_grades(c, SALT, { { SALT.index, 1000, 200000.0 }, { SALT.index, 10, 800000.0 } });
	Grades g = grades_of(c, SALT);
	REQUIRE(g.size() == 2);
	CHECK(g[0].count == 10);
	CHECK(c.particles[static_cast<size_t>(SALT.index)] == 1010);
	CHECK(held(g) == doctest::Approx(1000000.0).epsilon(1e-12));
	// two sizes within a twentieth across are one, and one is no class at all
	put_grades(c, SALT, { { SALT.index, 500, 500000.0 }, { SALT.index, 500, 550000.0 } });
	CHECK(c.grades.empty());
	CHECK(c.particles[static_cast<size_t>(SALT.index)] == 1000);
	// twenty sizes: the eight kept have their area to a few hundredths, their number and their amount exactly
	Grades many;
	double area = 0.0;
	for (int k = 0; k < 20; ++k) {
		const double across = chem::pow(1.25, k);
		many.push_back({ SALT.index, 100 + 10 * k, (100 + 10 * k) * across * across * across });
		area += (100 + 10 * k) * across * across;
	}
	const double all = held(many);
	put_grades(c, SALT, many);
	g = grades_of(c, SALT);
	CHECK(g.size() == GRADES_MOST);
	double kept = 0.0;
	for (const Grade &x : g) {
		const double across = chem::cbrt(x.quanta / 1000000.0 * all / static_cast<double>(x.count));
		kept += static_cast<double>(x.count) * across * across;
	}
	MESSAGE("twenty sizes' area kept in eight: " << kept / area);
	CHECK(kept / area == doctest::Approx(1.0).epsilon(0.03));
	CHECK(c.particles[static_cast<size_t>(SALT.index)] == 20 * 100 + 10 * 190);
	// nuclei at the step's bound (1e15), step after step: in their order, at their bound (found by lab: a vessel full to
	// the last bit)
	CellState burst = holding(45000000000);
	for (int k = 0; k < 3000; ++k) {
		Grades born = grades_of(burst, SALT);
		for (Grade &x : born) {
			x.quanta *= 1.0 + 0.1 / static_cast<double>(k + 1);
		}
		born.push_back({ SALT.index, 1000000000000000, 1000000.0 });
		put_grades(burst, SALT, born);
		StepTrace one;
		one.after.cells = { burst };
		REQUIRE(check_X4(builtin_species(), one).empty());
	}
}

TEST_CASE("sizes: grown or dissolved alike, every grain's diameter changes by one length, the finest gone first (McCabe; Stage 509)") {
	Grades g{ { SALT.index, 10, 10 * 1000.0 }, { SALT.index, 100, 100 * 125.0 }, { SALT.index, 1000, 1000 * 8.0 } }; // (10, 5 and 2 across)
	Grades up = g;
	const double grew = 10 * 11.0 * 11.0 * 11.0 + 100 * 6.0 * 6.0 * 6.0 + 1000 * 27.0;
	grow_alike(up, grew);
	CHECK(up[0].quanta == doctest::Approx(10 * 1331.0).epsilon(1e-9));
	CHECK(up[1].quanta == doctest::Approx(100 * 216.0).epsilon(1e-9));
	CHECK(up[2].quanta == doctest::Approx(1000 * 27.0).epsilon(1e-9));
	Grades down = g;
	grow_alike(down, 10 * 7.0 * 7.0 * 7.0 + 100 * 8.0);
	CHECK(down[0].quanta == doctest::Approx(10 * 343.0).epsilon(1e-9));
	CHECK(down[1].quanta == doctest::Approx(100 * 8.0).epsilon(1e-9));
	CHECK(down[2].quanta == 0.0);
}

TEST_CASE("sizes: tipped onto coarse grains, fines stay fine; a share taken holds each size's share; with one size a solid (K7 off), they are all middling, and one size moves as it did (Stage 509)") {
	for (const bool sized : { true, false }) {
		World::Builder b(builtin_species());
		const CellId coarse = b.add_cell("coarse"), fine = b.add_cell("fine"), third = b.add_cell("third");
		const EdgeId tip = b.add_edge(fine, coarse, PHASES_ALL), take = b.add_edge(coarse, third, PHASES_ALL);
		b.set_amount(coarse, SALT, Amount{ 8000000 }).set_particles(coarse, SALT, 1000);
		b.set_amount(fine, SALT, Amount{ 1000000 }).set_particles(fine, SALT, 1000000);
		if (!sized) {
			for (const CellId c : { coarse, fine, third }) {
				b.set_ideal(c, ideal_bit(Ideal::Sizes));
			}
		}
		std::string why;
		auto w = b.build(&why);
		REQUIRE_MESSAGE(w.has_value(), why);
		const SpeciesAmount all{ SALT, Amount{ 1000000 } };
		REQUIRE(w->transfer(tip, fine, std::span<const SpeciesAmount>(&all, 1), Energy{}) == Refusal::None);
		CHECK(w->particles(coarse, SALT) == 1001000);
		CHECK(w->particles(fine, SALT) == 0);
		const Grades g = grades_of(w->snapshot_cell(coarse), SALT);
		REQUIRE(g.size() == (sized ? 2 : 1));
		if (sized) {
			CHECK(g[0].quanta == doctest::Approx(8000000.0).epsilon(1e-12));
			CHECK(g[1].count == 1000000);
		}
		const SpeciesAmount third_of{ SALT, Amount{ 3000000 } };
		REQUIRE(w->transfer(take, coarse, std::span<const SpeciesAmount>(&third_of, 1), Energy{}) == Refusal::None);
		const Grades left = grades_of(w->snapshot_cell(coarse), SALT), took = grades_of(w->snapshot_cell(third), SALT);
		CHECK(w->particles(coarse, SALT) + w->particles(third, SALT) == 1001000);
		CHECK(held(took) == doctest::Approx(3000000.0).epsilon(1e-12));
		if (sized) {
			REQUIRE(took.size() == 2);
			CHECK(took[0].count == 333);
			CHECK(took[1].count == 333333);
			CHECK(left[0].count == 667);
		}
		CHECK(check_X4(w->species(), w->close_step()).empty());
	}
}

TEST_CASE("sizes: a solid of two sizes dissolves as its two sizes apart would in the same liquid, not as their mean; the fines go and the coarse are left (Stage 509)") {
	const auto run = [](std::vector<std::pair<double, int64_t>> solids, bool sized, int steps, std::vector<double> &left) {
		World::Builder b(builtin_species());
		const CellId beaker = b.add_rigid_cell("beaker", 2.5e-3);
		const CellId room = b.add_reservoir("room", 298.15);
		b.add_edge(beaker, room, PHASES_NONE, 50.0);
		bool ok = false;
		b.set_amount(beaker, builtin::water, amount_from_mol(2000.0 / 18.015, ok)).set_temperature(beaker, 298.15);
		double all = 0.0;
		int64_t count = 0;
		Grades classes;
		for (const auto &[mol, n] : solids) {
			all += mol;
			count += n;
			classes.push_back({ SALT.index, n, static_cast<double>(amount_from_mol(mol, ok).quanta) });
		}
		const Amount q = amount_from_mol(all, ok);
		b.set_amount(beaker, SALT, q).set_particles(beaker, SALT, count).set_temperature(beaker, 298.15);
		if (!sized) {
			b.set_ideal(beaker, ideal_bit(Ideal::Sizes));
		}
		std::string why;
		auto w = b.build(&why);
		REQUIRE_MESSAGE(w.has_value(), why);
		REQUIRE(w->set_grades(beaker, SALT, classes) == Refusal::None);
		Simulation sim(std::move(*w), reactions());
		for (int k = 0; k < steps; ++k) {
			const StepTrace trace = sim.step();
			left.push_back(sim.world().amount(beaker, SALT).mol());
			CHECK(check_X4(sim.world().species(), trace).empty());
		}
		return grades_of(sim.world().snapshot_cell(beaker), SALT);
	};
	// 1 mmol in 20 grains, 1 mmol in 20000, in two litres: far from its saturation all the way, so the two do not feel each other
	std::vector<double> both, coarse, fine, mean;
	const Grades after = run({ { 1e-3, 20 }, { 1e-3, 20000 } }, true, 600, both);
	run({ { 1e-3, 20 } }, true, 600, coarse);
	run({ { 1e-3, 20000 } }, true, 600, fine);
	run({ { 1e-3, 20 }, { 1e-3, 20000 } }, false, 600, mean);
	MESSAGE("left of 2 mmol after 600 steps: both " << both.back() << ", apart " << coarse.back() + fine.back() << ", at their mean " << mean.back() << "; sizes left " << after.size());
	for (size_t k = 9; k < both.size(); k += 10) {
		CHECK(both[k] == doctest::Approx(coarse[k] + fine[k]).epsilon(0.01));
	}
	CHECK(std::fabs(mean.back() - both.back()) > 0.05 * both.back());
}

TEST_CASE("sizes: nuclei do not shrink a seed: grown in a supersaturated solution, the seed keeps its own growth and the new crystals are small (Stage 509)") {
	World::Builder b(builtin_species());
	const CellId beaker = b.add_rigid_cell("beaker", 2.5e-4);
	bool ok = false;
	b.set_amount(beaker, builtin::water, amount_from_mol(100.0 / 18.015, ok));
	b.set_amount(beaker, builtin::copper_sulfate_aq, amount_from_mol(0.22, ok));
	b.set_amount(beaker, SALT, amount_from_mol(1e-4, ok)).set_particles(beaker, SALT, 1);
	b.set_temperature(beaker, 298.15);
	std::string why;
	auto w = b.build(&why);
	REQUIRE_MESSAGE(w.has_value(), why);
	Simulation sim(std::move(*w), reactions());
	StepTrace trace;
	for (int k = 0; k < 60 * 600; ++k) {
		sim.step(trace);
	}
	const Grades g = grades_of(sim.world().snapshot_cell(beaker), SALT);
	std::string says;
	for (const Grade &x : g) {
		says += " " + std::to_string(x.count) + " of " + std::to_string(grade_diameter(sim.world().species().species(SALT), x) * 1e6) + " um;";
	}
	MESSAGE(sim.world().amount(beaker, SALT).mol() << " mol in " << sim.world().particles(beaker, SALT) << ":" << says);
	REQUIRE(g.size() > 1);
	CHECK(g[0].count == 1);
	CHECK(g[0].quanta > 0.9e-4 / 1e-12); // (it grew, or stood: the nuclei took none of it)
	CHECK(check_X4(sim.world().species(), trace).empty());
}

TEST_CASE("sizes: invariant X4 finds sizes that do not come to their solid: a count, an amount, an order, a lone class (Stage 509)") {
	StepTrace t;
	CellState c = holding(1000000);
	put_grades(c, SALT, { { SALT.index, 1000, 200000.0 }, { SALT.index, 10, 800000.0 } });
	t.after.cells = { c };
	CHECK(check_X4(builtin_species(), t).empty());
	const auto fires = [&](auto &&spoil) {
		StepTrace bad = t;
		spoil(bad.after.cells[0]);
		const Violations v = check_X4(builtin_species(), bad);
		return v.size() == 1 && v.front().rfind("X4", 0) == 0;
	};
	CHECK(fires([](CellState &x) { x.grades[0].count += 1; }));
	CHECK(fires([](CellState &x) { x.grades[0].quanta *= 1.001; }));
	CHECK(fires([](CellState &x) { std::swap(x.grades[0], x.grades[1]); }));
	CHECK(fires([](CellState &x) { x.grades.pop_back(); }));
	CHECK(fires([](CellState &x) { x.amount[static_cast<size_t>(SALT.index)] = 0; }));
}
