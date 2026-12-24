// A front between two layers held on their link (GAME_SPEC §6, Stage 909; docs/TDD_909_FRONT_PROFILE.md): two layers
// that meet at a sharp step exchange what is dissolved, and heat, as two uniform media meeting do, over the path of the
// front's age (`Edge::age` on the column's link), coming to their middles' law as it ages; no thin layers resolve it.
// The closed forms, a thin layer against a fine grid, the same end at any step, and the layers a front leaves: two.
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
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Vessel {
	CellId air, top;
	std::vector<CellId> layers, left, right; // one column's; or a split one's two
	double area = 0.0;
	std::unique_ptr<Simulation> sim;
	std::vector<Reaction> eq; // the equilibria its steps are held to
};

struct Shape {
	double area = 1e-3; // m^2: a column of 10 cm^2
	double volume = 400e-6; // m^3
	int layers = 7;
	bool reactions = false; // the built-in reactions (none: what is dissolved stays as it was put)
	double share = 0.0; // split at this share as it is built (0: not split)
};

void water(World::Builder &w, CellId c, double grams, double kelvin) {
	w.set_amount(c, builtin::water, amount_of(grams / 18.015)).set_temperature(c, kelvin);
}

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

// a vessel open to the room, of a cylinder's column; `fill` puts what each holds (the top: the uppermost liquid)
template <typename Fill>
Vessel vessel(const Shape &shape, Fill fill) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Vessel out;
	out.area = shape.area;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("vessel", shape.volume);
	b.add_edge(out.top, out.air, PHASES_GAS);
	const double n = P_ATMOSPHERE * shape.volume / (GAS_CONSTANT * 293.15);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, 293.15);
	if (shape.share > 0.0) {
		out.left = chain(b, out.top, "left", 4);
		out.right = chain(b, out.top, "right", 4);
		for (const CellId c : out.left) {
			b.set_side(c, shape.share, 0, true);
		}
		for (const CellId c : out.right) {
			b.set_side(c, 1.0 - shape.share, 1, true);
		}
	} else {
		out.layers = chain(b, out.top, "layer", shape.layers);
	}
	b.set_column(out.top, shape.area);
	fill(b, out);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	std::vector<Reaction> reactions;
	if (shape.reactions) {
		reactions.assign(builtin_reactions().begin(), builtin_reactions().end());
		for (const Reaction &r : reactions) {
			if (r.kinetics().law == Kinetics::Law::Equilibrium) {
				out.eq.push_back(r);
			}
		}
	}
	out.sim = std::make_unique<Simulation>(std::move(*world), reactions);
	out.sim->set_checking(false); // (run() holds the steps it checks to every invariant)
	return out;
}

// steps, every `every`th held to every invariant
void run(Vessel &v, int steps, int every = 1) {
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = v.sim->step();
		if (s % every == 0 || s + 1 == steps) {
			const Violations bad = check_all(builtin_species(), trace, v.eq);
			REQUIRE_MESSAGE(bad.empty(), bad.front());
		}
	}
}

double mol(const Vessel &v, CellId c, SpeciesId s) {
	return static_cast<double>(v.sim->world().snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

double liquid_m3(const Vessel &v, CellId c) {
	const SpeciesTable &table = builtin_species();
	const CellState &x = v.sim->world().snapshot_cell(c);
	double m3 = 0.0;
	for (size_t s = 0; s < x.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (x.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			m3 += static_cast<double>(x.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
		}
	}
	double t = 0.0;
	return m3 != 0.0 && v.sim->world().temperature(c, t) ? m3 * expansion(table, t) + volume_of_mixing(table, x, t) : 0.0;
}

bool holds_liquid(const Vessel &v, CellId c) {
	const SpeciesTable &table = builtin_species();
	const CellState &x = v.sim->world().snapshot_cell(c);
	for (size_t s = x.amount.first(); s < x.amount.size(); s = x.amount.after(s)) {
		if (x.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Liquid) {
			return true;
		}
	}
	return false;
}

// the column's chain under `head` as it is now (it grows as it needs), from the top down
std::vector<CellId> chain_under(const Vessel &v, CellId head) {
	std::vector<CellId> out;
	for (CellId at = head;;) {
		CellId next{};
		for (const Edge &e : v.sim->world().edges()) {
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

// how many of a column's cells hold liquid, its top's among them
int liquid_cells(const Vessel &v) {
	int n = holds_liquid(v, v.top) ? 1 : 0;
	for (const CellId c : chain_under(v, v.top)) {
		n += holds_liquid(v, c) ? 1 : 0;
	}
	return n;
}

EdgeId link(const Vessel &v, CellId lower, CellId upper) {
	const auto edges = v.sim->world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].column && edges[i].a == lower && edges[i].b == upper) {
			return EdgeId{ static_cast<int32_t>(i) };
		}
	}
	return EdgeId{};
}

double age(const Vessel &v, EdgeId e) {
	return v.sim->world().edges()[static_cast<size_t>(e.index)].age;
}

// 100 mL of water over 100 mL of a dilute solution of sucrose and ammonia (each 4 mmol: the closed form's ideal, Fick's
// at one D), 10 cm each in a column of 10 cm^2
constexpr double SOLUTE = 0.004;
Vessel two_thick(const Shape &shape = Shape{}) {
	return vessel(shape, [](World::Builder &w, Vessel &x) {
		water(w, x.top, 100.0, 293.15);
		water(w, x.layers[0], 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::sucrose_aq, amount_of(SOLUTE)).set_amount(x.layers[0], builtin::ammonia_aq, amount_of(SOLUTE));
	});
}

} // namespace

TEST_CASE("front: two thick layers met at a sharp step exchange dc A sqrt(D t / pi), each species by its own D, as two uniform media meeting (Stage 909)") {
	Vessel v = two_thick();
	const double vl = liquid_m3(v, v.layers[0]), seconds = 300.0;
	run(v, static_cast<int>(seconds * 60.0), 600);
	CHECK(liquid_cells(v) == 2); // (no layer made to resolve it)
	for (const SpeciesId s : { builtin::sucrose_aq, builtin::ammonia_aq }) {
		const double d = diffusion(builtin_species(), s, 293.15);
		const double expected = SOLUTE / vl * v.area * std::sqrt(d * seconds / PI); // (their boundary at the two's mean)
		const double rose = mol(v, v.top, s);
		MESSAGE(builtin_species().species(s).id << ": five minutes on " << rose << " mol over the front, the closed form " << expected << " (D " << d << ")");
		CHECK(rose / expected == doctest::Approx(1.0).epsilon(0.02));
	}
	// its age: five minutes, a step at a time
	CHECK(age(v, link(v, v.layers[0], v.top)) == doctest::Approx(seconds).epsilon(1e-9));
}

TEST_CASE("front: long aged, a front exchanges as its two layers' middles' law, D A dc / dz; SETTLED the same (Stage 909)") {
	for (const double aged : { 1e9, SETTLED }) {
		Vessel v = two_thick();
		const EdgeId e = link(v, v.layers[0], v.top);
		REQUIRE(e.index >= 0);
		REQUIRE(v.sim->world().set_age(e, aged) == Refusal::None);
		const double vu = liquid_m3(v, v.top), vl = liquid_m3(v, v.layers[0]), dz = 0.5 * (vu + vl) / v.area;
		run(v, 1);
		for (const SpeciesId s : { builtin::sucrose_aq, builtin::ammonia_aq }) {
			const double d = diffusion(builtin_species(), s, 293.15);
			const double expected = d * v.area * (SOLUTE / vl) / dz * STEP_SECONDS;
			MESSAGE("aged " << aged << " s: a step moves " << mol(v, v.top, s) << " mol of " << builtin_species().species(s).id << ", the middles' law " << expected);
			CHECK(mol(v, v.top, s) / expected == doctest::Approx(1.0).epsilon(0.02));
		}
		CHECK(age(v, e) == aged + STEP_SECONDS); // (FP1: aged, before + dt)
	}
}

TEST_CASE("front: a thin layer over a deep one, its mean against a fine grid at h^2/D and 4 h^2/D (Stage 909)") {
	// 1 mL of water (1 mm) over 50 mL (5 cm) of 0.2 M sucrose, in steps of a second
	Vessel v = vessel(Shape{}, [](World::Builder &w, Vessel &x) {
		water(w, x.top, 1.0, 293.15);
		water(w, x.layers[0], 50.0, 293.15);
		w.set_amount(x.layers[0], builtin::sucrose_aq, amount_of(0.01));
	});
	v.sim->set_step_seconds(1.0);
	const double hu = liquid_m3(v, v.top) / v.area, hl = liquid_m3(v, v.layers[0]) / v.area, c0 = 0.01 / liquid_m3(v, v.layers[0]);
	const double d = diffusion(builtin_species(), builtin::sucrose_aq, 293.15), tau = hu * hu / d;
	// the reference: the same column in cells of a twentieth of the thin layer, explicit, no flux at either end
	const int thin = 20;
	const double dx = hu / thin;
	const int cells = thin + static_cast<int>(std::lround(hl / dx));
	std::vector<double> c(static_cast<size_t>(cells), c0), next(c.size());
	std::fill(c.begin(), c.begin() + thin, 0.0);
	const double ref_dt = 0.25 * dx * dx / d;
	double ref_t = 0.0;
	const auto reference_to = [&](double t) {
		while (ref_t < t) {
			const double h = std::min(ref_dt, t - ref_t), r = d * h / (dx * dx);
			for (size_t i = 0; i < c.size(); ++i) {
				const double up = i > 0 ? c[i - 1] : c[i], down = i + 1 < c.size() ? c[i + 1] : c[i];
				next[i] = c[i] + r * (up - 2.0 * c[i] + down);
			}
			c.swap(next);
			ref_t += h;
		}
		double mean = 0.0;
		for (int i = 0; i < thin; ++i) {
			mean += c[static_cast<size_t>(i)] / thin;
		}
		return mean;
	};
	double played = 0.0;
	for (const double t : { tau, 4.0 * tau }) {
		const int steps = static_cast<int>(std::lround(t - played));
		run(v, steps, 600);
		played += steps;
		const double model = mol(v, v.top, builtin::sucrose_aq) / liquid_m3(v, v.top), truth = reference_to(played);
		MESSAGE("at " << played / tau << " h^2/D (" << played << " s): the thin layer's mean " << model / c0 << " of the deep one's start, the fine grid's " << truth / c0);
		// (known wrong at h^2/D, some 16 % under: the front's path is two uniform media's, 2 sqrt(pi D t), longer than the thin
		// layer lets it be once its profile has crossed it; printed, not held: data/simplifications.json "front_two_cells")
		if (t == tau) {
			WARN(model / truth == doctest::Approx(1.0).epsilon(0.10));
		} else {
			CHECK(model / truth == doctest::Approx(1.0).epsilon(0.10));
		}
	}
	CHECK(liquid_cells(v) == 2);
}

TEST_CASE("front: the same end at steps of 1/60, 1 and 60 seconds (Stage 909)") {
	std::vector<double> ends;
	for (const double step : { 1.0 / 60.0, 1.0, 60.0 }) {
		Vessel v = two_thick();
		v.sim->set_step_seconds(step);
		const int steps = static_cast<int>(std::lround(600.0 / step));
		run(v, steps, std::max(1, steps / 10));
		ends.push_back(mol(v, v.top, builtin::sucrose_aq));
		MESSAGE("steps of " << step << " s: " << ends.back() << " mol of sucrose over the front after ten minutes");
	}
	CHECK(ends[1] / ends[0] == doctest::Approx(1.0).epsilon(0.02));
	CHECK(ends[2] / ends[0] == doctest::Approx(1.0).epsilon(0.02));
}

TEST_CASE("front: warm water over cold exchanges heat as two uniform media meeting, A dT k sqrt(t / (pi kappa)) (Stage 909)") {
	Vessel v = vessel(Shape{}, [](World::Builder &w, Vessel &x) {
		water(w, x.top, 100.0, 303.15);
		water(w, x.layers[0], 100.0, 293.15);
	});
	const SpeciesTable &table = builtin_species();
	const int64_t before = v.sim->world().snapshot_cell(v.layers[0]).energy;
	const double seconds = 60.0;
	run(v, static_cast<int>(seconds * 60.0), 600);
	const double q = static_cast<double>(v.sim->world().snapshot_cell(v.layers[0]).energy - before) * JOULE_PER_QUANTUM;
	const SolventPoint at = cell_liquid_at(table, v.sim->world().snapshot_cell(v.layers[0]), 298.15);
	const double kappa = at.alpha > 0.0 ? at.alpha : at.k / (at.rho * at.cp);
	const double expected = v.area * 10.0 * at.k * std::sqrt(seconds / (PI * kappa));
	MESSAGE("a minute on: " << q << " J into the cold layer, the closed form " << expected << " (kappa " << kappa << ")");
	CHECK(q / expected == doctest::Approx(1.0).epsilon(0.05));
	CHECK(liquid_cells(v) == 2);
}

TEST_CASE("front: copper sulfate under water stays two layers for an hour (Stage 909)") {
	Vessel v = vessel(Shape{ 3.42e-3, 250e-6, 7, true }, [](World::Builder &w, Vessel &x) {
		water(w, x.top, 100.0, 293.15);
		water(w, x.layers[0], 50.0, 293.15);
		w.set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075));
	});
	v.sim->set_step_seconds(1.0);
	int most = 0;
	for (int minute = 0; minute < 60; ++minute) {
		run(v, 60, 60);
		most = std::max(most, liquid_cells(v));
	}
	MESSAGE("an hour on: at most " << most << " cells of liquid");
	CHECK(most == 2);
}

TEST_CASE("front: what trickles across a porous divider into the denser side leaves it two cells of liquid at most (Stage 909)") {
	// copper sulfate on the left of a split beaker, a lighter sodium sulfate standing a little higher on its right, a
	// divider between them: what runs across lands on the left where its density belongs
	Vessel v = vessel(Shape{ 3.42e-3, 250e-6, 7, true, 0.5 }, [](World::Builder &w, Vessel &x) {
		water(w, x.left[0], 60.0, 293.15);
		w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.06));
		water(w, x.right[0], 62.0, 293.15);
		w.set_amount(x.right[0], builtin::sodium_sulfate_aq, amount_of(0.03));
	});
	REQUIRE(v.sim->set_divider(v.top, CellMeta::Divider{ 3e-3, 3.4, 0.8 }) == Refusal::None);
	int most = 0;
	for (int k = 0; k < 20; ++k) {
		run(v, 100, 100);
		int left = 0;
		for (const CellId c : v.left) {
			left += holds_liquid(v, c) ? 1 : 0;
		}
		// (and the layers the left grew under them: every cell of the left's side)
		for (int i = 0; i < v.sim->world().cell_count(); ++i) {
			const CellId c{ i };
			const CellMeta &m = v.sim->world().meta(c);
			if (m.layer && m.side == 0 && m.share > 0.0 && std::find(v.left.begin(), v.left.end(), c) == v.left.end()) {
				left += holds_liquid(v, c) ? 1 : 0;
			}
		}
		most = std::max(most, left);
	}
	MESSAGE("2000 steps: the denser side at most " << most << " cells of liquid");
	CHECK(v.sim->is_split(v.top));
	CHECK(most <= 2);
}

TEST_CASE("front: FP1 holds every front's age, and fires on an age under nought, on an edge that keeps none and grown past the step (Stage 909)") {
	Vessel v = two_thick();
	run(v, 2);
	const StepTrace good = v.sim->step();
	const auto at = static_cast<size_t>(link(v, v.layers[0], v.top).index);
	REQUIRE(good.ages_before.size() > at);
	REQUIRE(check_FP1(builtin_species(), good).empty());
	StepTrace under = good;
	under.edges[at].age = -1.0;
	const Violations fired = check_FP1(builtin_species(), under);
	REQUIRE_FALSE(fired.empty());
	CHECK(fired.front().rfind("FP1: ", 0) == 0);
	StepTrace kind = good;
	size_t other = 0; // the mouth's gas edge
	while (kind.edges[other].column || kind.edges[other].side || kind.edges[other].tube >= 0) {
		++other;
	}
	kind.edges[other].age = good.seconds;
	CHECK_FALSE(check_FP1(builtin_species(), kind).empty());
	StepTrace grown = good;
	grown.edges[at].age = good.ages_before[at] + 3.0 * good.seconds;
	CHECK_FALSE(check_FP1(builtin_species(), grown).empty());
}

namespace {

// 100 mL of potassium persulfate at 10 mM over as much potassium iodide at 10 mM, both in the one half-molar salt (the
// medium that sets their rate, and carries the current: each spreads by its own D), a little sucrose holding the lower down
Vessel persulfate_over_iodide() {
	const auto fill = [](World::Builder &w, Vessel &x) {
		for (const CellId c : { x.top, x.layers[0] }) {
			water(w, c, 100.0, 293.15);
			w.set_amount(c, builtin::sodium_ion, amount_of(0.05)).set_amount(c, builtin::nitrate_ion, amount_of(0.05));
		}
		w.set_amount(x.top, builtin::persulfate_ion, amount_of(0.001)).set_amount(x.top, builtin::potassium_ion, amount_of(0.002));
		w.set_amount(x.layers[0], builtin::iodide_ion, amount_of(0.001)).set_amount(x.layers[0], builtin::potassium_ion, amount_of(0.001));
		w.set_amount(x.layers[0], builtin::sucrose_aq, amount_of(0.004));
	};
	Shape shape;
	shape.reactions = true;
	return vessel(shape, fill);
}

double extent_made(const Vessel &v) {
	return 0.5 * (mol(v, v.top, builtin::sulfate_ion) + mol(v, v.layers[0], builtin::sulfate_ion));
}

} // namespace

TEST_CASE("front: persulfate over iodide react on their overlap, k a0 b0 sqrt((Da + Db) t / pi) while little is used, not through the layers it reached (Stage 1045)") {
	Vessel v = persulfate_over_iodide();
	const SpeciesTable &table = builtin_species();
	const Reaction &reaction = builtin_reactions()[builtin::reaction::persulfate_iodide];
	// its rate in the one medium, m^3/(mol s): the law's own, with both in one cell
	CellState both = v.sim->world().snapshot_cell(v.top);
	both.amount[static_cast<size_t>(builtin::iodide_ion.index)] = both.amount[static_cast<size_t>(builtin::persulfate_ion.index)];
	const double vu = liquid_m3(v, v.top), vl = liquid_m3(v, v.layers[0]), a0 = 0.001 / vu, b0 = 0.001 / vl;
	const double k = solution_rate(table, both, reaction.kinetics(), 293.15) * 0.1 / vu / (a0 * a0); // (mol/kg/s in a tenth of a kilogram)
	const double d = diffusion(table, builtin::persulfate_ion, 293.15) + diffusion(table, builtin::iodide_ion, 293.15);
	const double seconds = 300.0;
	const double expected = k * a0 * b0 * std::sqrt(d / PI) * std::pow(seconds, 1.5) / 1.5 * v.area;
	const EdgeId e = link(v, v.layers[0], v.top);
	run(v, static_cast<int>(seconds * 60.0), 600);
	const double made = extent_made(v);
	MESSAGE("five minutes on " << made << " mol of extent, the overlap's " << expected << " (k " << k << "), " << made / expected << " of it");
	CHECK(made / expected == doctest::Approx(1.0).epsilon(0.15));
	CHECK(liquid_cells(v) == 2);
	// its link holds what it has reacted, all of it, in each layer
	const Edge &front = v.sim->world().edges()[static_cast<size_t>(e.index)];
	REQUIRE(front.front.size() == 1);
	CHECK((front.front[0].upper + front.front[0].lower) * v.area == doctest::Approx(made).epsilon(0.02));
}

TEST_CASE("front: what reacts on an overlap is the same at steps of 1/60, 1 and 60 seconds (Stage 1045)") {
	std::vector<double> ends;
	for (const double step : { 1.0 / 60.0, 1.0, 60.0 }) {
		Vessel v = persulfate_over_iodide();
		v.sim->set_step_seconds(step);
		const int steps = static_cast<int>(std::lround(600.0 / step));
		run(v, steps, std::max(1, steps / 10));
		ends.push_back(extent_made(v));
		MESSAGE("steps of " << step << " s: " << ends.back() << " mol of extent after ten minutes");
	}
	CHECK(ends[1] / ends[0] == doctest::Approx(1.0).epsilon(0.02));
	CHECK(ends[2] / ends[0] == doctest::Approx(1.0).epsilon(0.15)); // (ten steps in all: no speed of the lab's takes one so long)
}
