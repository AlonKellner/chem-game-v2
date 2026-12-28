// A vessel's wall as rings (GAME_SPEC §6, Stage 53): lab/walls.hpp.
#include "lab/walls.hpp"
#include "chem/math.hpp"
#include "lab/tables.hpp"

#include "chem/species.hpp"
#include "chem/thermo.hpp"
#include "lab/walls_data.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <unordered_map>

namespace lab::walls {

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double GRAVITY = chem::STANDARD_GRAVITY; // m/s^2, standard (Stage 420: one constant)
constexpr int SAMPLES = 16; // a ring's integrals, at the middles of as many slices

constexpr double SIGMA = 5.670374419e-8; // W/m^2 K^4, Stefan and Boltzmann's (CODATA 2018, exact from h, c, k)

struct Data {
	double height_cm = 0.5;
	int least = 4, most = 24;
	std::vector<std::pair<double, Air>> air; // by kelvin
	std::vector<std::pair<std::string, std::vector<std::pair<double, double>>>> emittance; // by wall, by kelvin
	Divider divider;
	std::vector<Membrane> membranes; // (Stage 785)
	double dew_per_degree = 0.005, dew_slide = 0.3745; // (Stage 441)
	std::vector<std::pair<std::string, double>> dew_contact; // (Stage 441) by liquid, cos
	std::vector<std::string> hexagonal; // (Stage 441) the species whose deposit is drawn as six-armed crystals
};

const Data &data() {
	static const Data loaded = [] {
		Data d;
		const nlohmann::json j = nlohmann::json::parse(WALLS_JSON);
		const nlohmann::json &r = j.at("rings");
		d.height_cm = r.at("height_mm").get<double>() / 10.0;
		d.least = r.at("least").get<int>();
		d.most = r.at("most").get<int>();
		for (const nlohmann::json &row : j.at("air")) {
			d.air.emplace_back(row.at("kelvin").get<double>(), Air{ row.at("k").get<double>(), row.at("nu").get<double>(), row.at("alpha").get<double>(), row.at("pr").get<double>() });
		}
		const nlohmann::json &dv = j.at("divider");
		d.divider = Divider{ dv.at("thickness_mm").get<double>() * 1e-3, dv.at("porosity").get<double>(), dv.at("formation_factor").get<double>() };
		for (const auto &[id, m] : j.at("membranes").items()) { // (Stage 785; L m-2 h-1 bar-1 to m/(s Pa): 1e-3 / 3600 / 1e5)
			// (Stage 882) or its L_p as a cgs source gives it, cm^3/(dyne s): cm/s at a dyne/cm^2, so 1e-2 m/s at 0.1 Pa, 0.1 m/(s Pa)
			const double lp = m.contains("water_permeability_cm3_dyne_s") ? m.at("water_permeability_cm3_dyne_s").get<double>() * 0.1 :
																			 m.at("water_permeability_lmh_bar").get<double>() * 1e-3 / 3600.0 / 1e5;
			Membrane made{ id, m.at("thickness_um").get<double>() * 1e-6, m.at("formation_factor").get<double>(), lp, m.at("holds_above_g").get<double>(), m.at("reflection").get<double>(), {} };
			const nlohmann::json solutes = m.value("solutes", nlohmann::json::object()); // (held: items() of a temporary dangles)
			for (const auto &[species, x] : solutes.items()) { // (omega mol/(dyne s) to mol/(m^2 s Pa): x 1e5)
				made.solutes.push_back(Membrane::Solute{ species, x.at("omega_mol_dyne_s").get<double>() * 1e5, x.at("reflection").get<double>() });
			}
			d.membranes.push_back(std::move(made));
		}
		const nlohmann::json &dew = j.at("dew");
		d.dew_per_degree = dew.at("coverage_per_degree").get<double>();
		d.dew_slide = dew.at("slide_over_capillary").get<double>();
		for (const auto &[liquid, deg] : dew.at("contact_deg").items()) {
			d.dew_contact.emplace_back(liquid, chem::portable::cos(deg.get<double>() * PI / 180.0));
		}
		for (const auto &[species, habit] : j.at("crystals").items()) {
			if (habit.get<std::string>() == "hexagonal") {
				d.hexagonal.push_back(species);
			}
		}
		for (const auto &[wall, rows] : j.at("emittance").items()) {
			std::vector<std::pair<double, double>> table;
			for (const nlohmann::json &row : rows) {
				table.emplace_back(row.at("kelvin").get<double>(), row.at("e").get<double>());
			}
			d.emittance.emplace_back(wall, std::move(table));
		}
		return d;
	}();
	return loaded;
}

// the integrals over [from, to] of pi (r_o^2 - r_i^2), 2 pi r_i and 2 pi r_o, cm^3 and cm^2
struct Integrals {
	double glass = 0.0, inside = 0.0, outside = 0.0;
};

Integrals integrate_now(const glass::Vessel &v, double from, double to) {
	Integrals out;
	const double dy = (to - from) / SAMPLES;
	for (int k = 0; k < SAMPLES; ++k) {
		const double y = from + (k + 0.5) * dy, ro = v.radius_outside(y), ri = v.radius_inside(y);
		out.glass += PI * std::max(ro * ro - ri * ri, 0.0) * dy;
		out.inside += 2.0 * PI * ri * dy;
		out.outside += 2.0 * PI * ro * dy;
	}
	return out;
}

// (Stage 924) the inside's (or the outside's) face between two heights along its slope, cm^2: 2 pi r ds, ds = dy sqrt(1 +
// r'^2), at the middles of SLOPED slices (a bowl's face lies nearer flat than standing)
constexpr int SLOPED = 64;
double sloped(const glass::Vessel &v, double from, double to, bool inside) {
	double out = 0.0;
	if (!(to > from)) {
		return 0.0;
	}
	const double dy = (to - from) / SLOPED;
	const auto r = [&](double y) { return inside ? v.radius_inside(y) : v.radius_outside(y); };
	for (int k = 0; k < SLOPED; ++k) {
		const double a = from + k * dy, b = a + dy, ra = r(a), rb = r(b);
		out += PI * (ra + rb) * std::sqrt(dy * dy + (rb - ra) * (rb - ra)); // (a frustum's side)
	}
	return out;
}

// (Stage 591) the same, kept by thread for the vessels glass::find keeps: a step asks for its walls' stretches and its knots'
// insides again and again (its cells, its knots, its holds, its faces), each sixteen of the glass's radii; the same
// numbers, worked out once
Integrals integrate(const glass::Vessel &v, double from, double to) {
	if (!glass::kept(&v)) {
		return integrate_now(v, from, to);
	}
	struct Key {
		const glass::Vessel *v;
		double from, to;
		bool operator==(const Key &) const = default;
	};
	struct Hash {
		size_t operator()(const Key &k) const {
			const size_t a = std::hash<const void *>{}(k.v), b = std::hash<double>{}(k.from), c = std::hash<double>{}(k.to);
			// (Stage 896) mixed in 64 bits, a size_t of it: 32 bits on the web's wasm (a bucket's hash, no result)
			return static_cast<size_t>((static_cast<uint64_t>(a) * 0x9e3779b97f4a7c15ull) ^ (static_cast<uint64_t>(b) + 0x7f4a7c15ull + (static_cast<uint64_t>(a) << 6)) ^
					(static_cast<uint64_t>(c) * 0xff51afd7ed558ccdull));
		}
	};
	thread_local std::unordered_map<Key, Integrals, Hash> memo;
	const Key key{ &v, from, to };
	if (const auto at = memo.find(key); at != memo.end()) {
		return at->second;
	}
	if (memo.size() >= 16384) {
		memo.clear(); // (a bound: a split that wanders asks for new stretches without end)
	}
	const Integrals out = integrate_now(v, from, to);
	memo.emplace(key, out);
	return out;
}

} // namespace

const Divider &divider() {
	return data().divider;
}

double foot_made(const glass::Vessel &v) {
	// up from the inside's lowest point in steps of a thousandth of its height, to where its radius rises less than it
	// climbs (no higher than half its height)
	const double step = 1e-3 * v.height, most = v.floor + 0.5 * (v.height - v.floor);
	double y = v.floor;
	while (y + step < most && v.radius_inside(y + step) - v.radius_inside(std::max(y, v.floor + 1e-6 * v.height)) > step) {
		y += step;
	}
	return y;
}

// (Stage 924) kept for the thread, for every vessel it is asked of: the walk above is up to 500 steps, each asking the
// inside's radius twice, and every wall this lab cuts asks for it.
// WHAT THE COST WAS. What this replaces kept the same answer, but only after asking glass::kept(&v) whether it might --
// once to look the answer up and again to write it down. That question is not free: it is a 64-slot thread_local cache
// and, whenever those slots miss, a mutex and a scan of every vessel ever made (glassware.cpp:757-769). Taking the
// question away is the whole of this mend, and it is what brings specific_heat back under its ceiling from 3.36 times
// its recorded work at 100x. (An earlier draft of this comment said specific_heat's vessels were not glass::find's own
// shapes and so were never kept at all. That was wrong: they are find's, every one. The cost was asking, not walking.)
// WHY THE ADDRESS IS A SAFE KEY, which is the only thing that makes this sound. Every vessel a wall is cut for comes
// from glass::find (lab_impl.hpp's syringe_of, thermometer_of, outlet_of and the rest all call it), and find pushes
// what it makes into a static vector of unique_ptr that is never emptied (glassware.cpp:772-797), so a vessel lives as
// long as the program and its address is never handed out again. Checked, not assumed: an assertion that every vessel
// reaching here satisfies glass::kept fired 0 times over specific_heat's cases on a runner, and the figure a wrong
// floor would move is unmoved -- magnesium_oxide reads all_steps 9652 with this cache and 9652 with no cache at all.
// I tried keying it on the inside's chain instead, as Vessel::widest does, so that a freed address could not matter --
// it made twelve experiments dearer, not one cheaper, because a chain compared against 32 kept chains on every wall cut
// costs more than the walk it saves. widest can afford that; a wall cut cannot.
double foot(const glass::Vessel &v) {
	static thread_local std::map<const glass::Vessel *, double> kept;
	const auto at = kept.find(&v);
	return at != kept.end() ? at->second : kept.emplace(&v, foot_made(v)).first->second;
}

const Membrane *membrane(std::string_view id) {
	for (const Membrane &m : data().membranes) {
		if (m.id == id) {
			return &m;
		}
	}
	return nullptr;
}

namespace {
std::vector<Ring> rings_made(const glass::Vessel &v);
} // namespace

std::vector<Ring> rings_of(const glass::Vessel &v) {
	// (Stage 591) kept by thread for the vessels glass::find keeps: a step asks for them in every wall's stretch
	if (!glass::kept(&v)) {
		return rings_made(v);
	}
	static thread_local std::map<const glass::Vessel *, std::vector<Ring>> made;
	auto found = made.find(&v);
	if (found == made.end()) {
		found = made.emplace(&v, rings_made(v)).first;
	}
	return found->second;
}

namespace {
std::vector<Ring> rings_made(const glass::Vessel &v) {
	const Data &d = data();
	std::vector<Ring> out;
	const double nudge = 1e-6 * v.height, top = foot(v);
	// the floor: the glass under its top (Stage 924: a round bottom's bowl), its inside the inside floor's disc and the
	// bowl's face along its slope, its outside its base and its side along theirs
	{
		Ring f;
		f.floor = true;
		f.from = 0.0;
		f.to = top;
		// (its glass under its inside's lowest point, then its bowl's in eight: a corner's round changes its radius fast)
		Integrals i = integrate(v, 0.0, v.floor);
		for (int k = 0; k < 8; ++k) {
			i.glass += integrate(v, v.floor + (top - v.floor) * k / 8.0, v.floor + (top - v.floor) * (k + 1) / 8.0).glass;
		}
		const double ri = v.radius_inside(v.floor + nudge), ro = v.radius_outside(top - nudge), rim = v.radius_inside(top - nudge),
					 base = v.radius_outside(nudge);
		f.glass_cm3 = i.glass;
		f.inside_cm2 = PI * ri * ri + sloped(v, v.floor + nudge, top, true);
		f.outside_cm2 = PI * base * base + sloped(v, nudge, top, false);
		f.across_cm2 = PI * std::max(ro * ro - rim * rim, 0.0);
		f.radius = std::max(rim, ri);
		f.thickness_cm = v.floor;
		f.base_cm2 = PI * base * base;
		out.push_back(f);
	}
	const double span = v.height - top;
	const int n = std::clamp(static_cast<int>(std::lround(span / d.height_cm)), d.least, d.most);
	for (int k = 0; k < n; ++k) {
		Ring r;
		r.from = top + span * k / n;
		r.to = top + span * (k + 1) / n;
		const Integrals i = integrate(v, r.from, r.to);
		r.glass_cm3 = i.glass;
		r.inside_cm2 = i.inside;
		r.outside_cm2 = i.outside;
		const double ro = v.radius_outside(r.to - nudge), ri = v.radius_inside(r.to - nudge);
		r.across_cm2 = PI * std::max(ro * ro - ri * ri, 0.0);
		r.radius = v.radius_inside(0.5 * (r.from + r.to));
		const double middle = 0.5 * (r.from + r.to);
		r.thickness_cm = std::max(v.radius_outside(middle) - v.radius_inside(middle), 0.0);
		out.push_back(r);
	}
	return out;
}
} // namespace

// (Stage 591) a vessel's wall from its floor to its brim, its glass and its surfaces under each of WALL_TABLE heights,
// worked out once a shape (they live as long as the program) and kept for the thread
namespace {
constexpr int WALL_TABLE = 512;
struct Cumulative {
	double floor = 0.0, height = 0.0;
	std::vector<double> glass, inside, outside; // under floor + (height - floor) k / WALL_TABLE
};
Cumulative cumulative_made(const glass::Vessel &v) {
	{
		Cumulative c;
		c.floor = foot(v);
		c.height = v.height;
		c.glass.assign(WALL_TABLE + 1, 0.0);
		c.inside.assign(WALL_TABLE + 1, 0.0);
		c.outside.assign(WALL_TABLE + 1, 0.0);
		const double dy = (v.height - c.floor) / WALL_TABLE;
		for (size_t k = 0; k < static_cast<size_t>(WALL_TABLE); ++k) {
			const Integrals i = integrate(v, c.floor + dy * static_cast<double>(k), c.floor + dy * static_cast<double>(k + 1));
			c.glass[k + 1] = c.glass[k] + i.glass;
			c.inside[k + 1] = c.inside[k] + i.inside;
			c.outside[k + 1] = c.outside[k] + i.outside;
		}
		return c;
	}
}
// (kept by its address for a vessel glass::find keeps alone: another's address may be a later vessel's)
std::shared_ptr<const Cumulative> cumulative(const glass::Vessel &v) {
	if (!glass::kept(&v)) {
		return std::make_shared<const Cumulative>(cumulative_made(v));
	}
	static thread_local std::map<const glass::Vessel *, std::shared_ptr<const Cumulative>> kept;
	auto found = kept.find(&v);
	if (found == kept.end()) {
		found = kept.emplace(&v, std::make_shared<const Cumulative>(cumulative_made(v))).first;
	}
	return found->second;
}
// a table's value under a height, linear between its rows
double under(const Cumulative &c, const std::vector<double> &column, double y) {
	const double u = std::clamp((y - c.floor) / std::max(c.height - c.floor, 1e-12), 0.0, 1.0) * WALL_TABLE;
	const int k = std::min(static_cast<int>(u), WALL_TABLE - 1);
	return column[static_cast<size_t>(k)] + (u - k) * (column[static_cast<size_t>(k) + 1] - column[static_cast<size_t>(k)]);
}
Ring stretch(const glass::Vessel &v, const Cumulative &c, double from, double to) {
	const double nudge = 1e-6 * v.height;
	Ring r;
	r.from = from;
	r.to = to;
	r.glass_cm3 = under(c, c.glass, to) - under(c, c.glass, from);
	r.inside_cm2 = under(c, c.inside, to) - under(c, c.inside, from);
	r.outside_cm2 = under(c, c.outside, to) - under(c, c.outside, from);
	const double ro = v.radius_outside(to - nudge), ri = v.radius_inside(to - nudge);
	r.across_cm2 = PI * std::max(ro * ro - ri * ri, 0.0);
	const double middle = 0.5 * (from + to);
	r.radius = v.radius_inside(middle);
	r.thickness_cm = std::max(v.radius_outside(middle) - v.radius_inside(middle), 0.0);
	return r;
}
} // namespace

namespace {
std::vector<Ring> rings_at_made(const glass::Vessel &v, double split);
} // namespace

std::vector<Ring> rings_at(const glass::Vessel &v, double split) {
	// (Stage 591) the last few asked, kept by thread for the vessels glass::find keeps: a step asks its wall as it stands of
	// its cells, its knots, its holds and its faces, the same split each time
	if (!glass::kept(&v)) {
		return rings_at_made(v, split);
	}
	struct Asked {
		const glass::Vessel *v = nullptr;
		double split = 0.0;
		std::vector<Ring> rings;
	};
	constexpr size_t LAST = 16;
	static thread_local std::array<Asked, LAST> last;
	static thread_local size_t next = 0;
	for (const Asked &a : last) {
		if (a.v == &v && a.split == split) {
			return a.rings;
		}
	}
	Asked &a = last[next++ % LAST];
	a = Asked{ &v, split, rings_at_made(v, split) };
	return a.rings;
}

namespace {
std::vector<Ring> rings_at_made(const glass::Vessel &v, double split) {
	std::vector<Ring> out{ rings_of(v).front() };
	const std::shared_ptr<const Cumulative> held = cumulative(v);
	const Cumulative &c = *held;
	const double at = std::clamp(split, c.floor + LEAST_CM, std::max(v.height - LEAST_CM, c.floor + LEAST_CM));
	out.push_back(stretch(v, c, c.floor, at));
	out.push_back(stretch(v, c, at, v.height));
	return out;
}
} // namespace

double split_of(const glass::Vessel &v, double wet_share) {
	// the height under which the wall (floor to brim) holds that share of its glass
	const std::shared_ptr<const Cumulative> held = cumulative(v);
	const Cumulative &c = *held;
	const double want = std::clamp(wet_share, 0.0, 1.0) * c.glass.back();
	const auto it = std::lower_bound(c.glass.begin(), c.glass.end(), want);
	if (it == c.glass.begin()) {
		return c.floor;
	}
	if (it == c.glass.end()) {
		return v.height;
	}
	const size_t k = static_cast<size_t>(it - c.glass.begin());
	const double a = c.glass[k - 1], b = c.glass[k], u = b > a ? (want - a) / (b - a) : 0.0;
	return c.floor + (v.height - c.floor) * (static_cast<double>(k - 1) + u) / WALL_TABLE;
}

double knot_from(const glass::Vessel &v, size_t j) {
	const double top = foot(v);
	return top + (v.height - top) * static_cast<double>(std::min(j, KNOTS)) / static_cast<double>(KNOTS);
}

const std::vector<Ring> &knots_of(const glass::Vessel &v) {
	static thread_local std::map<const glass::Vessel *, std::vector<Ring>> cut;
	auto found = cut.find(&v);
	if (found == cut.end() || !glass::kept(&v)) { // (kept by its address for a vessel glass::find keeps alone)
		const std::shared_ptr<const Cumulative> held = cumulative(v);
		std::vector<Ring> out{ rings_of(v).front() };
		for (size_t j = 0; j < KNOTS; ++j) {
			out.push_back(stretch(v, *held, knot_from(v, j), knot_from(v, j + 1)));
		}
		found = cut.insert_or_assign(&v, std::move(out)).first;
	}
	return found->second;
}

const std::vector<Ring> &rings_kept(const glass::Vessel &v) {
	static thread_local std::map<const glass::Vessel *, std::pair<uint64_t, std::vector<Ring>>> cut;
	auto found = cut.find(&v);
	if (found == cut.end() || found->second.first != v.serial.id) { // (Stage 1623: another vessel made where one lay is not it)
		found = cut.insert_or_assign(&v, std::make_pair(v.serial.id, rings_of(v))).first;
	}
	return found->second.second;
}

double inside_between(const glass::Vessel &v, double from, double to) {
	return to > from ? integrate(v, from, to).inside : 0.0;
}

double nusselt(double rayleigh, double prandtl) {
	const double ra = std::max(rayleigh, 0.0);
	const double shape = 1.0 + chem::portable::pow(0.492 / prandtl, 9.0 / 16.0);
	if (ra <= 1e9) {
		return 0.68 + 0.670 * chem::portable::pow(ra, 0.25) * chem::portable::pow(shape, -4.0 / 9.0); // (8.13a)
	}
	const double root = 0.825 + 0.387 * chem::portable::pow(ra, 1.0 / 6.0) / chem::portable::pow(shape, 8.0 / 27.0); // (8.13b)
	return root * root;
}

Air air_at(double kelvin) {
	const auto &rows = data().air;
	if (kelvin <= rows.front().first) {
		return rows.front().second;
	}
	if (kelvin >= rows.back().first) {
		return rows.back().second;
	}
	size_t k = 0;
	while (k + 2 < rows.size() && rows[k + 1].first < kelvin) {
		++k;
	}
	const double f = (kelvin - rows[k].first) / (rows[k + 1].first - rows[k].first);
	const Air &a = rows[k].second, &b = rows[k + 1].second;
	return Air{ a.k + (b.k - a.k) * f, a.nu + (b.nu - a.nu) * f, a.alpha + (b.alpha - a.alpha) * f, a.pr + (b.pr - a.pr) * f };
}

double into_water(double height_m, double wall_k, double fluid_k, const chem::CellState *liquid, const chem::SpeciesTable *table) {
	if (!(height_m > 0.0)) {
		return 0.0;
	}
	const chem::SpeciesTable &t = table_of(table); // (Stage 148)
	const chem::SolventPoint w = liquid != nullptr ? chem::cell_liquid_at(t, *liquid, 0.5 * (wall_k + fluid_k)) : chem::solvent_at(t, 0.5 * (wall_k + fluid_k));
	if (!(w.k > 0.0) || !(w.nu > 0.0) || !(w.alpha > 0.0)) {
		return 0.0;
	}
	double ra = GRAVITY * std::fabs(w.beta) * std::fabs(wall_k - fluid_k) * height_m * height_m * height_m / (w.nu * w.alpha);
	const double densest = densest_span(wall_k, fluid_k, liquid, table); // (Stage 411: nought, and Boussinesq's bits, but across water's densest)
	if (densest > 0.0) {
		ra += GRAVITY * densest * height_m * height_m * height_m / (w.nu * w.alpha);
	}
	return nusselt(ra, w.pr) * w.k / height_m;
}

double mass_coefficient(double h, double rho_cp, double lewis) {
	return h > 0.0 && rho_cp > 0.0 && lewis > 0.0 ? h / (rho_cp * chem::portable::pow(lewis, 2.0 / 3.0)) : 0.0;
}

double mass_coefficient_in_air(double h, double kelvin, double diffusion) {
	const Air a = air_at(kelvin);
	return diffusion > 0.0 && a.alpha > 0.0 ? mass_coefficient(h, a.k / a.alpha, a.alpha / diffusion) : 0.0;
}

double layer_drive(double wall_k, double fluid_k, double film_beta, const chem::CellState *liquid, const chem::SpeciesTable *table) {
	return std::fabs(film_beta) * std::fabs(wall_k - fluid_k) + densest_span(wall_k, fluid_k, liquid, table);
}

double densest_span(double wall_k, double fluid_k, const chem::CellState *liquid, const chem::SpeciesTable *table) {
	const double lo = std::min(wall_k, fluid_k), hi = std::max(wall_k, fluid_k);
	const chem::SpeciesTable &t = table_of(table);
	if (!(hi > lo) || !(lo < expansion_turns_k(t))) {
		return 0.0;
	}
	const auto beta_at = [&](double k) { return liquid != nullptr ? chem::cell_liquid_at(t, *liquid, k).beta : chem::solvent_at(t, k).beta; };
	const double at_lo = beta_at(lo), at_hi = beta_at(hi);
	if ((at_lo < 0.0) == (at_hi < 0.0)) {
		return 0.0;
	}
	// its densest water within the layer, where its expansion turns (straight between its ends): the span on each side of
	// it; the layer's whole span the larger, Boussinesq's their difference, so the lesser added
	const double a = std::fabs(at_lo), b = std::fabs(at_hi), densest = lo + (hi - lo) * a / (a + b);
	return 0.5 * std::min(a * (densest - lo), b * (hi - densest));
}

double expansion_turns_k(const chem::SpeciesTable &table) {
	double turns = 0.0;
	const auto scan = [&turns](const std::vector<chem::SolventPoint> &rows) {
		for (size_t i = 1; i < rows.size(); ++i) {
			turns = (rows[i - 1].beta < 0.0) != (rows[i].beta < 0.0) ? std::max(turns, rows[i].kelvin) : turns;
		}
	};
	scan(table.solution().solvent);
	for (const chem::LiquidDef &l : table.solution().liquids) {
		scan(l.solvent);
	}
	return turns;
}

double into_air(double height_m, double wall_k, double fluid_k) {
	if (!(height_m > 0.0)) {
		return 0.0;
	}
	const double film = 0.5 * (wall_k + fluid_k);
	const Air a = air_at(film);
	const double ra = GRAVITY / film * std::fabs(wall_k - fluid_k) * height_m * height_m * height_m / (a.nu * a.alpha); // (an ideal gas: beta = 1 / T)
	return nusselt(ra, a.pr) * a.k / height_m;
}

double under_disc(double diameter_m, double wall_k, double air_k) {
	if (!(diameter_m > 0.0) || !(wall_k > 0.0) || !(air_k > 0.0)) {
		return 0.0;
	}
	const double film = 0.5 * (wall_k + air_k);
	const Air a = air_at(film);
	const double g = GRAVITY / film * std::fabs(wall_k - air_k) / (a.nu * a.alpha); // (an ideal gas: beta = 1 / T)
	if (wall_k >= air_k) { // warmer, facing down: stable (8.39)
		const double ra = g * diameter_m * diameter_m * diameter_m;
		return 0.82 * chem::portable::pow(ra, 0.2) * chem::portable::pow(a.pr, 0.034) * a.k / diameter_m;
	}
	const double l = 0.25 * diameter_m, ra = g * l * l * l; // colder, facing down: unstable, over L* = A/P
	return unstable_plate(ra, a.pr) * a.k / l;
}

double unstable_plate(double ra, double pr) {
	if (!(ra > 0.0)) {
		return 0.0;
	}
	if (ra >= 1e7) {
		return 0.14 * chem::portable::cbrt(ra) * (1.0 + 0.0107 * pr) / (1.0 + 0.01 * pr); // (8.35)
	}
	const double nu = 0.560 * chem::portable::pow(ra, 0.25) / chem::portable::pow(1.0 + chem::portable::pow(0.492 / pr, 9.0 / 16.0), 4.0 / 9.0); // (8.37a)
	return 1.4 / chem::portable::log(1.0 + 1.4 / nu); // (8.37b: the boundary layers' thickness, at every Nu: Stage 73)
}

double emittance(std::string_view wall, double kelvin) {
	for (const auto &[name, rows] : data().emittance) {
		if (name != wall || rows.empty()) {
			continue;
		}
		if (kelvin <= rows.front().first) {
			return rows.front().second;
		}
		if (kelvin >= rows.back().first) {
			return rows.back().second;
		}
		size_t k = 0;
		while (k + 2 < rows.size() && rows[k + 1].first < kelvin) {
			++k;
		}
		const double f = (kelvin - rows[k].first) / (rows[k + 1].first - rows[k].first);
		return rows[k].second + (rows[k + 1].second - rows[k].second) * f;
	}
	return 0.0;
}

double radiation(double e, double wall_k, double room_k) {
	return e * SIGMA * (wall_k * wall_k + room_k * room_k) * (wall_k + room_k);
}

double disc_view(double r1, double r2, double gap) {
	if (!(r1 > 0.0) || !(r2 > 0.0)) {
		return 0.0;
	}
	const double x = r2 / r1;
	if (!(gap > 1e-9 * r1)) {
		return std::min(1.0, x * x);
	}
	const double R1 = r1 / gap, R2 = r2 / gap, S = 1.0 + (1.0 + R2 * R2) / (R1 * R1);
	return std::clamp(0.5 * (S - std::sqrt(std::max(S * S - 4.0 * x * x, 0.0))), 0.0, 1.0);
}

namespace {
struct Complex {
	double re = 0.0, im = 0.0;
};
Complex operator+(Complex a, Complex b) { return { a.re + b.re, a.im + b.im }; }
Complex operator-(Complex a, Complex b) { return { a.re - b.re, a.im - b.im }; }
Complex operator*(Complex a, Complex b) { return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re }; }
Complex operator/(Complex a, Complex b) {
	const double d = b.re * b.re + b.im * b.im;
	return { (a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d };
}
Complex root(Complex z) { // the principal one
	const double r = std::sqrt(z.re * z.re + z.im * z.im), im = std::sqrt(std::max(0.5 * (r - z.re), 0.0));
	return { std::sqrt(std::max(0.5 * (r + z.re), 0.0)), z.im < 0.0 ? -im : im };
}
double magnitude2(Complex z) { return z.re * z.re + z.im * z.im; }
} // namespace

double hemispherical_emittance(double n, double k) {
	constexpr int STEPS = 256;
	const Complex index{ n, k }, index2 = index * index;
	double sum = 0.0;
	for (int i = 0; i < STEPS; ++i) {
		const double mu = (i + 0.5) / STEPS;
		const Complex incident{ mu, 0.0 }, refracted = root(Complex{ 1.0, 0.0 } - Complex{ 1.0 - mu * mu, 0.0 } / index2);
		const Complex s = (incident - index * refracted) / (incident + index * refracted);
		const Complex p = (index * incident - refracted) / (index * incident + refracted);
		sum += (1.0 - 0.5 * (magnitude2(s) + magnitude2(p))) * mu;
	}
	return std::clamp(2.0 * sum / STEPS, 0.0, 1.0);
}

double exchange_fr(double depth_over_width) {
	const double r = std::max(depth_over_width, 0.0), r3 = r * r * r;
	const double a = 1.0 + 400.0 * r3;
	return 0.055 * chem::portable::pow(a, 1.0 / 6.0) / chem::portable::cbrt(1.0 + 0.00527 * std::sqrt(a) * chem::portable::pow(r3 * r3 + 117.0 * r * r, 0.75));
}

double exchange_flow(double width_m, double depth_m, double rho_below, double rho_above) {
	if (!(width_m > 0.0) || !(rho_above > rho_below) || !(rho_below > 0.0)) {
		return 0.0;
	}
	constexpr double G = chem::STANDARD_GRAVITY;
	const double reduced = G * (rho_above - rho_below) / (0.5 * (rho_above + rho_below));
	return exchange_fr(depth_m / width_m) * width_m * width_m * std::sqrt(reduced * width_m);
}

double exchange_left(double net_m3_s, double width_m, double rho_below, double rho_above) {
	if (!(net_m3_s > 0.0)) {
		return 1.0;
	}
	if (!(width_m > 0.0) || !(rho_above > rho_below) || !(rho_below > 0.0)) {
		return 0.0;
	}
	constexpr double G = chem::STANDARD_GRAVITY, CD = 0.61, CS = 0.754;
	const double flood = CD * CS * std::sqrt(G * (rho_above - rho_below) * chem::portable::pow(width_m, 5.0) / rho_below);
	const double share = net_m3_s / flood;
	return share >= 1.0 ? 0.0 : 1.0 - share * share;
}

double exchange_flow_turned(double width_m, double depth_m, double rho_inside, double rho_room, double turn) {
	const double c = chem::portable::cos(turn), s = chem::portable::sin(turn);
	// level: the lighter under (upright, the inside; upside down, the room's air), weighted by how level it is
	double level = c > 0.0 ? exchange_flow(width_m, depth_m, rho_inside, rho_room) : c < 0.0 ? exchange_flow(width_m, depth_m, rho_room, rho_inside) : 0.0;
	if (std::abs(c) < 1.0) {
		level *= std::abs(c);
	}
	if (!(width_m > 0.0) || !(s > 0.0) || !(rho_inside > 0.0) || !(rho_room > 0.0) || rho_inside == rho_room) {
		return level;
	}
	constexpr double G = chem::STANDARD_GRAVITY, CD = 0.61, HALF_BETA = 0.47928;
	const double reduced = G * std::abs(rho_inside - rho_room) / (0.5 * (rho_inside + rho_room)), a = 0.5 * width_m;
	const double orifice = 2.0 * HALF_BETA * CD * std::sqrt(2.0 * reduced * s) * a * a * std::sqrt(a);
	return std::max(level, orifice);
}

double bed_conductivity(double fluid, double solid, double porosity, double shape) {
	if (!(fluid > 0.0) || !(porosity >= 0.0 && porosity < 1.0)) {
		return 0.0;
	}
	if (!(porosity > 0.0)) {
		return solid > 0.0 ? solid : fluid; // (Stage 554: no pores left, the solid itself)
	}
	if (!(solid > fluid)) {
		return fluid;
	}
	const double lambda = fluid / solid; // the fluid's over the solid's (Kandula's lambda)
	const double b = shape * chem::portable::pow((1.0 - porosity) / porosity, 10.0 / 9.0);
	const double n = 1.0 - lambda * b, root = std::sqrt(1.0 - porosity);
	if (std::fabs(n) < 1e-3) {
		// (Stage 554) where its terms each grow without end and cancel: their sum's first terms in n
		return fluid * (1.0 - root + 2.0 * root * (0.5 + (1.0 - lambda) * b * (1.0 / 3.0 + 0.25 * n)));
	}
	const double core = (1.0 - lambda) * b / (n * n) * chem::portable::log(1.0 / (lambda * b)) - 0.5 * (b + 1.0) - (b - 1.0) / n;
	return fluid * (1.0 - root + 2.0 * root / n * core);
}

// (Stage 441) a cap of contact angle theta: its volume over its base's area, over its base's radius
namespace {
double cap_depth(double cos_theta) {
	const double c = std::clamp(cos_theta, -0.999, 1.0), sin2 = 1.0 - c * c, sin3 = sin2 * std::sqrt(sin2);
	return sin3 > 0.0 ? (2.0 - 3.0 * c + c * c * c) / (3.0 * sin3) : 0.0;
}
double degrees(double cos_theta) {
	return chem::portable::acos(std::clamp(cos_theta, -1.0, 1.0)) * 180.0 / PI;
}
} // namespace

double dew_coverage(double cos_theta) {
	return std::clamp(1.0 - data().dew_per_degree * degrees(cos_theta), 0.0, 1.0);
}

double dew_hold_m(double tension, double density, double cos_theta) {
	if (!(tension > 0.0) || !(density > 0.0)) {
		return 0.0;
	}
	const double slide = data().dew_slide * std::sqrt(tension / (density * GRAVITY));
	return dew_coverage(cos_theta) * slide * cap_depth(cos_theta);
}

double dew_radius_m(double depth_m, double cos_theta) {
	const double per = dew_coverage(cos_theta) * cap_depth(cos_theta);
	return per > 0.0 && depth_m > 0.0 ? depth_m / per : 0.0;
}

bool hexagonal(std::string_view species) {
	return std::find(data().hexagonal.begin(), data().hexagonal.end(), species) != data().hexagonal.end();
}

double dew_cos(std::string_view liquid, double own) {
	for (const auto &[id, c] : data().dew_contact) {
		if (id == liquid) {
			return c;
		}
	}
	return own;
}

} // namespace lab::walls
