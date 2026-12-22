// A membrane between a split vessel's sides (GAME_SPEC §6 "A membrane", Stage 785): water crosses it by its chemical
// potential (Kedem and Katchalsky's J_v = L_p (dP - sigma dPi), as an affinity), the levels on either side free; what is
// heavier than its cut-off is held back. Water runs to the side with sucrose until the head it stands to is its osmotic
// pressure; a salt that crosses comes to either side alike and gives the water back; off (the knob M12), it is a porous
// divider. Every invariant holds.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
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

// a tall tube split down its middle by a membrane: 25 mL of water each side, `left` dissolved in the left's
Riser tube(const CellMeta::Divider &membrane, const std::vector<SpeciesAmount> &left) {
	World::Builder b(builtin_species());
	Riser out;
	const double whole = PI * RADIUS * RADIUS * TALL;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	out.top = b.add_rigid_cell("tube", whole);
	b.add_edge(out.top, air, PHASES_GAS); // (open to the room's air)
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
	const double water = 25.0 / 18.015;
	b.set_amount(out.left[0], builtin::water, amount_of(water)).set_temperature(out.left[0], KELVIN);
	for (const SpeciesAmount &m : left) {
		b.set_amount(out.left[0], m.species, m.amount);
	}
	b.set_amount(out.right[0], builtin::water, amount_of(water)).set_temperature(out.right[0], KELVIN);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>{});
	out.sim->set_checking(false);
	out.sim->set_step_seconds(10.0);
	return out;
}

// a side's liquid, m^3, and its water's activity (its first liquid layer's: one layer, the side being one solution)
struct Side {
	double m3 = 0.0, ln_a = 0.0, kg_m3 = 0.0;
};
Side side_of(const Riser &t, const std::vector<CellId> &cells) {
	const SpeciesTable &table = builtin_species();
	Side out;
	double kg = 0.0;
	for (const CellId c : cells) {
		const CellState &s = t.sim->world().snapshot_cell(c);
		const double v = cell_liquid_volume(table, s, KELVIN, true);
		if (v > 0.0) {
			out.ln_a = out.m3 == 0.0 ? std::log(activity(table, s, builtin::water)) : out.ln_a;
			out.m3 += v;
			double rho = 0.0;
			REQUIRE(liquid_density(table, s, KELVIN, rho));
			kg += rho * v;
		}
	}
	out.kg_m3 = out.m3 > 0.0 ? kg / out.m3 : 0.0;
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

CellMeta::Divider membrane(double permeability, double holds_above_g) {
	CellMeta::Divider d;
	d.thickness = 1e-4;
	d.formation = 3.0;
	d.conductivity = 0.5;
	d.water_permeability = permeability;
	d.holds_above_g = holds_above_g;
	return d;
}

} // namespace

TEST_CASE("a membrane: water runs to the sucrose until its head is its osmotic pressure (Stage 785)") {
	// 10 umol of sucrose in 25 g of water: about 1 kPa, a head of about 10 cm. A permeability far above a real one's, so
	// it comes in some hours
	Riser t = tube(membrane(1e-9, 100.0), { SpeciesAmount{ builtin::sucrose_aq, amount_of(1e-5) } });
	const Side l0 = side_of(t, t.left), r0 = side_of(t, t.right);
	run(t, 3000);
	const Side l = side_of(t, t.left), r = side_of(t, t.right);
	const double across = 0.5 * PI * RADIUS * RADIUS; // each side's
	const double head = (l.m3 - r.m3) / across;
	CHECK(l.m3 > l0.m3);
	CHECK(r.m3 < r0.m3);
	CHECK(head > 0.05);
	// at rest: its head's pressure is the difference of its water's potential, RT / V_w ln(a_right / a_left)
	const double v_w = molar_volume_at(builtin_species(), builtin_species().species(builtin::water), KELVIN);
	const double osmotic = GAS_CONSTANT * KELVIN / v_w * (r.ln_a - l.ln_a);
	const double rho = 0.5 * (l.kg_m3 + r.kg_m3);
	CHECK(rho * STANDARD_GRAVITY * head == doctest::Approx(osmotic).epsilon(0.02));
	// and the sucrose stayed where it was (held: 342 g/mol over the cut-off's 100)
	Amount sugar{};
	for (const CellId c : t.right) {
		sugar.quanta += t.sim->world().snapshot_cell(c).amount[static_cast<size_t>(builtin::sucrose_aq.index)];
	}
	CHECK(sugar.quanta == 0);
}

TEST_CASE("a membrane: however permeable, its water comes to rest without passing its potential (Stage 785)") {
	Riser t = tube(membrane(1e-3, 100.0), { SpeciesAmount{ builtin::sucrose_aq, amount_of(1e-5) } });
	double last = 0.0;
	int turned = 0;
	for (int s = 0; s < 400; ++s) {
		run(t, 1, 1);
		const Side l = side_of(t, t.left), r = side_of(t, t.right);
		const double head = l.m3 - r.m3;
		turned += head < last - 1e-12 ? 1 : 0; // (it rises to rest, never past it and back)
		last = head;
	}
	CHECK(turned == 0);
	CHECK(last > 0.0);
}

TEST_CASE("a membrane: a salt that crosses it comes to either side alike, and the levels with it (Stage 785)") {
	// sodium chloride crosses (under the cut-off): water first runs to it, then back as the salt spreads
	Riser t = tube(membrane(1e-9, 100.0), { SpeciesAmount{ builtin::sodium_ion, amount_of(5e-6) }, SpeciesAmount{ builtin::chloride_ion, amount_of(5e-6) } });
	run(t, 200);
	const Side l1 = side_of(t, t.left), r1 = side_of(t, t.right);
	CHECK(l1.m3 > r1.m3);
	run(t, 20000, 500);
	const Side l2 = side_of(t, t.left), r2 = side_of(t, t.right);
	CHECK(l2.m3 - r2.m3 < 0.5 * (l1.m3 - r1.m3));
}

TEST_CASE("a membrane: off (the knob M12), no water crosses it by its potential, and it is a porous divider (Stage 785)") {
	Riser t = tube(membrane(1e-9, 100.0), { SpeciesAmount{ builtin::sucrose_aq, amount_of(1e-5) } });
	REQUIRE(t.sim->world().set_ideal(t.top, ideal_bit(Ideal::Osmosis)) == Refusal::None);
	run(t, 300);
	const Side l = side_of(t, t.left), r = side_of(t, t.right);
	CHECK(std::fabs(l.m3 - r.m3) < 1e-8);
}
