// A membrane's own solutes (GAME_SPEC §6 "A membrane", Stage 882): Kedem and Katchalsky in full. A solute the membrane
// lists crosses at its own permeability (J_s = P_s dc at no water flow), drives the water at its own reflection, and is
// carried with the water at 1 - its reflection; one not listed crosses as Stage 785 has it. Every invariant holds.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.01; // m: a tall tube's inside
constexpr double TALL = 0.4; // m
constexpr double KELVIN = 298.15;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Riser {
	CellId top;
	std::vector<CellId> left, right;
	std::unique_ptr<Simulation> sim;
};

std::vector<CellId> chain(World::Builder &b, CellId top, const std::string &name, int layers) {
	std::vector<CellId> out;
	CellId over = top;
	for (int i = 0; i < layers; ++i) {
		const CellId layer = b.add_layer_cell(name + " " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.push_back(layer);
		over = layer;
	}
	return out;
}

// a tall tube split down its middle by a membrane: `water_l` and `water_r` mL of water a side, each side's sucrose
// (Stage 1463) and `other_l` mol of `other` in the left
Riser tube(const CellMeta::Divider &membrane, double water_l, double sucrose_l, double water_r, double sucrose_r, SpeciesId other = SpeciesId{}, double other_l = 0.0) {
	World::Builder b(builtin_species());
	Riser out;
	const double whole = PI * RADIUS * RADIUS * TALL;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	out.top = b.add_rigid_cell("tube", whole);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(20.0 / 60.08));
	const double n = P_ATMOSPHERE * whole / (GAS_CONSTANT * KELVIN);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, KELVIN);
	out.left = chain(b, out.top, "left", 4);
	out.right = chain(b, out.top, "right", 4);
	for (const CellId c : out.left) {
		b.set_side(c, 0.5, 0, true).set_divider(c, membrane);
	}
	for (const CellId c : out.right) {
		b.set_side(c, 0.5, 1, true).set_divider(c, membrane);
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	b.set_amount(out.left[0], builtin::water, amount_of(water_l / 18.015)).set_temperature(out.left[0], KELVIN);
	b.set_amount(out.right[0], builtin::water, amount_of(water_r / 18.015)).set_temperature(out.right[0], KELVIN);
	if (sucrose_l > 0.0) {
		b.set_amount(out.left[0], builtin::sucrose_aq, amount_of(sucrose_l));
	}
	if (sucrose_r > 0.0) {
		b.set_amount(out.right[0], builtin::sucrose_aq, amount_of(sucrose_r));
	}
	if (other_l > 0.0) {
		b.set_amount(out.left[0], other, amount_of(other_l));
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>{});
	out.sim->set_checking(false);
	out.sim->set_step_seconds(10.0);
	return out;
}

struct Side {
	double m3 = 0.0, water_mol = 0.0, sucrose_mol = 0.0;
};
Side side_of(const Riser &t, const std::vector<CellId> &cells) {
	const SpeciesTable &table = builtin_species();
	Side out;
	for (const CellId c : cells) {
		const CellState &s = t.sim->world().snapshot_cell(c);
		out.m3 += cell_liquid_volume(table, s, KELVIN, true);
		out.water_mol += static_cast<double>(s.amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM;
		out.sucrose_mol += static_cast<double>(s.amount[static_cast<size_t>(builtin::sucrose_aq.index)]) * MOL_PER_QUANTUM;
	}
	return out;
}

void run(Riser &t, int steps, int check_every = 50) {
	for (int s = 0; s < steps; ++s) {
		t.sim->set_checking(s % check_every == 0);
		const StepTrace trace = t.sim->step();
		if (s % check_every == 0) {
			const Violations v = check_all(builtin_species(), trace, {});
			REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << (v.empty() ? std::string() : v.front()));
		}
	}
}

// a membrane listing sucrose at its reflection and permeability
CellMeta::Divider membrane(double water_permeability, double reflection, double permeability) {
	CellMeta::Divider d;
	d.thickness = 5e-5;
	d.formation = 7.6;
	d.conductivity = 0.6;
	d.water_permeability = water_permeability;
	d.solutes.push_back(CellMeta::Divider::Solute{ builtin::sucrose_aq.index, reflection, permeability });
	return d;
}

} // namespace

TEST_CASE("a membrane's own solute: with no water's flow it crosses at its permeability, J_s = P_s dc (Stage 882)") {
	// 0.25 mmol of sucrose in the left's 25 mL; water held (L_p near nought): its first step's crossing is P_s c A dt, A the
	// two sides' facing (the tube's diameter by the liquid's height)
	const double p_s = 1e-6, dt = 10.0;
	Riser t = tube(membrane(1e-20, 0.163, p_s), 25.0, 2.5e-4, 25.0, 0.0);
	const Side l0 = side_of(t, t.left);
	t.sim->step();
	const Side l1 = side_of(t, t.left), r1 = side_of(t, t.right);
	const double height = l0.m3 / (0.5 * PI * RADIUS * RADIUS), area = 2.0 * RADIUS * height;
	const double expected = p_s * (l0.sucrose_mol / l0.m3) * area * dt;
	CHECK(r1.sucrose_mol == doctest::Approx(expected).epsilon(0.02));
	CHECK(l1.sucrose_mol + r1.sucrose_mol == doctest::Approx(l0.sucrose_mol).epsilon(1e-12));
	CHECK(std::fabs(l1.water_mol - l0.water_mol) < 1e-9); // (no water moves)
}

TEST_CASE("a membrane's own solute drives the water at its own reflection (Stage 882)") {
	// the first step's water across, sucrose at sigma 0.163 against the same at 1: their ratio is 0.163
	const double moved[2] = { [] {
								  Riser t = tube(membrane(1e-11, 0.163, 0.0), 25.0, 2.5e-4, 25.0, 0.0);
								  const Side r0 = side_of(t, t.right);
								  t.sim->step();
								  return side_of(t, t.right).water_mol - r0.water_mol;
							  }(),
		[] {
			Riser t = tube(membrane(1e-11, 1.0, 0.0), 25.0, 2.5e-4, 25.0, 0.0);
			const Side r0 = side_of(t, t.right);
			t.sim->step();
			return side_of(t, t.right).water_mol - r0.water_mol;
		}() };
	REQUIRE(moved[1] < 0.0); // (water runs to the sucrose: out of the right)
	CHECK(moved[0] / moved[1] == doctest::Approx(0.163).epsilon(0.01));
}

TEST_CASE("a membrane's own solutes drive the water each by its own difference across, with its sign: a leaky one on one side takes its reflection's share from a held one's draw on the other (Stage 1463)") {
	// sucrose held whole (sigma 1) in the right, 10 mol/m^3; hydrogen peroxide at sigma 0.1 in the left. Kedem and
	// Katchalsky's J_v = L_p (dp - sum sigma_i dpi_i): the sucrose's 10 less a tenth of the peroxide's, so of what the
	// sucrose alone draws to itself, 0.9 against 10 mol/m^3 of peroxide, 0.8 against 20 (twice the sucrose's own
	// strength: the water still runs to the sucrose) and 0.4 against 60. Every invariant holds on the step.
	const auto drawn = [](double peroxide_mol) {
		CellMeta::Divider d = membrane(1e-11, 1.0, 0.0);
		d.solutes.push_back(CellMeta::Divider::Solute{ builtin::hydrogen_peroxide_aq.index, 0.1, 0.0 });
		Riser t = tube(d, 25.0, 0.0, 25.0, 2.5e-4, builtin::hydrogen_peroxide_aq, peroxide_mol);
		const Side r0 = side_of(t, t.right);
		run(t, 1);
		return side_of(t, t.right).water_mol - r0.water_mol;
	};
	const double alone = drawn(0.0);
	REQUIRE(alone > 0.0); // (water runs to the sucrose: into the right)
	const double against[3][2] = { { 2.5e-4, 0.9 }, { 5e-4, 0.8 }, { 1.5e-3, 0.4 } }; // the peroxide, mol in the left's 25 mL; the law's share
	for (const auto &row : against) {
		CAPTURE(row[0]);
		CHECK(drawn(row[0]) / alone == doctest::Approx(row[1]).epsilon(0.02));
	}
}

TEST_CASE("a membrane's own solute carried with the water up its own difference: the world's entropy never falls, whatever the two sides' strengths (Stage 1463)") {
	// sucrose at Visking's sigma (0.163) on both sides, the left's twice, ten, a hundred and a thousand times the right's,
	// with no permeability of its own: the water runs to the left and carries the right's sucrose with it, up its
	// difference. Every invariant holds at every step (T2: what the water's fall makes pays for it).
	// And over the whole run: T2 lets a step fall by 1e-9 J/K (its sums' rounding); the 200 s together may fall by no
	// more than that once (carried at the two sides' mean, the tenfold tube lost some 5e-10 J/K a second by hand: the
	// water's drop makes L_p sigma dpi^2, the sucrose's climb takes (1 - sigma) c_mean / c_logmean of dpi's, 1.18 times)
	for (const double share : { 0.5, 0.1, 0.01, 0.001 }) {
		CAPTURE(share);
		Riser t = tube(membrane(1e-11, 0.163, 0.0), 25.0, 2.5e-4, 25.0, 2.5e-4 * share);
		double fell = 0.0;
		for (int s = 0; s < 20; ++s) {
			t.sim->set_checking(true);
			const StepTrace trace = t.sim->step();
			const Violations v = check_all(builtin_species(), trace, {});
			REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << (v.empty() ? std::string() : v.front()));
			fell -= entropy_change(builtin_species(), trace);
		}
		MESSAGE("the left's sucrose " << 1.0 / share << " times the right's: over 200 s the world's entropy rose by " << -fell << " J/K");
		CHECK(fell <= 1e-9);
	}
}

TEST_CASE("a membrane's own solute with no crossing of its own is carried at the upstream side's strength, 1 - its reflection of it (Stage 1463)") {
	// sucrose at sigma 0.163 and no permeability, the left's ten times the right's: the water runs to the left out of the
	// right, and what it carries is the right's own solution less what the membrane turns back: for each mole of water
	// 0.837 of the right's sucrose to its water (the sucrose's own volume, 0.2 % of the right's, within the limit: 2 %).
	// At the two sides' mean it carried 5.5 times that, more sucrose to its water than the side it left holds
	Riser t = tube(membrane(1e-11, 0.163, 0.0), 25.0, 2.5e-4, 25.0, 2.5e-5);
	const Side r0 = side_of(t, t.right);
	run(t, 1);
	const Side r1 = side_of(t, t.right);
	REQUIRE(r1.water_mol < r0.water_mol);
	CHECK((r0.sucrose_mol - r1.sucrose_mol) / (r0.water_mol - r1.water_mol) == doctest::Approx(0.837 * r0.sucrose_mol / r0.water_mol).epsilon(0.02));
}

TEST_CASE("a membrane's own solute at no reflection is carried with the water: a solution runs across as a whole (Stage 882)") {
	// the same sucrose solution both sides, the left's taller; sigma 0, no permeability of its own: what runs across is the
	// solution itself, so the two stay alike as the levels meet
	Riser t = tube(membrane(1e-9, 0.0, 0.0), 35.0, 3.5e-4, 15.0, 1.5e-4);
	run(t, 2000);
	const Side l = side_of(t, t.left), r = side_of(t, t.right);
	CHECK(l.m3 == doctest::Approx(r.m3).epsilon(0.02));
	CHECK(l.sucrose_mol / l.water_mol == doctest::Approx(r.sucrose_mol / r.water_mol).epsilon(0.01));
}

TEST_CASE("a membrane's own solute leaks: the osmotic rise comes and goes, and every invariant holds (Stage 882)") {
	// 1 mM sucrose at Visking's sigma and P_s (0.163, about 1e-6 m/s) in the left, its L_p a hundred times Visking's (so its levels come back within
	// the test's hours, as the sucrose's spreading does): water runs
	// in first, then the sucrose comes to either side alike and the levels with it
	Riser t = tube(membrane(3.2e-10, 0.163, 9.7e-7), 25.0, 2.5e-5, 25.0, 0.0);
	double most = 0.0;
	for (int k = 0; k < 60; ++k) {
		run(t, 100);
		const Side l = side_of(t, t.left), r = side_of(t, t.right);
		most = std::max(most, l.m3 - r.m3);
	}
	const Side l = side_of(t, t.left), r = side_of(t, t.right);
	CHECK(most > 1e-8); // (it rose: by more than 0.01 mL)
	CHECK(l.m3 - r.m3 < 0.2 * most); // (and fell back)
	CHECK(l.sucrose_mol / l.water_mol == doctest::Approx(r.sucrose_mol / r.water_mol).epsilon(0.05));
}

TEST_CASE("a membrane's own solutes: each once, its reflection a share, its permeability not below nought, on a membrane alone (Stage 882)") {
	Riser t = tube(membrane(1e-11, 0.5, 1e-6), 25.0, 0.0, 25.0, 0.0);
	const auto refused = [&](CellMeta::Divider d) { return t.sim->set_divider(t.top, d) == Refusal::BadValue; };
	CellMeta::Divider twice = membrane(1e-11, 0.5, 1e-6);
	twice.solutes.push_back(twice.solutes.front());
	CHECK(refused(twice));
	CHECK(refused(membrane(1e-11, 1.5, 1e-6)));
	CHECK(refused(membrane(1e-11, 0.5, -1.0)));
	CHECK(refused(membrane(0.0, 0.5, 1e-6))); // (solutes of its own on no membrane)
	CHECK(t.sim->set_divider(t.top, membrane(1e-11, 0.2, 2e-6)) == Refusal::None);
}

namespace {

// every quantum of a tube's cells and its energy, folded into one number (FNV-1a over them in order)
uint64_t folded(const Riser &t) {
	uint64_t h = 1469598103934665603ull;
	const auto fold = [&](int64_t v) {
		for (int k = 0; k < 8; ++k) {
			h ^= static_cast<uint64_t>(v >> (8 * k)) & 0xffu;
			h *= 1099511628211ull;
		}
	};
	for (const std::vector<CellId> *side : { &t.left, &t.right }) {
		for (const CellId c : *side) {
			const CellState &s = t.sim->world().snapshot_cell(c);
			// (Stage 1307) each amount under its species' id, in the ids' order: a new species in the table moves neither
			std::vector<std::pair<std::string, int64_t>> held;
			s.amount.each([&](size_t k, int64_t n) {
				held.emplace_back(builtin_species().species(SpeciesId{ static_cast<int32_t>(k) }).id, n);
			});
			std::sort(held.begin(), held.end());
			for (const auto &[id, n] : held) {
				for (const char letter : id) {
					fold(static_cast<int64_t>(letter));
				}
				fold(n);
			}
			fold(s.energy);
		}
	}
	return h;
}

} // namespace

TEST_CASE("a membrane's crossing, pinned: a split vessel's every quantum after 400 steps, BW30's and Visking's kinds (Stage 900)") {
	// (Stage 900) held while the crossing is moved out of sideways into its own routines: the split vessel's bits the same
	CellMeta::Divider held_back;
	held_back.thickness = 2e-7;
	held_back.formation = 128000.0;
	held_back.conductivity = 0.6;
	held_back.water_permeability = 1e-10;
	Riser a = tube(held_back, 25.0, 2.5e-4, 20.0, 0.0);
	run(a, 400, 400);
	Riser b = tube(membrane(3.2e-10, 0.163, 9.7e-7), 25.0, 2.5e-4, 20.0, 0.0);
	run(b, 400, 400);
	Riser c = tube(membrane(1e-9, 0.0, 0.0), 35.0, 3.5e-4, 15.0, 1.5e-4);
	run(c, 400, 400);
	MESSAGE("pinned: " << folded(a) << " " << folded(b) << " " << folded(c));
	// (main at 8439e7232, Stage 850's neutral activities in: the same bits with and without this stage's membrane.cpp, run 2026-12-23)
	// (Stage 1307: by the species' ids, no longer their places in the table; read alike on main's table and on three stages' with
	// species added, where the three numbers by place, 1676811..., 799383... and 1380087..., still held on main's)
	CHECK(folded(a) == 7955602694360152168ull);
	// (Stage 1463, docs/TDD_1463_MEMBRANE_SIGNS.md §5) b and c pinned again, a's bits the same (a membrane that holds all
	// carries nothing). b, Visking's sucrose at its reflection 0.163: carried at the upstream side's strength and no longer
	// the two sides' mean, the right ends with 3.641895e-5 mol of the sugar (3.490197e-5 before, 1.5e-6 mol more crossed)
	// and 0.805188995 mol of water (0.800108966: 0.0051 mol less drawn to the strong side). c, a membrane with no list that
	// holds nothing: its crossing sugar is carried now (2.1e-8 mol, a ten-thousandth of the right's; water 1.2e-7 mol).
	// The same numbers on the Mac and on Linux's runners (run 51852447447). Before: 1300218545333918446 and
	// 14121148713665144103
	CHECK(folded(b) == 13157156174101071333ull);
	CHECK(folded(c) == 2690774666373104573ull);
}
