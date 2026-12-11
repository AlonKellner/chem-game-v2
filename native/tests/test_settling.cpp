// A settling suspension in a column (GAME_SPEC §6, A settling suspension; Stage 316): its solids' share by volume
// moves down the column's layers by Kynch's conservation law, Godunov's flux of phi v(phi), the column's law given by
// whoever holds what its solids are (CellMeta::settling).
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Bench {
	CellId top;
	std::unique_ptr<Simulation> sim;
};

// a beaker of 100 g of water at 20 C with `oxide_mol` of copper oxide through it (as a billion grains), a column of 7
// layers to grow from
Bench beaker(double oxide_mol) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Bench out;
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	b.set_amount(out.top, builtin::water, amount_of(100.0 / 18.015)).set_temperature(out.top, 293.15);
	b.set_amount(out.top, builtin::copper_oxide, amount_of(oxide_mol));
	b.set_particles(out.top, builtin::copper_oxide, 1000000000); // (a powder's grains: a suspension, not a lump)
	CellId over = out.top;
	for (int i = 0; i < 7; ++i) {
		const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		over = layer;
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	out.sim->set_step_seconds(0.5);
	return out;
}

std::vector<Reaction> equilibria() {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			out.push_back(r);
		}
	}
	return out;
}

void run(Bench &b, double seconds) {
	const std::vector<Reaction> eq = equilibria();
	for (double t = 0.0; t < seconds - 1e-9; t += b.sim->step_seconds()) {
		const StepTrace trace = b.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
}

// the column's cells from its top down
std::vector<CellId> cells(const Bench &b) {
	std::vector<CellId> out{ b.top };
	for (CellId at = b.top;;) {
		CellId next{};
		for (const Edge &e : b.sim->world().edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		if (next.index < 0) {
			return out;
		}
		out.push_back(next);
		at = next;
	}
}

// each layer of the column holding liquid, from the floor up: its bottom and top heights (m) and its solids' share
struct Slice {
	double bottom, top, phi, oxide_mol;
};
std::vector<Slice> profile(const Bench &b) {
	const SpeciesTable &table = builtin_species();
	const double area = b.sim->world().meta(b.top).column_area;
	const std::vector<CellId> cs = cells(b);
	std::vector<Slice> out;
	double z = 0.0;
	for (size_t k = cs.size(); k-- > 0;) {
		const CellState &c = b.sim->world().snapshot_cell(cs[k]);
		double liquid = 0.0, solid = 0.0;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			const double v = static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
			if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
				liquid += v;
			} else if (c.amount[s] > 0 && !d.wall && d.phase == Phase::Solid) {
				solid += v;
			}
		}
		if (!(liquid > 0.0)) {
			continue;
		}
		const double h = (liquid + solid) / area;
		out.push_back(Slice{ z, z + h, solid / (liquid + solid), static_cast<double>(c.amount[static_cast<size_t>(builtin::copper_oxide.index)]) * MOL_PER_QUANTUM });
		z += h;
	}
	return out;
}

// where the suspension's top stands: the height at which, from the surface down, half its share `phi0` is first met
// (interpolated within the layer that crosses it)
double front(const std::vector<Slice> &p, double phi0) {
	for (size_t k = p.size(); k-- > 0;) {
		if (p[k].phi >= 0.5 * phi0) {
			return p[k].top;
		}
	}
	return 0.0;
}

double oxide(const std::vector<Slice> &p) {
	double out = 0.0;
	for (const Slice &s : p) {
		out += s.oxide_mol;
	}
	return out;
}

// all the column's copper oxide, in whatever cell
double all_oxide(const Bench &b) {
	double out = 0.0;
	for (const CellId c : cells(b)) {
		out += static_cast<double>(b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(builtin::copper_oxide.index)]) * MOL_PER_QUANTUM;
	}
	return out;
}

std::array<double, SETTLING_POINTS> law(double v0, double n) {
	std::array<double, SETTLING_POINTS> out{};
	for (size_t k = 0; k < SETTLING_POINTS; ++k) {
		out[k] = v0 * std::pow(std::max(1.0 - settling_share(k) / SETTLING_MOST, 0.0), n);
	}
	return out;
}

} // namespace

TEST_CASE("settling: a suspension's top sinks at its law's speed through the column's layers, its solids kept, its sludge no fuller than the most (Stage 316)") {
	// 0.02 mol of copper oxide (0.25 mL) through 100 mL of water: phi0 0.0025; a law of 0.5 mm/s, all but uncrowded
	Bench b = beaker(0.02);
	const std::array<double, SETTLING_POINTS> v = law(0.5e-3, 1.0);
	REQUIRE(b.sim->world().set_settling(b.top, v) == Refusal::None);
	const std::vector<Slice> start = profile(b);
	REQUIRE(!start.empty());
	const double depth = start.back().top, phi0 = start.back().phi, total = all_oxide(b);
	MESSAGE("depth " << depth * 1e3 << " mm, phi0 " << phi0);
	// the front of a suspension of phi0 sinks at v(phi0) (Kynch); the column resolves it to a sixteenth of the depth
	const double expected_speed = 0.5e-3 * (1.0 - phi0 / SETTLING_MOST);
	for (const double t : { 10.0, 20.0, 30.0 }) {
		run(b, 10.0);
		const std::vector<Slice> p = profile(b);
		const double at = front(p, phi0);
		MESSAGE(t << " s: " << p.size() << " layers, the front at " << at * 1e3 << " mm (Kynch's " << (depth - expected_speed * t) * 1e3 << ")");
		CHECK(std::fabs(at - (depth - expected_speed * t)) < depth / 8.0);
		CHECK(all_oxide(b) == doctest::Approx(total).epsilon(1e-6)); // (a trace dissolves; the invariants hold every element to the quantum each step)
		for (const Slice &s : p) {
			CHECK(s.phi <= SETTLING_MOST * (1.0 + 1e-9));
		}
	}
	// settled: every solid in a sludge at the floor, clear liquid over it
	run(b, 120.0);
	const std::vector<Slice> p = profile(b);
	double over = 0.0;
	for (const Slice &s : p) {
		if (s.bottom > 0.25 * depth) {
			over += s.oxide_mol;
		}
	}
	MESSAGE("settled: " << over / total << " of it over a quarter of the depth; " << p.size() << " layers");
	CHECK(over / total < 1e-3);
	CHECK(all_oxide(b) == doctest::Approx(total).epsilon(1e-6)); // (a trace dissolves; the invariants hold every element to the quantum each step)
	CHECK(oxide(p) / total > 0.999); // (all of it in its liquid's layers: none pressed dry)
}

TEST_CASE("settling: a crowded suspension's top sinks slower, as its law's speed at its share has it (Richardson and Zaki) (Stage 316)") {
	// 0.5 mol of copper oxide (6.2 mL) through 100 mL: phi0 some 0.06, hindered as (1 - phi / 0.5)^4.65
	Bench b = beaker(0.5);
	REQUIRE(b.sim->world().set_settling(b.top, law(1e-3, 4.65)) == Refusal::None);
	const std::vector<Slice> start = profile(b);
	const double depth = start.back().top, phi0 = start.back().phi;
	const double expected_speed = 1e-3 * std::pow(1.0 - phi0 / SETTLING_MOST, 4.65);
	run(b, 20.0);
	const double at = front(profile(b), phi0);
	MESSAGE("phi0 " << phi0 << ": the front at " << at * 1e3 << " mm after 20 s (Kynch's " << (depth - expected_speed * 20.0) * 1e3 << ", free fall's " << (depth - 1e-3 * 20.0) * 1e3 << ")");
	CHECK(std::fabs(at - (depth - expected_speed * 20.0)) < depth / 8.0);
	CHECK(at > depth - 1e-3 * 20.0 + depth / 16.0); // (slower than free)
}

TEST_CASE("settling: with no law given, a column's solids sink to its lowest liquid at once, as before (Stage 316)") {
	Bench b = beaker(0.02);
	run(b, 1.0);
	const std::vector<Slice> p = profile(b);
	REQUIRE(!p.empty());
	CHECK(p.front().oxide_mol == doctest::Approx(oxide(p)));
}

TEST_CASE("settling: grains that fall through a layer within the step want no layers: they sink at once, as without a law (Stage 316)") {
	Bench b = beaker(0.02);
	std::array<double, SETTLING_POINTS> law{};
	law.fill(1.0); // m/s: a coarse crystal's
	REQUIRE(b.sim->world().set_settling(b.top, law) == Refusal::None);
	run(b, 1.0);
	const std::vector<Slice> p = profile(b);
	REQUIRE(!p.empty());
	CHECK(p.size() == 1);
	CHECK(p.front().oxide_mol == doctest::Approx(oxide(p)));
}
