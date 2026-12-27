// What is dissolved in a field (GAME_SPEC §6 "What is dissolved in a field", Stage 444; T-SEP-8): each species of a
// solution, and each liquid of a mixture, moves down its total potential, mu + M psi, its activity and its weight in
// the column's field against the head's buoyancy. Its rest state is the sedimentation equilibrium: between any two
// layers, RT d ln a = (M - v rho) a dz (a salt's ions together, the field between them carrying no current). Held here
// in a centrifuge's field, where the rest is far from uniform; M9 (Ideal::Sedimentation) off takes the field's pull
// away; ethanol, lighter than the water it displaces, rises.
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
constexpr double RADIUS = 0.0075; // m: a 15 mL centrifuge tube's inside
constexpr double AREA = PI * RADIUS * RADIUS;
constexpr double KELVIN = 298.15;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

// (Stage 1041) a cell that holds nothing
bool empty_cell(const CellState &c) {
	for (const int64_t a : c.amount) {
		if (a != 0) {
			return false;
		}
	}
	return true;
}

struct Spun {
	CellId air, top;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

struct Pour {
	double water_g = 0.0, salt_mol = 0.0, ethanol_g = 0.0, dodecane_g = 0.0; // (Stage 1041: an oil, for CC1's parting)
};

// a 15 mL tube under a headspace of air (its water's vapour fills it, and no more evaporates), its column of eight layer cells, the first `fills` filled from the top
// (Stage 830) the oxygen `g` of water holds at rest under the test's air (its share `share` of 1 atm), so that none goes in as it runs
double air_oxygen(double g, double kelvin, double share) {
	const SpeciesDef &gas = builtin_species().species(builtin::oxygen), &aq = builtin_species().species(builtin::oxygen_aq);
	const double cp = aq.cp - gas.cp, h = aq.hf - gas.hf + cp * (kelvin - T0), s = aq.s0 - gas.s0 + cp * std::log(kelvin / T0);
	return std::exp(-(h - kelvin * s) / (GAS_CONSTANT * kelvin)) * share * 1.01325 * g * 1e-3;
}

Spun tube(const std::vector<Pour> &fills, uint16_t ideal = 0, bool oxygen = false) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Spun out;
	out.air = b.add_cell("air");
	// (Stage 830) under nitrogen, unless asked: dissolved oxygen is a trace of some 65,000 quanta a layer, too few for SD1's 2 %
	b.set_amount(out.air, builtin::nitrogen, amount_of(oxygen ? 6e-4 : 7.6e-4)).set_temperature(out.air, KELVIN);
	if (oxygen) {
		b.set_amount(out.air, builtin::oxygen, amount_of(1.6e-4));
	}
	out.top = b.add_rigid_cell("tube", 15e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(8.0 / 60.08)).set_temperature(out.top, KELVIN);
	CellId over = out.top;
	for (int i = 0; i < 8; ++i) {
		const CellId layer = b.add_layer_cell("tube layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, AREA);
	for (size_t i = 0; i < fills.size(); ++i) {
		const Pour &f = fills[i];
		b.set_amount(out.layers[i], builtin::water, amount_of(f.water_g / 18.015)).set_temperature(out.layers[i], KELVIN);
		if (oxygen) {
			b.set_amount(out.layers[i], builtin::oxygen_aq, amount_of(air_oxygen(f.water_g, KELVIN, 1.6 / 7.6 * (1.0 - 0.0313))));
		}
		if (f.salt_mol > 0.0) {
			b.set_amount(out.layers[i], builtin::sodium_ion, amount_of(f.salt_mol)).set_amount(out.layers[i], builtin::chloride_ion, amount_of(f.salt_mol));
		}
		if (f.ethanol_g > 0.0) {
			b.set_amount(out.layers[i], builtin::ethanol, amount_of(f.ethanol_g / 46.069));
		}
		if (f.dodecane_g > 0.0) {
			b.set_amount(out.layers[i], builtin::dodecane, amount_of(f.dodecane_g / 170.335));
		}
	}
	if (ideal != 0) {
		b.set_ideal(out.top, ideal);
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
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

// `steps` steps of `seconds`, every invariant held on each
void run(Spun &t, int steps, double seconds) {
	t.sim->set_step_seconds(seconds);
	const std::vector<Reaction> eq = equilibria();
	for (int i = 0; i < steps; ++i) {
		const StepTrace trace = t.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
}

// the column's layers that hold liquid, top down: each its cell, its thickness and its middle's height over the floor
struct Layer {
	CellId cell;
	double thick = 0.0, middle = 0.0, rho = 0.0;
};

// the column's cells, its top first, as it is now (it grows as it needs, Stage 47): its top holds its liquid while it
// is one layer
std::vector<CellId> column(const Spun &t) {
	std::vector<CellId> out{ t.top };
	for (CellId at = t.top;;) {
		CellId next{};
		for (const Edge &e : t.sim->world().edges()) {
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

std::vector<Layer> layers_of(const Spun &t) {
	const SpeciesTable &table = builtin_species();
	std::vector<Layer> out;
	for (const CellId c : column(t)) {
		const CellState &s = t.sim->world().snapshot_cell(c);
		const double v = cell_liquid_volume(table, s, KELVIN, true);
		if (v > 0.0) {
			Layer l{ c, v / AREA, 0.0, 0.0 };
			REQUIRE(liquid_density(table, s, KELVIN, l.rho));
			out.push_back(l);
		}
	}
	double below = 0.0;
	for (size_t k = out.size(); k-- > 0;) {
		out[k].middle = below + 0.5 * out[k].thick;
		below += out[k].thick;
	}
	return out;
}

double kg_per_mol(SpeciesId s) {
	return static_cast<double>(builtin_species().molar_mass_ug(s)) * 1e-9;
}

// between each two layers that hold liquid: RT d ln(a) of a set of species (a salt's ions together) down the gap, and
// their buoyant weight down it, (M - v rho) a dz, v the two layers' mean partial molar volume, rho the liquid's density
// over the gap
struct Gap {
	double potential = 0.0, weight = 0.0;
};

std::vector<Gap> gaps(const Spun &t, const std::vector<SpeciesId> &set, double field) {
	const SpeciesTable &table = builtin_species();
	const std::vector<Layer> ls = layers_of(t);
	std::vector<Gap> out;
	for (size_t i = 0; i + 1 < ls.size(); ++i) {
		const CellState &u = t.sim->world().snapshot_cell(ls[i].cell), &l = t.sim->world().snapshot_cell(ls[i + 1].cell);
		const double dz = ls[i].middle - ls[i + 1].middle;
		const double rho = (ls[i].rho * ls[i].thick + ls[i + 1].rho * ls[i + 1].thick) / (ls[i].thick + ls[i + 1].thick);
		Gap g;
		for (const SpeciesId s : set) {
			g.potential += GAS_CONSTANT * KELVIN * std::log(activity(table, l, s) / activity(table, u, s));
			const double v = 0.5 * (partial_molar_volume(table, u, s, KELVIN) + partial_molar_volume(table, l, s, KELVIN));
			g.weight += (kg_per_mol(s) - v * rho) * field * dz;
		}
		out.push_back(g);
	}
	return out;
}

// how many of the column's cells hold liquid
size_t layered(const Spun &t) {
	return layers_of(t).size();
}

// the column at rest: SD1 holds it within `within`, and each gap's buoyant weight is of the sign `sign`
void at_rest(const Spun &t, const std::vector<SpeciesId> &set, double field, double sign, double within) {
	const std::vector<Gap> gs = gaps(t, set, field);
	REQUIRE(gs.size() >= 1);
	for (const Gap &g : gs) {
		INFO("RT d ln a " << g.potential << " J/mol, the buoyant weight " << g.weight << " J/mol");
		CHECK(g.weight * sign > 0.0);
	}
	const Violations v = check_SD1(builtin_species(), t.sim->world(), t.top, within);
	CHECK_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
}

// (Stage 1041) the one layer's profile at rest: between its foot and its top RT d ln a of the set (its amounts each at its
// profile there) is its buoyant weight over the height, (M - v rho) a h, within `within`, of the sign `sign`
void profile_at_rest(Spun &t, const std::vector<SpeciesId> &set, double field, double sign, double within) {
	const SpeciesTable &table = builtin_species();
	const std::vector<Layer> ls = layers_of(t);
	REQUIRE(ls.size() == 1);
	const CellId cell = ls.front().cell;
	const double h = t.sim->layer_thickness(cell);
	REQUIRE(h > 0.0);
	const CellState &whole = t.sim->world().snapshot_cell(cell);
	const auto at = [&](double z) {
		CellState c = whole;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			if (c.amount[s] > 0) {
				c.amount[s] = static_cast<int64_t>(static_cast<double>(c.amount[s]) * t.sim->profile(cell, SpeciesId{ static_cast<int32_t>(s) }, z));
			}
		}
		return c;
	};
	const CellState foot = at(0.0), top = at(h);
	double potential = 0.0, weight = 0.0;
	for (const SpeciesId s : set) {
		potential += GAS_CONSTANT * KELVIN * std::log(activity(table, foot, s) / activity(table, top, s));
		weight += (kg_per_mol(s) - partial_molar_volume(table, whole, s, KELVIN) * ls.front().rho) * field * h;
	}
	INFO("RT d ln a " << potential << " J/mol over the layer, its buoyant weight " << weight << " J/mol");
	CHECK(weight * sign > 0.0);
	CHECK(potential == doctest::Approx(weight).epsilon(within));
}

} // namespace

TEST_CASE("sedimentation: salt water spun at 4,000 g stays one cell, and its profile rests where its ions' total potential is the same at every height (Stage 444; Stage 1041)") {
	// a bench centrifuge's field: 3 M salt over 4.6 cm differs at rest by some 1.4 % of its concentration top to foot (a
	// 1:1 salt's c by e^(phi/2): each ion carries half its weight). Its layer was split by its field (Stages 444, 508); one
	// cell now (Stage 1041), RT d ln(a_Na a_Cl) = (M_NaCl - v rho) a dz between its foot and its top by its profile
	Spun t = tube({ Pour{ 8.0, 0.024 } });
	const double field = 4000.0 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 200, 1e4);
	CHECK(layered(t) == 1);
	profile_at_rest(t, { builtin::sodium_ion, builtin::chloride_ion }, field, 1.0, 0.02);
}

// (Stage 1041, GAME_SPEC §18 CC1) a column's count of layer cells changes only by a pour landing, a new phase, a parting or a
// merge, never by a front or a field: CC1 is quiet on an honest step, and fires on a count risen with no change recorded,
// and on a change a field or a front made
TEST_CASE("sedimentation: CC1 fires on a column's layer cells risen with none of its changes recorded, and on a field's or a front's, quiet on a pour's (Stage 1041)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	run(t, 2, 1.0);
	const StepTrace good = t.sim->step();
	REQUIRE(good.layers_traced);
	REQUIRE(check_CC1(builtin_species(), good).empty());
	// a layer cell empty as the step began and as it ended: water in it at the end, from nowhere CC1 asks about
	const auto spare = std::find_if(t.layers.begin(), t.layers.end(), [&](CellId c) {
		return empty_cell(good.before.cells[static_cast<size_t>(c.index)]) && empty_cell(good.after.cells[static_cast<size_t>(c.index)]);
	});
	REQUIRE(spare != t.layers.end());
	StepTrace risen = good;
	risen.after.cells[static_cast<size_t>(spare->index)].amount[static_cast<size_t>(builtin::water.index)] = amount_of(0.01).quanta;
	const Violations fired = check_CC1(builtin_species(), risen);
	REQUIRE_FALSE(fired.empty());
	CHECK(fired.front().rfind("CC1: ", 0) == 0);
	// the same rise, a pour's landing recorded: quiet
	int32_t was = 0;
	for (const CellId c : t.layers) {
		was += empty_cell(good.after.cells[static_cast<size_t>(c.index)]) ? 0 : 1;
	}
	StepTrace poured = risen;
	poured.layered.push_back(Layered{ t.top, was, was + 1, LayeredBy::Pour });
	CHECK(check_CC1(builtin_species(), poured).empty());
	// recorded as a field's split, or a front's: it fires, with or without the rise
	StepTrace field = risen;
	field.layered.push_back(Layered{ t.top, was, was + 1, LayeredBy::Field });
	CHECK_FALSE(check_CC1(builtin_species(), field).empty());
	StepTrace front = good;
	front.layered.push_back(Layered{ t.top, was, was + 1, LayeredBy::Front });
	CHECK_FALSE(check_CC1(builtin_species(), front).empty());
}

TEST_CASE("sedimentation: CC1 is quiet on a layer an oil and a water part into, on every step (Stage 1041)") {
	// dodecane and water in one cell: the water parts into a layer of its own under the oil, a parting CC1 lets be
	Spun t = tube({ Pour{ 6.0, 0.0, 0.0, 3.0 } });
	t.sim->set_step_seconds(1.0);
	int32_t most = 0, changes = 0;
	for (int i = 0; i < 40; ++i) {
		const StepTrace trace = t.sim->step();
		const Violations v = check_CC1(builtin_species(), trace);
		REQUIRE_MESSAGE(v.empty(), v.front());
		for (const Layered &l : trace.layered) {
			most = std::max(most, l.cells_after);
			changes += l.why == LayeredBy::Parting && l.cells_after > l.cells_before ? 1 : 0;
		}
	}
	MESSAGE("partings recorded: " << changes << ", the most layer cells " << most);
	CHECK(changes >= 1);
	CHECK(layered(t) == 2);
}

// (Stage 1041) CC1 saw the field split (Stage 444) on this column, once in 200 steps, before the split was removed: it never
// fires now, the column one cell with its profile
TEST_CASE("sedimentation: CC1 never fires on a salt column at 4,000 g: no field splits it (Stage 1041)") {
	Spun t = tube({ Pour{ 8.0, 0.024 } });
	REQUIRE(t.sim->world().set_field(t.top, 4000.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	t.sim->set_step_seconds(1e4);
	const std::vector<Reaction> eq = equilibria();
	int fired = 0, most = 0;
	for (int i = 0; i < 200; ++i) {
		const StepTrace trace = t.sim->step();
		const Violations all = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(all.empty(), all.front());
		fired += static_cast<int>(check_CC1(builtin_species(), trace).size());
		most = std::max(most, static_cast<int>(layered(t)));
	}
	MESSAGE("CC1 fired " << fired << " times; the column at most " << most << " layers");
	CHECK(fired == 0);
	CHECK(most == 1);
}

TEST_CASE("sedimentation: at 100,000 g the column holds the salt's gradient in one cell's profile and rests as at 4,000 g (Stage 444; Stage 1041)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 2000, 1000.0);
	CHECK(layered(t) == 1);
	profile_at_rest(t, { builtin::sodium_ion, builtin::chloride_ion }, field, 1.0, 0.02);
}

TEST_CASE("sedimentation: at 1 g a salt's rest differs by a part in 1e5 over the column, under a step's worth: it stays one layer (Stage 444)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	run(t, 200, 1e4);
	CHECK(layered(t) == 1);
}

TEST_CASE("sedimentation: M9 off, no field pulls on the salt: at 100,000 g it stays one layer (Stage 444)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } }, ideal_bit(Ideal::Sedimentation));
	REQUIRE(t.sim->world().set_field(t.top, 1e5 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	run(t, 200, 1e4);
	CHECK(layered(t) == 1);
}

TEST_CASE("sedimentation: M9 off, layers of unlike strength in a field come to one, the column's weight they change unbooked (Stage 444)") {
	// what is dissolved weighs nothing in the column's ledger with M9 off: its diffusion up the field and the merging of
	// two layers alike in it take no heat from the layers (T2 holds on every step, `run`)
	Spun t = tube({ Pour{ 4.0, 0.004 }, Pour{ 4.0, 0.0048 } }, ideal_bit(Ideal::Sedimentation));
	REQUIRE(t.sim->world().set_field(t.top, 1e5 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	run(t, 1600, 5000.0);
	const std::vector<Gap> gs = gaps(t, { builtin::sodium_ion, builtin::chloride_ion }, 1e5 * STANDARD_GRAVITY);
	for (const Gap &g : gs) {
		INFO("RT d ln a " << g.potential << " J/mol, the buoyant weight " << g.weight << " J/mol");
		CHECK(std::fabs(g.potential) < 0.05 * std::fabs(g.weight));
	}
}

TEST_CASE("sedimentation: ethanol in water rises in a field, to its rest RT d ln a = (M - v rho) a dz (Stage 444)") {
	// ethanol's partial molar volume times water's density is more than its molar mass: its buoyant weight is under
	// nought, and at rest each layer holds more of it than the one under it
	Spun t = tube({ Pour{ 3.6, 0.0, 0.4 } });
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 400, 5000.0);
	CHECK(layered(t) == 1); // (Stage 1041: one cell, its profile)
	CHECK(t.sim->profile(t.top, builtin::ethanol, t.sim->layer_thickness(t.top)) > t.sim->profile(t.top, builtin::ethanol, 0.0));
	profile_at_rest(t, { builtin::ethanol }, field, -1.0, 0.02);
}

TEST_CASE("sedimentation: SD1 fires on a column not at rest in its field, and holds the same column once it has settled (Stage 444)") {
	Spun t = tube({ Pour{ 4.0, 0.004 }, Pour{ 4.0, 0.0048 } });
	REQUIRE(t.sim->world().set_field(t.top, 1e5 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	const Violations fresh = check_SD1(builtin_species(), t.sim->world(), t.top, 0.02);
	REQUIRE_FALSE(fresh.empty());
	CHECK(fresh.front().rfind("SD1: ", 0) == 0);
	run(t, 1600, 5000.0);
	const Violations settled = check_SD1(builtin_species(), t.sim->world(), t.top, 0.02);
	CHECK_MESSAGE(settled.empty(), (settled.empty() ? std::string() : settled.front()));
}

namespace {

// the mean of f over [0, h] by Gauss and Legendre's five points on 64 panels
template <typename F>
double mean_over(double h, F f) {
	static constexpr double X[5] = { -0.9061798459386640, -0.5384693101056831, 0.0, 0.5384693101056831, 0.9061798459386640 };
	static constexpr double W[5] = { 0.2369268850561891, 0.4786286704993665, 0.5688888888888889, 0.4786286704993665, 0.2369268850561891 };
	const int panels = 64;
	double sum = 0.0;
	for (int p = 0; p < panels; ++p) {
		const double lo = h * p / panels, hi = h * (p + 1) / panels;
		for (int k = 0; k < 5; ++k) {
			sum += W[k] * 0.5 * (hi - lo) * f(0.5 * (lo + hi) + 0.5 * (hi - lo) * X[k]);
		}
	}
	return sum / h;
}

// the same equation solved independently: c_t = d (c_zz + sigma c_z), no flux at either end, uniform at nought; Crank and
// Nicolson's on `nodes` cells (finite volumes, Scharfetter and Gummel's flux between them), to `age`
std::vector<double> solved(double sigma, double d, double h, double age, int nodes, int steps) {
	const double dz = h / nodes, dt = age / steps;
	const auto bern = [](double x) { return std::fabs(x) < 1e-8 ? 1.0 - 0.5 * x : x / std::expm1(x); };
	const double up = d / (dz * dz) * bern(-sigma * dz), down = d / (dz * dz) * bern(sigma * dz); // flux down from k to k + 1: up c_k - down c_{k+1}
	std::vector<double> c(static_cast<size_t>(nodes), 1.0);
	// cell 0 the top; A c = rhs, tridiagonal, by Thomas's
	for (int s = 0; s < steps; ++s) {
		std::vector<double> a(nodes, 0.0), b(nodes, 0.0), cc(nodes, 0.0), r(nodes, 0.0);
		for (int k = 0; k < nodes; ++k) {
			// dc_k/dt = (in from above) - (out below): (up c_{k-1} - down c_k) - (up c_k - down c_{k+1})
			double lk = 0.0, mk = 0.0, uk = 0.0; // coefficients of c_{k-1}, c_k, c_{k+1}
			if (k > 0) {
				lk += up;
				mk -= down;
			}
			if (k + 1 < nodes) {
				mk -= up;
				uk += down;
			}
			const double ck = c[static_cast<size_t>(k)], cm = k > 0 ? c[static_cast<size_t>(k - 1)] : 0.0, cp = k + 1 < nodes ? c[static_cast<size_t>(k + 1)] : 0.0;
			a[static_cast<size_t>(k)] = -0.5 * dt * lk;
			b[static_cast<size_t>(k)] = 1.0 - 0.5 * dt * mk;
			cc[static_cast<size_t>(k)] = -0.5 * dt * uk;
			r[static_cast<size_t>(k)] = ck + 0.5 * dt * (lk * cm + mk * ck + uk * cp);
		}
		for (int k = 1; k < nodes; ++k) {
			const double m = a[static_cast<size_t>(k)] / b[static_cast<size_t>(k - 1)];
			b[static_cast<size_t>(k)] -= m * cc[static_cast<size_t>(k - 1)];
			r[static_cast<size_t>(k)] -= m * r[static_cast<size_t>(k - 1)];
		}
		c[static_cast<size_t>(nodes - 1)] = r[static_cast<size_t>(nodes - 1)] / b[static_cast<size_t>(nodes - 1)];
		for (int k = nodes - 2; k >= 0; --k) {
			c[static_cast<size_t>(k)] = (r[static_cast<size_t>(k)] - cc[static_cast<size_t>(k)] * c[static_cast<size_t>(k + 1)]) / b[static_cast<size_t>(k)];
		}
	}
	return c;
}

} // namespace

TEST_CASE("sedimentation: Mason and Weaver's closed form is the equation's solution, its mean 1 at every age (Stage 444)") {
	const double h = 0.05, d = 1.5e-9;
	for (const double sigma : { 0.66, -0.3, 30.0 }) { // NaCl's at 4,000 g, ethanol's rise, a strong field's
		CHECK(mason_weaver(sigma, d, h, 0.0, 0.3 * h) == 1.0);
		for (const double tau : { 0.003, 0.03, 0.3, 3.0 }) { // in h^2 / d
			const double age = tau * h * h / d;
			const double mean = mean_over(h, [&](double z) { return mason_weaver(sigma, d, h, age, z); });
			INFO("sigma " << sigma << ", age " << tau << " h^2/d");
			CHECK(mean == doctest::Approx(1.0).epsilon(1e-9));
			const int nodes = 400;
			const std::vector<double> c = solved(sigma, d, h, age, nodes, 4000);
			double worst = 0.0, spread = 0.0;
			for (int k = 0; k < nodes; ++k) {
				const double top = h - (k + 1) * h / nodes, bottom = h - k * h / nodes; // cell k's span, z up from the floor
				const double closed = mean_over(bottom - top, [&](double z) { return mason_weaver(sigma, d, h, age, top + z); });
				worst = std::max(worst, std::fabs(closed - c[static_cast<size_t>(k)]));
				spread = std::max(spread, std::fabs(c[static_cast<size_t>(k)] - 1.0));
			}
			CHECK(worst < 1e-3 * spread + 1e-9);
		}
	}
}

TEST_CASE("sedimentation: a spun layer's profile by height is the closed form's at its column's age, its mean the layer's (Stage 444)") {
	// 1 M salt at 4,000 g over 4.6 cm stays one layer (its rest differs by under a step's worth): its gradient is its
	// profile's, deeper heavier, younger flatter
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	REQUIRE(t.sim->world().set_field(t.top, 4000.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	run(t, 10, 1e4);
	REQUIRE(layered(t) == 1);
	const double h = t.sim->layer_thickness(t.top);
	REQUIRE(h > 0.04);
	const double foot = t.sim->profile(t.top, builtin::sodium_ion, 0.0), surface = t.sim->profile(t.top, builtin::sodium_ion, h);
	CHECK(foot > 1.0);
	CHECK(surface < 1.0);
	CHECK(mean_over(h, [&](double z) { return t.sim->profile(t.top, builtin::sodium_ion, z); }) == doctest::Approx(1.0).epsilon(1e-9));
	run(t, 90, 1e4);
	CHECK(t.sim->profile(t.top, builtin::sodium_ion, 0.0) > foot); // further along to its rest
	// stirred, it is uniform again
	REQUIRE(t.sim->world().set_stirring(t.top, 1e-3) == Refusal::None);
	run(t, 1, 1e4);
	REQUIRE(t.sim->world().set_stirring(t.top, 0.0) == Refusal::None);
	CHECK(t.sim->profile(t.top, builtin::sodium_ion, 0.0) == doctest::Approx(1.0).epsilon(1e-3));
}

TEST_CASE("sedimentation: a profile keeps its field: a salt spun and run down to g holds the gradient it formed, fading over days at its slowest mode's rate; its mean the layer's; a stir clears it (Stage 474)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	REQUIRE(t.sim->world().set_field(t.top, 4000.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	run(t, 10, 1e4);
	REQUIRE(layered(t) == 1);
	const double h = t.sim->layer_thickness(t.top);
	const double spun = t.sim->profile(t.top, builtin::sodium_ion, 0.0);
	REQUIRE(spun > 1.0 + 1e-3);
	std::vector<double> spun_at; // (Stage 1041) its whole profile, at 256 heights
	for (int k = 0; k < 256; ++k) {
		spun_at.push_back(t.sim->profile(t.top, builtin::sodium_ion, (k + 0.5) * h / 256.0));
	}
	// run down over ten seconds, a step a second, to g: each short epoch's profile outweighs not the spin's
	for (int k = 9; k >= 0; --k) {
		REQUIRE(t.sim->world().set_field(t.top, std::max(400.0 * k, 1.0) * STANDARD_GRAVITY, 0.0) == Refusal::None);
		run(t, 1, 1.0);
	}
	const double held = t.sim->profile(t.top, builtin::sodium_ion, 0.0);
	// (Stage 1041) held as its new field's modes, to 1 % of its structure in L1 (sediment::BOUND); its foot, where the
	// cosines meet a slope the new field's ends do not hold, within 5 % (ten seconds of diffusion move it some 0.6 % there)
	double apart = 0.0, structure = 0.0;
	for (int k = 0; k < 256; ++k) {
		apart += std::fabs(t.sim->profile(t.top, builtin::sodium_ion, (k + 0.5) * h / 256.0) - spun_at[static_cast<size_t>(k)]) / 256.0;
		structure += std::fabs(spun_at[static_cast<size_t>(k)] - 1.0) / 256.0;
	}
	MESSAGE("at its foot: spun " << spun << ", run down " << held << "; L1 apart " << apart << " of a structure " << structure);
	CHECK(apart < 0.011 * structure);
	CHECK(held - 1.0 == doctest::Approx(spun - 1.0).epsilon(0.05));
	CHECK(mean_over(h, [&](double z) { return t.sim->profile(t.top, builtin::sodium_ion, z); }) == doctest::Approx(1.0).epsilon(1e-9));
	// a day at g: it fades by its slowest mode's rate (d (pi^2 / h^2 + sigma^2 / 4), sigma at g next to none)
	run(t, 24, 3600.0);
	const double day = t.sim->profile(t.top, builtin::sodium_ion, 0.0);
	MESSAGE("a day on: " << day);
	CHECK(day > 1.0);
	CHECK(day < held);
	CHECK((day - 1.0) / (held - 1.0) > 0.2);
	// stirred, it is uniform again: nothing held
	REQUIRE(t.sim->world().set_stirring(t.top, 1e-3) == Refusal::None);
	run(t, 1, 10.0);
	REQUIRE(t.sim->world().set_stirring(t.top, 0.0) == Refusal::None);
	CHECK(t.sim->profile(t.top, builtin::sodium_ion, 0.0) == doctest::Approx(1.0).epsilon(1e-3));
}

TEST_CASE("sedimentation: SD3 holds a column's field's history to its past, and fires on a field moved in the future and a held field's age under nought (Stage 474)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	t.sim->set_step_seconds(10.0);
	t.sim->step();
	REQUIRE(t.sim->world().set_field(t.top, 100.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	StepTrace trace = t.sim->step();
	REQUIRE(check_SD3(builtin_species(), trace).empty());
	CHECK(trace.meta[static_cast<size_t>(t.top.index)].held_field == doctest::Approx(STANDARD_GRAVITY));
	StepTrace future = trace;
	future.meta[static_cast<size_t>(t.top.index)].field_since = trace.ticks + 1;
	const Violations late = check_SD3(builtin_species(), future);
	REQUIRE_FALSE(late.empty());
	CHECK(late.front().rfind("SD3: ", 0) == 0);
	StepTrace negative = trace;
	negative.meta[static_cast<size_t>(t.top.index)].held_age = -1.0;
	CHECK_FALSE(check_SD3(builtin_species(), negative).empty());
}

TEST_CASE("sedimentation: SD2 holds a column's last mixing to the step, and fires on a trace with it in the future or left behind a stir (Stage 444)") {
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	t.sim->set_step_seconds(10.0);
	REQUIRE(t.sim->world().set_stirring(t.top, 1e-3) == Refusal::None);
	StepTrace trace = t.sim->step();
	REQUIRE(check_SD2(builtin_species(), trace).empty());
	CHECK(trace.meta[static_cast<size_t>(t.top.index)].mixed_ticks == trace.ticks);
	StepTrace behind = trace;
	behind.meta[static_cast<size_t>(t.top.index)].mixed_ticks = trace.ticks - 1; // stirred, yet aged from before the step's end
	const Violations late = check_SD2(builtin_species(), behind);
	REQUIRE_FALSE(late.empty());
	CHECK(late.front().rfind("SD2: ", 0) == 0);
	REQUIRE(t.sim->world().set_stirring(t.top, 0.0) == Refusal::None);
	StepTrace still = t.sim->step();
	REQUIRE(check_SD2(builtin_species(), still).empty());
	still.meta[static_cast<size_t>(t.top.index)].mixed_ticks = still.ticks + 1; // mixed in the future
	CHECK_FALSE(check_SD2(builtin_species(), still).empty());
}

TEST_CASE("sedimentation: a spun salt's sedimentation potential at rest is (RT/F) (sigma_Na - sigma_Cl) / 2 over the column (Stage 444)") {
	// at rest each gap's no-current field is half the difference of its ions' buoyant weights (over RT): the lighter (here
	// sodium, on the table's conventional volumes, H+ nought) held down to the heavier; summed from the top's middle to the
	// foot's (single ions' activities aside: within a tenth)
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 2000, 1000.0);
	const std::vector<Layer> ls = layers_of(t);
	REQUIRE(ls.size() == 1); // (Stage 1041: one cell, the field that holds its ions over its height)
	const SpeciesTable &table = builtin_species();
	const CellState &mid = t.sim->world().snapshot_cell(ls.front().cell);
	double rho = 0.0;
	REQUIRE(liquid_density(table, mid, KELVIN, rho));
	const auto sigma = [&](SpeciesId s) { return (kg_per_mol(s) - partial_molar_volume(table, mid, s, KELVIN) * rho) * field / (GAS_CONSTANT * KELVIN); };
	const double span = ls.front().thick;
	const double expected = GAS_CONSTANT * KELVIN / FARADAY * 0.5 * (sigma(builtin::sodium_ion) - sigma(builtin::chloride_ion)) * span;
	const double volts = t.sim->sedimentation_potential(t.top);
	MESSAGE("sedimentation potential " << volts * 1e3 << " mV, (RT/F) (sigma_Na - sigma_Cl) / 2 over " << span * 100 << " cm: " << expected * 1e3 << " mV");
	CHECK(volts == doctest::Approx(expected).epsilon(0.1));
}

namespace {

// eight equal pours of 0.5 M salt, one uniform column that a field of 100,000 g keeps in its layers: the salt's mean
// height falls as the closed form's for the whole column (its rest exponent half the salt's, each ion's; its diffusion
// Nernst and Hartley's of its two ions), within `within` of its fall, in steps of `seconds`; at first at s a
// (Svedberg's), the profile's ends then holding it to its rest
void sinks_as_closed_form(double seconds, double within) {
	std::vector<Pour> pours(8, Pour{ 1.0, 0.0005 });
	Spun t = tube(pours);
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	const SpeciesTable &table = builtin_species();
	// (Stage 1041: alike, the pours are one cell, the salt within it by its profile)
	const auto mean_height = [&]() {
		const std::vector<Layer> ls = layers_of(t);
		double n = 0.0, nz = 0.0;
		for (const Layer &l : ls) {
			const double q = static_cast<double>(t.sim->world().snapshot_cell(l.cell).amount[static_cast<size_t>(builtin::sodium_ion.index)]);
			const double within = mean_over(l.thick, [&](double z) { return z * t.sim->profile(l.cell, builtin::sodium_ion, z); });
			n += q;
			nz += q * (l.middle - 0.5 * l.thick + within);
		}
		return nz / n;
	};
	const std::vector<Layer> first = layers_of(t);
	REQUIRE(first.size() == 8);
	const double h = first.front().middle + 0.5 * first.front().thick;
	const CellState &one = t.sim->world().snapshot_cell(first[4].cell);
	double rho = 0.0;
	REQUIRE(liquid_density(table, one, KELVIN, rho));
	const auto buoyant = [&](SpeciesId s) { return kg_per_mol(s) - partial_molar_volume(table, one, s, KELVIN) * rho; };
	// (Stage 1041) a concentration's rest is its activity's over d ln a / d ln c: the salt's mean ionic activity read a part
	// in a thousand either side, its concentration its amount over its solution's volume
	const auto scaled = [&](double by) {
		CellState c = one;
		for (const SpeciesId s : { builtin::sodium_ion, builtin::chloride_ion }) {
			c.amount[static_cast<size_t>(s.index)] = static_cast<int64_t>(static_cast<double>(one.amount[static_cast<size_t>(s.index)]) * by);
		}
		return c;
	};
	const CellState up = scaled(1.001), down = scaled(0.999);
	const auto ln_mean = [&](const CellState &c) { return 0.5 * std::log(activity(table, c, builtin::sodium_ion) * activity(table, c, builtin::chloride_ion)); };
	const double slope = (ln_mean(up) - ln_mean(down)) /
			(std::log(1.001 / 0.999) - std::log(cell_liquid_volume(table, up, KELVIN, true) / cell_liquid_volume(table, down, KELVIN, true)));
	MESSAGE("d ln a / d ln c " << slope);
	const double sigma = 0.5 * (buoyant(builtin::sodium_ion) + buoyant(builtin::chloride_ion)) * field / (GAS_CONSTANT * KELVIN) / slope;
	const double dp = diffusion(table, builtin::sodium_ion, KELVIN), dm = diffusion(table, builtin::chloride_ion, KELVIN);
	const double d = 2.0 * dp * dm / (dp + dm) * slope; // (its diffusion the faster by the same)
	const double start = mean_height();
	CHECK(start == doctest::Approx(0.5 * h).epsilon(1e-3));
	double clock = 0.0;
	for (const double tau : { 0.01, 0.05, 0.2 }) { // in h^2 / d
		const double until = tau * h * h / d;
		const int steps = static_cast<int>((until - clock) / seconds + 0.5);
		run(t, steps, seconds);
		clock += steps * seconds;
		const double closed = h * mean_over(h, [&](double z) { return z / h * mason_weaver(sigma, d, h, clock, z); });
		const double now = mean_height();
		MESSAGE("at " << tau << " h^2/d: the salt's mean height fell " << (start - now) * 1e6 << " um, the closed form's " << (start - closed) * 1e6 << " um (Svedberg's s a t "
					   << d * sigma * clock * 1e6 << ")");
		CHECK((start - now) == doctest::Approx(start - closed).epsilon(within));
	}
}

} // namespace

TEST_CASE("sedimentation: a spun column's salt sinks as Mason and Weaver's closed form has it, from Svedberg's s a at first to its rest (Stage 444)") {
	sinks_as_closed_form(250.0, 0.05);
}

TEST_CASE("sedimentation: at steps ten times longer, far past its layers' dz^2 / D, the salt still sinks at diffusion's pace, its column solved implicitly (Stage 452)") {
	// 2,500 s against a layer's dz^2 / D of some 200 s: the explicit gaps, each capped half the way to its rest, held the
	// column's slowest mode to some 1/n^2 a step, whatever the step
	sinks_as_closed_form(2500.0, 0.1);
}

TEST_CASE("sedimentation: a salt spun in a few long steps lands on the rest the short steps reach (Stage 452)") {
	// steps of 20,000 s, past every layer's relaxation: backward Euler's fixed point is the rest itself
	Spun t = tube({ Pour{ 8.0, 0.008 } });
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 150, 2e4);
	CHECK(layered(t) == 1);
	profile_at_rest(t, { builtin::sodium_ion, builtin::chloride_ion }, field, 1.0, 0.02);
}

TEST_CASE("sedimentation: ethanol in a full column of two strengths comes to its rest in long steps (Stage 452)") {
	// four layers of a fifth ethanol over four of water, 100,000 g: what the explicit gaps' caps held back (Stage 444's
	// gate started uniform, in a shorter column)
	std::vector<Pour> pours(4, Pour{ 0.8, 0.0, 0.2 });
	pours.resize(8, Pour{ 1.0, 0.0, 0.0 });
	Spun t = tube(pours);
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 200, 2e4);
	// (Stage 1041) the two strengths alike by now are one cell, its profile at rest; else their link's
	if (layered(t) == 1) {
		profile_at_rest(t, { builtin::ethanol }, field, -1.0, 0.02);
	} else {
		at_rest(t, { builtin::ethanol }, field, -1.0, 0.02);
	}
}

TEST_CASE("sedimentation: dissolved oxygen at rest in a spun tube holds SD1's 2 % (Stage 830; held since Stage 890: its column one cell, its profile at rest)") {
	// the salt's column of Stage 452 under air, run on until its oxygen, which comes in by the top alone, is at rest
	Spun t = tube({ Pour{ 8.0, 0.008 } }, 0, true);
	const double field = 1e5 * STANDARD_GRAVITY;
	REQUIRE(t.sim->world().set_field(t.top, field, 0.0) == Refusal::None);
	run(t, 600, 2e4);
	std::string counts;
	for (const Layer &l : layers_of(t)) {
		counts += " " + std::to_string(t.sim->world().snapshot_cell(l.cell).amount[static_cast<size_t>(builtin::oxygen_aq.index)]);
	}
	// SD1 within 2 %: the salt, the water and the oxygen (Stage 830 had it in layers, its oxygen whole quanta some 25 apart
	// from layer to layer, and printed the miss; the column at rest is one cell with its profile now, and it holds)
	const Violations v = check_SD1(builtin_species(), t.sim->world(), t.top, 0.02);
	MESSAGE("the oxygen's quanta, top down:" << counts << "; SD1's misses (it lists 8 at the most): " << v.size() << (v.empty() ? std::string() : ", the first: " + v.front()));
	CHECK(v.empty());
}
