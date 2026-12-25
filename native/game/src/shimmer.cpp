// Heat shimmer (GAME_SPEC §12.5, Heat shimmer; Stage 319): what each flame's shimmer is drawn by.
#include "lab/shimmer.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "lab/cloud.hpp"
#include "lab/flame.hpp"
#include "lab/plume.hpp"
#include "lab/shimmer_data.hpp"
#include "lab/tables.hpp"
#include "lab/walls.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>
#include <map>

namespace lab::shimmer {

namespace pm = chem::portable;

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(SHIMMER_JSON);
		o.refractivity = j.at("air").at("refractivity").get<double>();
		o.kelvin = j.at("air").at("kelvin").get<double>();
		o.lit_share = j.at("tip").at("lit_share").get<double>();
		o.radiant_premixed = j.at("bunsen").at("radiant_premixed").get<double>();
		o.radiant_diffusion = j.at("bunsen").at("radiant_diffusion").get<double>();
		o.layer_thickness = j.at("layer").at("thickness").get<double>();
		o.layer_pr_offset = j.at("layer").at("pr_offset").get<double>();
		o.layer_speed = j.at("layer").at("speed").get<double>();
		o.draught_m_s = j.at("gases").at("draught_m_s").get<double>();
		o.aid_per_m = j.at("aid").at("per_m").get<double>();
		o.britter = j.at("gases").at("britter").get<double>();
		return o;
	}();
	return c;
}

double refractivity(double kelvin) {
	const Constants &c = constants();
	return kelvin > 0.0 ? c.refractivity * c.kelvin / kelvin : 0.0;
}

namespace {

constexpr double GAS_R = 8.314462618, AVOGADRO = 6.02214076e23, ATM = 101325.0;

// (Stage 706) each gas's molar refractivity (m^3/mol), and the room's dry air's
struct Gases {
	std::map<std::string, double, std::less<>> by_id;
	double air = 0.0;
	std::map<std::string, std::array<double, 3>, std::less<>> aid;
};

const Gases &gases() {
	static const Gases g = [] {
		Gases o;
		const nlohmann::json j = nlohmann::json::parse(SHIMMER_JSON);
		const nlohmann::json &gs = j.at("gases");
		const double molar_m3 = GAS_R * gs.at("kelvin").get<double>() / gs.at("pa").get<double>(); // (its index's conditions)
		const Constants &c = constants();
		o.air = c.refractivity * GAS_R * c.kelvin / ATM; // (Edlen's standard air: its temperature, one atmosphere)
		for (const auto &[id, v] : gs.at("refractivity").items()) {
			o.by_id[id] = v.get<double>() * molar_m3;
		}
		for (const auto &[id, v] : gs.at("polarizability_a3").items()) {
			o.by_id[id] = 2.0 * 3.14159265358979323846 * AVOGADRO * v.get<double>() * 1e-30; // (cubic angstroms)
		}
		for (const auto &id : gs.at("unknown")) {
			o.by_id[id.get<std::string>()] = o.air;
		}
		for (const auto &[id, v] : j.at("aid").at("colours").items()) {
			o.aid[id] = { v.at(0).get<double>(), v.at(1).get<double>(), v.at(2).get<double>() };
		}
		return o;
	}();
	return g;
}

// 0 at 0, 1 from 1 on, smooth between (its slope none at either end)
double ease(double x) {
	const double t = std::clamp(x, 0.0, 1.0);
	return t * t * (3.0 - 2.0 * t);
}

} // namespace

double molar_refractivity(std::string_view species) {
	const auto it = gases().by_id.find(species);
	return it != gases().by_id.end() ? it->second : gases().air;
}

double air_molar_refractivity() {
	return gases().air;
}

bool aid_colour(std::string_view species, std::array<double, 3> &rgb) {
	const auto it = gases().aid.find(species);
	if (it == gases().aid.end()) {
		return false;
	}
	rgb = it->second;
	return true;
}

Mouth mouth_of(const cloud::Source &src) {
	Mouth m;
	const double room_k = src.room_k > 0.0 ? src.room_k : constants().kelvin;
	const double pa = src.pressure_pa > 0.0 ? src.pressure_pa : ATM;
	const double mouth_k = src.mouth_k > 0.0 ? src.mouth_k : room_k;
	const double air = air_molar_refractivity(), air_kg_mol = GAS_R / plume::constants().r_air;
	const chem::SpeciesTable &table = table_of(src.table);
	double x = 0.0, xr = 0.0, xm = 0.0; // its gas's: the fractions sent, their refractivity's and their mass's shares
	double out = 0.0, tinted = 0.0; // (the moles it sends a second, and those of a gas with an aid's colour)
	for (const cloud::Source::Gas &g : src.gases) {
		if (!table.has(chem::SpeciesId{ g.species })) {
			continue;
		}
		const chem::SpeciesId id{ g.species };
		const double r = molar_refractivity(table.species(id).id), kg_mol = static_cast<double>(table.molar_mass_ug(id)) * 1e-9;
		m.index_m3_s += g.mol_s * (r - air);
		m.out_m3_s += std::max(g.mol_s, 0.0) * GAS_R * room_k / pa;
		out += std::max(g.mol_s, 0.0);
		if (std::array<double, 3> rgb{}; g.mol_s > 0.0 && aid_colour(table.species(id).id, rgb)) {
			tinted += g.mol_s;
			for (size_t k = 0; k < 3; ++k) {
				m.tint[k] += g.mol_s * rgb[k];
			}
		}
		x += g.x_mouth;
		xr += g.x_mouth * r;
		xm += g.x_mouth * kg_mol;
	}
	for (double &c : m.tint) {
		c = tinted > 0.0 ? c / tinted : 0.0;
	}
	m.tinted = out > 0.0 ? tinted / out : 0.0;
	m.heavy_kg_s = -src.light_kg_s;
	m.heat_w = src.sensible_w;
	m.radius_m = src.mouth_m;
	// its own gas, the rest of its moles the room's air: its index and density over the room's air's
	const double rest = std::max(1.0 - x, 0.0);
	m.index = (xr + rest * air) * pa / (GAS_R * mouth_k) - air * pa / (GAS_R * room_k);
	m.delta = 1.0 - (xm + rest * air_kg_mol) / air_kg_mol * room_k / mouth_k;
	return m;
}

// its light: premixed's share with its primary air wide open, a diffusion flame's with none, between as its air's share
double bunsen_light(double air) {
	const Constants &c = constants();
	return c.radiant_diffusion + (c.radiant_premixed - c.radiant_diffusion) * std::clamp(air, 0.0, 1.0);
}

Heat bunsen_heat(flame_field::Point open, const chem::SpeciesTable &table, double vessel_w) {
	Heat h;
	if (!(open.gas > 0.0)) {
		return h;
	}
	// its gas's methane, mol/s: its stream's cold flow (at the solver's air: its valve shut's stream is pure methane at
	// it), its methane's share of its moles
	const flame_field::Stream s = flame_field::bunsen(open), shut = flame_field::bunsen(0.0);
	const double area = 3.14159265358979323846 * s.bore_radius_m * s.bore_radius_m;
	const double mol_s = s.cold_speed_m_s * area * 101325.0 / (8.314462618 * shut.kelvin) * s.fuel * s.molar_mass / shut.molar_mass;
	h.released_w = mol_s * flame::methane_j_mol(table); // burnt to steam: CH4 + 2 O2 -> CO2 + 2 H2O(g)
	h.plume_w = std::max(h.released_w * (1.0 - bunsen_light(open.air)) - vessel_w, 0.0);
	h.bore_m = 2.0 * s.bore_radius_m;
	return h;
}

std::array<double, 15> Shape::slots() const {
	if (!(half_width_m > 0.0)) {
		return {};
	}
	return { refractivity / half_width_m, half_width_m, zeta, rise, fluctuation, excess, radius, reach, start, eddies, tip, side_delta, side_growth, foot, top };
}

Shape Shape::aided() const {
	Shape s = *this;
	s.reach = std::max(reach, tint_reach);
	return s;
}

Shape of(const flame_field::Field &f, const flame_field::Look &look, double room_kelvin, const Heat &heat) {
	using namespace flame_field;
	const double drawn = look.drawn;
	const Constants &c = constants();
	Shape s;
	if (!(f.half_width_m > 0.0) || !(f.height_m > 0.0) || !(drawn > 0.0)) {
		return s;
	}
	s.refractivity = refractivity(room_kelvin);
	s.half_width_m = f.half_width_m * drawn;
	const double height_m = f.height_m * drawn;
	// where its light ends: each row's brightest line of sight (its channels' columns, each by its light and luminance),
	// the highest row at lit_share of the brightest row's, between rows where it crosses (so it moves smoothly with
	// the field)
	std::array<double, GRID_Z> row{};
	double brightest = 0.0;
	for (int z = 0; z < GRID_Z; ++z) {
		for (int x = 0; x < GRID_X; ++x) {
			double lit = 0.0;
			for (const int ch : { INNER, MANTLE, SOOT }) {
				lit += std::max(static_cast<double>(f.at(x, z, ch)), 0.0) * look.light[static_cast<size_t>(ch)] * look.luminance[static_cast<size_t>(ch)];
			}
			row[static_cast<size_t>(z)] = std::max(row[static_cast<size_t>(z)], lit);
		}
		brightest = std::max(brightest, row[static_cast<size_t>(z)]);
	}
	double tip = 1.0;
	if (brightest > 0.0) {
		const double least = c.lit_share * brightest;
		for (int z = GRID_Z - 1; z >= 0; --z) {
			if (row[static_cast<size_t>(z)] >= least) {
				// (row z's centre at (z + 0.5) / GRID_Z; where it falls to `least` toward the next)
				const double next = z + 1 < GRID_Z ? row[static_cast<size_t>(z + 1)] : 0.0;
				const double past = row[static_cast<size_t>(z)] > next ? (row[static_cast<size_t>(z)] - least) / (row[static_cast<size_t>(z)] - next) : 0.0;
				tip = std::clamp((z + 0.5 + std::clamp(past, 0.0, 1.0)) / GRID_Z, 0.0, 1.0);
				break;
			}
		}
	}
	s.tip = tip; // (its gas turbulent from there, within its box as over it)
	// its plume: from where its light ends, or, under a vessel, from its floor (its box's top) as wide as the vessel
	const plume::Plume p{ heat.plume_w, room_kelvin };
	if (!(heat.plume_w > 0.0)) {
		return s; // (all its heat taken: no plume; its field's hot channel alone)
	}
	double zeta_m = 0.0;
	if (heat.vessel_radius_m > 0.0) {
		s.start = 1.0;
		zeta_m = plume::zeta_for_radius(p, heat.vessel_radius_m);
	} else {
		// (from where its light ends, or higher, where its centreline's excess falls to its law's hottest: under it its
		// flame is its own, its field's; within its box)
		const double tip_m = tip * height_m, origin = plume::origin_m(p, heat.released_w, heat.bore_m);
		zeta_m = std::max({ tip_m - origin, 0.25 * tip_m, plume::zeta_for_excess(p, plume::constants().most_k / room_kelvin) });
		zeta_m = std::min(zeta_m, std::max(height_m - origin, 0.25 * tip_m));
		s.start = std::clamp((zeta_m + origin) / height_m, tip, 1.0);
	}
	if (!(zeta_m > 0.0)) {
		return s;
	}
	const plume::Slice at = plume::at(p, zeta_m);
	s.zeta = zeta_m / s.half_width_m;
	s.excess = at.excess;
	s.radius = at.radius_m / s.half_width_m;
	s.rise = at.speed_m_s / s.half_width_m;
	s.fluctuation = plume::fluctuation();
	s.eddies = plume::eddy_cycles();
	// drawn while it bends light by more than lab::plume's least, its turbulence's peaks (some 2.5 of its rms) too; to 4 m
	s.reach = std::clamp(plume::reach_m(p, s.refractivity, 2.5 * s.fluctuation) - zeta_m, 0.0, 4.0) / s.half_width_m;
	return s;
}

double layer_m(double x_m, double wall_k, double room_k) {
	const Constants &c = constants();
	const double dt = std::abs(wall_k - room_k);
	if (!(x_m > 0.0) || !(dt > 0.0) || !(room_k > 0.0)) {
		return 0.0;
	}
	const walls::Air air = walls::air_at(0.5 * (wall_k + room_k));
	const double gr = plume::constants().g * dt / room_k * x_m * x_m * x_m / (air.nu * air.nu); // (an ideal gas's beta, 1 / T_room)
	return x_m * c.layer_thickness * pm::pow(air.pr, -0.5) * pm::pow(c.layer_pr_offset + air.pr, 0.25) * pm::pow(gr, -0.25);
}

namespace {

// (Stage 380) its outside's heat alone
Shape of_heat(const Wall &w, double room_kelvin) {
	Shape s;
	if (!(w.half_width_m > 0.0) || !(w.height_m > 0.0) || !(w.wall_k > 0.0) || !(room_kelvin > 0.0)) {
		return s;
	}
	s.refractivity = refractivity(room_kelvin);
	s.half_width_m = w.half_width_m;
	s.tip = 0.0;
	// its sides: their layer's deficit at the wall, and its growth (its thickness at one half width from where it begins)
	s.side_delta = 1.0 - room_kelvin / w.wall_k;
	s.side_growth = layer_m(w.half_width_m, w.wall_k, room_kelvin) / w.half_width_m;
	s.foot = std::clamp(w.foot_m / w.half_width_m, 0.0, 1.0);
	s.top = std::clamp(w.top_m / w.half_width_m, 0.0, 1.0);
	// its layer's steepest bend, at its wall at its top ((16/15) sqrt(2 r delta) delta_w's gradient, (5/2) of it over delta)
	const double delta_top = layer_m(w.height_m, w.wall_k, room_kelvin), r_top = std::max(w.foot_m, w.top_m);
	const double steepest = delta_top > 0.0 ? s.refractivity * std::abs(s.side_delta) * (16.0 / 15.0) * 2.5 * std::sqrt(2.0 * r_top * delta_top) / delta_top : 0.0;
	// its plume: all its convective heat, from its top as wide as it (a cold one's from its floor, sinking)
	const plume::Plume p{ w.convective_w, room_kelvin };
	const bool layer_seen = steepest > plume::constants().least_rad;
	if (w.convective_w == 0.0 || (w.convective_w > 0.0) != (s.side_delta > 0.0)) {
		return layer_seen ? s : Shape{};
	}
	s.start = w.convective_w > 0.0 ? 1.0 : 0.0;
	s.tip = s.start;
	const double zeta_m = plume::zeta_for_radius(p, std::max(w.convective_w > 0.0 ? w.top_m : w.foot_m, 1e-4));
	if (!(zeta_m > 0.0)) {
		return layer_seen ? s : Shape{};
	}
	const plume::Slice at = plume::at(p, zeta_m);
	s.zeta = zeta_m / s.half_width_m;
	s.excess = at.excess;
	s.radius = at.radius_m / s.half_width_m;
	s.rise = std::abs(at.speed_m_s) / s.half_width_m;
	s.fluctuation = plume::fluctuation();
	s.eddies = plume::eddy_cycles();
	s.reach = std::clamp(plume::reach_m(p, s.refractivity, 2.5 * s.fluctuation) - zeta_m, 0.0, 4.0) / s.half_width_m;
	return layer_seen || s.reach > 0.0 ? s : Shape{}; // (none where nothing it bends is seen at any zoom)
}

// (Stage 706) with what its mouth sends: one plume of their weight, bending light by their index (GAME_SPEC §12.5 A
// mouth's gas)
Shape of_mouth(const Wall &w, double room_kelvin, const Mouth &m) {
	const Constants &c = constants();
	const plume::Constants &pc = plume::constants();
	const double rho = ATM / (pc.r_air * room_kelvin), n_air = refractivity(room_kelvin);
	const double heat = w.convective_w + m.heat_w;
	// its weight and index a second over as much of the room's air: its gas's, less its heat's (warmer air the lighter,
	// bending the less)
	const double heavy = m.heavy_kg_s - heat / (pc.cp * room_kelvin);
	const double index = m.index_m3_s - n_air * heat / (rho * pc.cp * room_kelvin);
	Wall layer_only = w;
	layer_only.convective_w = 0.0;
	if (heavy == 0.0 || index == 0.0) {
		return of_heat(layer_only, room_kelvin); // (standing still, or bending nothing: its sides' layer alone)
	}
	const bool sinks = heavy > 0.0;
	Shape s;
	s.half_width_m = w.half_width_m;
	s.tip = 0.0;
	s.foot = std::clamp(w.foot_m / w.half_width_m, 0.0, 1.0);
	s.top = std::clamp(w.top_m / w.half_width_m, 0.0, 1.0);
	// what its column of delta (1 - rho / rho_room) bends light by: its index's over its lightness's (a gas lighter than
	// the room's air yet more refractive, methane's or ammonia's: negative)
	s.refractivity = index * rho / heavy;
	const plume::Plume p{ -heavy * pc.cp * room_kelvin, room_kelvin };
	const double zeta_m = plume::zeta_for_radius(p, std::max(sinks ? w.foot_m : w.top_m, 1e-4));
	if (!(zeta_m > 0.0)) {
		return of_heat(layer_only, room_kelvin);
	}
	const plume::Slice at = plume::at(p, zeta_m);
	// within the room's draughts of standing still, less of it the stiller; and where it begins no more than its own gas
	// bends (a weak source's plume by Heskestad's law would)
	// (as its gas's share of what it bends light by: none of it a wall's heat alone, drawn as of_heat draws it)
	const double heat_index = std::abs(n_air * heat / (rho * pc.cp * room_kelvin)), gas = std::abs(m.index_m3_s) / (std::abs(m.index_m3_s) + heat_index);
	// (its speed as its weight's cube root: so as its weight, smoothly through none)
	const double slow = std::abs(at.speed_m_s) / c.draught_m_s;
	const double still = pm::pow(ease(slow * slow * slow), gas);
	// (its gas's own, and what its heat's plume alone has there: its heat's, unbounded by this)
	double own = std::abs(m.index);
	if (heat != 0.0) {
		const plume::Plume hp{ heat, room_kelvin };
		const double hz = plume::zeta_for_radius(hp, std::max(heat > 0.0 ? w.top_m : w.foot_m, 1e-4));
		own += hz > 0.0 ? n_air * std::abs(plume::at(hp, hz).excess) : 0.0;
	}
	const double begins = std::abs(s.refractivity * at.excess);
	const double k = still * (begins > own ? own / begins : 1.0);
	s.start = sinks ? 0.0 : 1.0;
	s.tip = s.start;
	s.zeta = zeta_m / s.half_width_m;
	s.excess = at.excess * k;
	s.radius = at.radius_m / s.half_width_m;
	s.rise = std::abs(at.speed_m_s) / s.half_width_m;
	s.fluctuation = plume::fluctuation();
	s.eddies = plume::eddy_cycles();
	s.reach = std::clamp(plume::reach_m(p, std::abs(s.refractivity) * k, 2.5 * s.fluctuation) - zeta_m, 0.0, 4.0) / s.half_width_m;
	// its sides: a heavy one's gas over its rim and down them, carrying what it sends (Eckert's layer of its weight:
	// its index at the wall what it sends over what the layer carries at its foot, at most its own), less the stiller;
	// and its wall's own layer, one the other way (a warm one's under a heavy gas) the more the stiller: at a standstill
	// its wall's alone, as of_heat draws it
	const double thermal = 1.0 - room_kelvin / w.wall_k;
	double side_n = 0.0, side_k = w.wall_k; // (its index at the wall over the room's; the wall's temperature its layer grows by)
	if (sinks && m.index != 0.0 && m.delta < 0.0) {
		side_k = room_kelvin * (1.0 + m.delta);
		const walls::Air a = walls::air_at(room_kelvin);
		const double x = w.height_m, delta = layer_m(x, side_k, room_kelvin);
		const double gr = pc.g * std::abs(m.delta) * x * x * x / (a.nu * a.nu);
		const double carried = 2.0 * 3.14159265358979323846 * std::max(w.foot_m, w.top_m) * delta * c.layer_speed * a.nu * pm::pow(c.layer_pr_offset + a.pr, -0.5) * std::sqrt(gr) / x / 12.0;
		side_n = still * m.index * (carried > 0.0 ? std::min(1.0, std::abs(m.index_m3_s) / (std::abs(m.index) * carried)) : 1.0);
	}
	if (thermal != 0.0) {
		side_n += -n_air * thermal * ((thermal < 0.0) == sinks ? 1.0 : 1.0 - still);
	}
	// seen where its steepest bend, at its wall at its far end, is more than any zoom shows (as of_heat's)
	const double delta_end = layer_m(w.height_m, side_k, room_kelvin), r_end = std::max(w.foot_m, w.top_m);
	const bool layer_seen = side_n != 0.0 && delta_end > 0.0 && std::abs(side_n) * (16.0 / 15.0) * 2.5 * std::sqrt(2.0 * r_end * delta_end) / delta_end > plume::constants().least_rad;
	// (the aid: as opaque as its column of its tinted gases, their share of what it bends light by and of its own gas)
	if (m.tinted > 0.0 && m.index != 0.0) {
		s.tint = { m.tint[0], m.tint[1], m.tint[2], c.aid_per_m * gas * m.tinted / std::abs(m.index) };
	}
	// (and drawn as far up its plume as its tint is seen, a two-hundred-and-fiftieth of the way to its colour on its
	// centreline, where that is past where it bends light by what any zoom shows)
	if (s.tint[3] > 0.0) {
		double z = zeta_m;
		for (int i = 0; i < 96 && z < zeta_m + 4.0; ++i) {
			const plume::Slice here = plume::at(p, z);
			const double e = here.excess * k;
			const double column = 1.7724538509055159 * std::abs(e / (1.0 + e)) * here.radius_m;
			if (s.tint[3] * std::abs(s.refractivity) * column < 0.5 / 255.0) {
				break;
			}
			z += 0.25 * std::max(here.radius_m, 1e-3);
		}
		s.tint_reach = std::max(s.reach, std::clamp(z - zeta_m, 0.0, 4.0) / s.half_width_m);
	}
	s.side_delta = layer_seen ? -side_n / s.refractivity : 0.0;
	s.side_growth = layer_seen ? layer_m(w.half_width_m, side_k, room_kelvin) / w.half_width_m : 0.0;
	return s.reach > 0.0 || layer_seen ? s : Shape{};
}

} // namespace

// (Stage 721) its plume's (as of_mouth's: its weight's, from its foot as wide as it) fall_m on
Landing landing_of(const Wall &w, double room_kelvin, const Mouth &m, double fall_m) {
	Landing l;
	const plume::Constants &pc = plume::constants();
	const double heat = w.convective_w + m.heat_w;
	const double heavy = m.heavy_kg_s - heat / (pc.cp * room_kelvin);
	if (!m.any() || !(heavy > 0.0) || !(room_kelvin > 0.0)) {
		return l;
	}
	const plume::Plume p{ -heavy * pc.cp * room_kelvin, room_kelvin };
	const double zeta_m = plume::zeta_for_radius(p, std::max(w.foot_m, 1e-4));
	if (!(zeta_m > 0.0)) {
		return l;
	}
	const plume::Slice at = plume::at(p, zeta_m + std::max(fall_m, 0.0));
	const double rho = ATM / (pc.r_air * room_kelvin);
	// (what it carries: its weight a second over its deficit there, so that what lands weighs what left)
	l.delta = at.delta;
	l.q_m3_s = at.delta < 0.0 ? heavy / (rho * -at.delta) : 0.0;
	l.sent_m3_s = l.q_m3_s > 0.0 ? std::min(m.out_m3_s, l.q_m3_s) : 0.0; // (Stage 813)
	l.radius_m = at.radius_m;
	const Shape s = of_mouth(w, room_kelvin, m);
	const plume::Slice first = plume::at(p, zeta_m);
	l.shown = first.excess != 0.0 ? std::clamp(s.excess / first.excess, 0.0, 1.0) : 0.0;
	return l;
}

double front_froude() {
	// R = (4 Fr / 3)^(1/2) pi^(-1/4) (g' Q)^(1/4) t^(3/4) = britter (g' Q)^(1/4) t^(3/4)
	const double k = constants().britter;
	return 0.75 * k * k * std::sqrt(3.14159265358979323846);
}

double Pool::depth_m() const {
	return radius_m > 0.0 ? volume_m3 / (3.14159265358979323846 * radius_m * radius_m) : 0.0;
}

double Pool::delta() const {
	return volume_m3 > 0.0 ? -weight / (plume::constants().g * volume_m3) : 0.0;
}

void spread(Pool &pool, const Landing &l, double dt_s) {
	if (!(dt_s > 0.0)) {
		return;
	}
	constexpr double PI = 3.14159265358979323846;
	const double g = plume::constants().g, fr = front_froude(), draught = constants().draught_m_s;
	const bool lands = l.q_m3_s > 0.0 && l.delta < 0.0;
	if (lands) {
		pool.shown = pool.any() ? std::max(pool.shown, l.shown) : l.shown;
	}
	if (!lands && !pool.any()) {
		pool = Pool{};
		return;
	}
	// (in steps short against how fast it spreads: a fiftieth of a second, or as many as 64 over a long frame)
	const int n = std::clamp(static_cast<int>(dt_s / 0.02) + 1, 1, 64);
	const double h = dt_s / n;
	for (int i = 0; i < n; ++i) {
		if (lands) {
			pool.volume_m3 += l.q_m3_s * h;
			pool.weight += l.q_m3_s * h * g * -l.delta;
			pool.sent_m3 += l.sent_m3_s * h; // (Stage 813: its mouth's own gas among it)
			pool.radius_m = std::max(pool.radius_m, l.radius_m);
		}
		if (!pool.any()) {
			continue;
		}
		const double front = fr * std::sqrt(pool.weight / (PI * pool.radius_m * pool.radius_m));
		pool.radius_m += front * h;
		if (front < draught) {
			const double kept = pm::exp(-h * draught / pool.radius_m);
			pool.weight *= kept; // (the room's draughts mixing it)
			pool.sent_m3 *= kept; // (Stage 813: and what it holds of its mouth's gas, as much)
		}
	}
	// (gone once nothing it bends is seen: its deficit under a millionth)
	if (pool.any() && -pool.delta() < 1e-6 && !lands) {
		pool = Pool{};
	}
}

Shape of_wall(const Wall &w, double room_kelvin, const Mouth &mouth) {
	if (!(w.half_width_m > 0.0) || !(w.height_m > 0.0) || !(w.wall_k > 0.0) || !(room_kelvin > 0.0)) {
		return Shape{};
	}
	return mouth.any() ? of_mouth(w, room_kelvin, mouth) : of_heat(w, room_kelvin);
}

} // namespace lab::shimmer
