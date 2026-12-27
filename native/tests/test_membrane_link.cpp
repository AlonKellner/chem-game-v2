// A membrane between two vessels (GAME_SPEC §6 "A membrane between two vessels", Stage 900): a narrow vessel whose mouth
// is a membrane stands with its mouth in a beaker's water, sucrose inside. Water crosses by its chemical potential, its
// dp the inner's head over its membrane less the beaker's over the mouth's height: at rest the inner stands over the
// beaker by its osmotic pressure (sigma 1), a leaking solute's rise comes and goes (Visking's terms), and with the knob
// M13 off the levels come level. CL3 holds the link's structure. Every invariant holds.
#include "tables.hpp"
#include "../core/src/membrane.hpp"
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
constexpr double KELVIN = 298.15;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Osmometer {
	CellId outer, inner;
	std::vector<CellId> outer_layers, inner_layers;
	double outer_area = 0.0, inner_area = 0.0, mouth = 0.0;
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

// an open vessel of a radius and a height, air in it, its column of layers
CellId vessel(World::Builder &b, CellId air, const std::string &name, double radius, double tall, std::vector<CellId> &layers) {
	const double whole = PI * radius * radius * tall;
	const CellId top = b.add_rigid_cell(name, whole);
	b.add_edge(top, air, PHASES_GAS);
	b.set_amount(top, builtin::glass, amount_of(20.0 / 60.08));
	const double n = P_ATMOSPHERE * whole / (GAS_CONSTANT * KELVIN);
	b.set_amount(top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(top, KELVIN);
	layers = chain(b, top, name, 4);
	b.set_column(top, PI * radius * radius);
	return top;
}

// a beaker (radius 4 cm, `outer_ml` of water) and a tube (radius `inner_r`, 0.5 m tall, `inner_ml` of water with
// `sucrose` mol) whose floor is a membrane `mouth` m over the beaker's floor
Osmometer osmometer(double outer_ml, double inner_r, double inner_ml, double sucrose, double mouth) {
	World::Builder b(builtin_species());
	Osmometer out;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	out.outer = vessel(b, air, "beaker", 0.04, 0.12, out.outer_layers);
	out.inner = vessel(b, air, "tube", inner_r, 0.5, out.inner_layers);
	out.outer_area = PI * 0.04 * 0.04;
	out.inner_area = PI * inner_r * inner_r;
	out.mouth = mouth;
	b.set_amount(out.outer_layers[0], builtin::water, amount_of(outer_ml / 18.015)).set_temperature(out.outer_layers[0], KELVIN);
	b.set_amount(out.inner_layers[0], builtin::water, amount_of(inner_ml / 18.015)).set_temperature(out.inner_layers[0], KELVIN);
	if (sucrose > 0.0) {
		b.set_amount(out.inner_layers[0], builtin::sucrose_aq, amount_of(sucrose));
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>{});
	out.sim->set_checking(false);
	out.sim->set_step_seconds(10.0);
	return out;
}

void tie(Osmometer &o, const CellMeta::Divider &membrane) {
	REQUIRE(o.sim->tie_mouth(o.inner, o.outer, o.mouth, o.inner_area, membrane) == Refusal::None);
}

void run(Osmometer &o, int steps, int check_every = 50) {
	for (int s = 0; s < steps; ++s) {
		o.sim->set_checking(s % check_every == 0);
		const StepTrace trace = o.sim->step();
		if (s % check_every == 0) {
			const Violations v = check_all(builtin_species(), trace, {});
			REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << (v.empty() ? std::string() : v.front()));
		}
	}
}

// a column's liquid: its volume, its mass, its water and sucrose, and its lowest wet cell
struct Liquid {
	double m3 = 0.0, kg = 0.0, water_mol = 0.0, sucrose_mol = 0.0;
	CellId lowest;
};
Liquid liquid_of(const Osmometer &o, CellId top, const std::vector<CellId> &layers) {
	const SpeciesTable &table = builtin_species();
	Liquid out;
	std::vector<CellId> cells{ top };
	cells.insert(cells.end(), layers.begin(), layers.end());
	for (const CellId c : cells) {
		const CellState &s = o.sim->world().snapshot_cell(c);
		const double m3 = cell_liquid_volume(table, s, KELVIN, true);
		if (!(m3 > 0.0)) {
			continue;
		}
		const double w = static_cast<double>(s.amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM;
		const double su = static_cast<double>(s.amount[static_cast<size_t>(builtin::sucrose_aq.index)]) * MOL_PER_QUANTUM;
		out.m3 += m3;
		out.water_mol += w;
		out.sucrose_mol += su;
		out.kg += w * static_cast<double>(table.molar_mass_ug(builtin::water)) * 1e-9 + su * static_cast<double>(table.molar_mass_ug(builtin::sucrose_aq)) * 1e-9;
		out.lowest = c;
	}
	return out;
}

// the inner's surface over the beaker's, m (each a cylinder over its own floor, the inner's at the mouth)
double rise(const Osmometer &o) {
	const Liquid in = liquid_of(o, o.inner, o.inner_layers), out = liquid_of(o, o.outer, o.outer_layers);
	return o.mouth + in.m3 / o.inner_area - out.m3 / o.outer_area;
}

CellMeta::Divider membrane_of(double water_permeability) {
	CellMeta::Divider d;
	d.thickness = 2e-7;
	d.formation = 128000.0;
	d.conductivity = 0.6;
	d.water_permeability = water_permeability;
	return d;
}

} // namespace

TEST_CASE("a membrane between two vessels: at rest the inner's head over the beaker's at the mouth is its osmotic pressure, every invariant holds (Stage 900)") {
	// 1 mM sucrose in a 1 cm tube, its mouth 3 cm up in a beaker of 250 mL; the membrane holds sucrose back (sigma 1)
	Osmometer o = osmometer(250.0, 0.005, 2.0, 2e-6, 0.03);
	CellMeta::Divider d = membrane_of(1e-6);
	d.holds_above_g = 100.0;
	tie(o, d);
	const Liquid in0 = liquid_of(o, o.inner, o.inner_layers), out0 = liquid_of(o, o.outer, o.outer_layers);
	const double rise0 = rise(o);
	run(o, 1500);
	const SpeciesTable &table = builtin_species();
	const Liquid in = liquid_of(o, o.inner, o.inner_layers), out = liquid_of(o, o.outer, o.outer_layers);
	CHECK(rise(o) > rise0 + 0.05); // (water ran in: the tube rose)
	CHECK(in.sucrose_mol == doctest::Approx(in0.sucrose_mol).epsilon(1e-12)); // (held)
	CHECK(in.water_mol + out.water_mol == doctest::Approx(in0.water_mol + out0.water_mol).epsilon(1e-12));
	// the heads at the mouth, each by its own liquid's density: the inner's over its floor, the beaker's over the mouth
	const double g = o.sim->world().meta(o.outer).field;
	const double head_in = in.kg / in.m3 * g * in.m3 / o.inner_area, head_out = out.kg / out.m3 * g * (out.m3 / o.outer_area - o.mouth);
	const double v_w = molar_volume_at(table, table.species(builtin::water), KELVIN);
	const double a_in = activity(table, o.sim->world().snapshot_cell(in.lowest), builtin::water), a_out = activity(table, o.sim->world().snapshot_cell(out.lowest), builtin::water);
	const double osmotic = GAS_CONSTANT * KELVIN / v_w * (std::log(a_out) - std::log(a_in));
	MESSAGE("heads " << head_in << " " << head_out << " osmotic " << osmotic << " rise " << rise(o));
	REQUIRE(osmotic > 0.0);
	CHECK(head_in - head_out == doctest::Approx(osmotic).epsilon(0.02));
}

TEST_CASE("a membrane between two vessels: Visking's sucrose draws water in, then leaks and the rise falls back (Stage 900)") {
	// a 1 cm tube, 1 mM sucrose, its surface level with the beaker's; sucrose at Visking's sigma and P_s, its L_p raised
	Osmometer o = osmometer(250.0, 0.01, 0.02 * PI * 0.01 * 0.01 * 1e6, 6.28e-6, 0.03);
	o.sim->set_step_seconds(20.0);
	CellMeta::Divider d = membrane_of(1e-7);
	d.thickness = 5e-5;
	d.formation = 7.6;
	d.solutes.push_back(CellMeta::Divider::Solute{ builtin::sucrose_aq.index, 0.163, 9.7e-7 });
	tie(o, d);
	const double rise0 = rise(o);
	const Liquid in0 = liquid_of(o, o.inner, o.inner_layers), out0 = liquid_of(o, o.outer, o.outer_layers);
	double most = 0.0;
	for (int k = 0; k < 80; ++k) {
		run(o, 100);
		most = std::max(most, rise(o) - rise0);
	}
	const Liquid in = liquid_of(o, o.inner, o.inner_layers), out = liquid_of(o, o.outer, o.outer_layers);
	MESSAGE("most " << most << " now " << rise(o) - rise0 << " sucrose in " << in.sucrose_mol << " out " << out.sucrose_mol);
	CHECK(most > 1e-3); // (it rose by more than a millimetre)
	CHECK(rise(o) - rise0 < 0.3 * most); // (and fell back)
	CHECK(out.sucrose_mol > 0.5 * in0.sucrose_mol); // (the sucrose leaked)
	CHECK(in.sucrose_mol + out.sucrose_mol == doctest::Approx(in0.sucrose_mol + out0.sucrose_mol).epsilon(1e-12));
}

TEST_CASE("a membrane between two vessels: off (the knob M13), the solution crosses by its heads alone and the levels come level (Stage 900)") {
	// sucrose behind it draws nothing (no reflection: the solution runs across whole): the tube, standing 5 cm over the
	// beaker, falls to its level
	Osmometer o = osmometer(250.0, 0.005, 6.0, 6e-6, 0.03);
	CellMeta::Divider d = membrane_of(1e-6);
	d.holds_above_g = 100.0;
	tie(o, d);
	REQUIRE(o.sim->world().set_ideal(o.inner, ideal_bit(Ideal::Osmosis)) == Refusal::None);
	REQUIRE(rise(o) > 0.02);
	run(o, 600);
	CHECK(std::fabs(rise(o)) < 1e-3);
}

TEST_CASE("a membrane between two vessels: refused on one vessel, on a split vessel, at a bad area or height, and a linked vessel is not split (Stage 900)") {
	Osmometer o = osmometer(250.0, 0.005, 2.0, 2e-6, 0.03);
	CellMeta::Divider d = membrane_of(1e-6);
	CHECK(o.sim->tie_mouth(o.inner, o.inner, 0.03, o.inner_area, d) == Refusal::SameCell);
	CHECK(o.sim->tie_mouth(o.inner, o.outer, 0.03, 0.0, d) == Refusal::BadValue);
	CHECK(o.sim->tie_mouth(o.inner, o.outer, 0.03, -1.0, d) == Refusal::BadValue);
	CHECK(o.sim->tie_mouth(o.inner, o.outer, 0.5, o.inner_area, d) == Refusal::BadValue); // (over the beaker's height)
	CHECK(o.sim->tie_mouth(o.inner, o.outer, 0.03, o.inner_area, membrane_of(0.0)) == Refusal::BadValue); // (no membrane)
	CHECK(o.sim->tie_mouth(o.inner, o.inner_layers[0], 0.03, o.inner_area, d) == Refusal::BadValue); // (into a layer)
	{
		Osmometer s = osmometer(250.0, 0.005, 2.0, 2e-6, 0.03);
		REQUIRE(s.sim->split_vessel(s.outer, 0.5, true) == Refusal::None);
		CHECK(s.sim->tie_mouth(s.inner, s.outer, 0.03, s.inner_area, d) == Refusal::BadValue);
	}
	REQUIRE(o.sim->tie_mouth(o.inner, o.outer, 0.03, o.inner_area, d) == Refusal::None);
	CHECK(o.sim->tie_mouth(o.outer, o.inner, 0.03, o.inner_area, d) == Refusal::BadValue); // (back into its own inner)
	CHECK(o.sim->split_vessel(o.outer, 0.5) == Refusal::BadValue);
	CHECK(o.sim->split_vessel(o.inner, 0.5) == Refusal::BadValue);
	// every cell of the one joined to every cell of the other; untied, every edge closed
	size_t open = 0;
	for (const Edge &e : o.sim->world().edges()) {
		open += e.open && e.membrane ? 1 : 0;
	}
	CHECK(open == 25);
	REQUIRE(o.sim->untie_mouth(o.inner) == Refusal::None);
	open = 0;
	for (const Edge &e : o.sim->world().edges()) {
		open += e.open && e.membrane ? 1 : 0;
	}
	CHECK(open == 0);
	CHECK(o.sim->world().meta(o.inner).mouth.into == -1);
	CHECK(o.sim->untie_mouth(o.inner) == Refusal::BadValue);
}

TEST_CASE("CL3: a membrane edge within one vessel, to a third vessel, left open after an untie, or a mouth of no area fires it (Stage 900)") {
	Osmometer o = osmometer(250.0, 0.005, 2.0, 2e-6, 0.03);
	CellMeta::Divider d = membrane_of(1e-6);
	d.holds_above_g = 100.0;
	tie(o, d);
	o.sim->set_checking(true);
	const StepTrace good = o.sim->step();
	const SpeciesTable &table = builtin_species();
	REQUIRE(check_CL3(table, good).empty());
	const auto membrane_edge = [](CellId a, CellId b) {
		Edge e{ a, b, PHASES_LIQUID, true, 0.0 };
		e.membrane = true;
		return e;
	};
	StepTrace within = good;
	within.edges.push_back(membrane_edge(o.inner_layers[0], o.inner_layers[1]));
	CHECK_FALSE(check_CL3(table, within).empty());
	StepTrace third = good;
	third.edges.push_back(membrane_edge(o.inner_layers[0], CellId{ 0 })); // (the room's air)
	CHECK_FALSE(check_CL3(table, third).empty());
	StepTrace untied = good;
	untied.meta[static_cast<size_t>(o.inner.index)].mouth = CellMeta::Mouth{};
	CHECK_FALSE(check_CL3(table, untied).empty());
	StepTrace no_area = good;
	no_area.meta[static_cast<size_t>(o.inner.index)].mouth.area = 0.0;
	CHECK_FALSE(check_CL3(table, no_area).empty());
	StepTrace column = good;
	for (Edge &e : column.edges) {
		if (e.open && e.membrane) {
			e.column = true;
			break;
		}
	}
	CHECK_FALSE(check_CL3(table, column).empty());
}

TEST_CASE("Spiegler and Kedem's share of a carried solute at the upstream side's strength: a half where its own crossing outruns the water, all where the water outruns it (Stage 1463)") {
	// w = 1 / (1 - e^-Pe) - 1 / Pe, by hand: 1/2 at nought, 0.5819767 at 1, 0.9000454 at 10, 1 without end
	CHECK(membrane::upstream_share(0.0) == doctest::Approx(0.5).epsilon(1e-12));
	CHECK(membrane::upstream_share(1e-6) == doctest::Approx(0.5 + 1e-6 / 12.0).epsilon(1e-12));
	CHECK(membrane::upstream_share(1.0) == doctest::Approx(0.5819767069).epsilon(1e-9));
	CHECK(membrane::upstream_share(10.0) == doctest::Approx(0.9000454020).epsilon(1e-9));
	CHECK(membrane::upstream_share(HUGE_VAL) == 1.0);
	for (double pe = 1e-5; pe < 1e3; pe *= 1.7) { // (it only rises, a half to one)
		CHECK(membrane::upstream_share(pe * 1.7) >= membrane::upstream_share(pe));
		CHECK(membrane::upstream_share(pe) > 0.5);
		CHECK(membrane::upstream_share(pe) <= 1.0);
	}
}
