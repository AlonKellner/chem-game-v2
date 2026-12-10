// Heat shimmer (GAME_SPEC §12.5, Heat shimmer; Stage 319): what each flame's shimmer is drawn by.
#include "lab/shimmer.hpp"

#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "lab/plume.hpp"
#include "lab/shimmer_data.hpp"
#include "lab/walls.hpp"
#include "nlohmann/json.hpp"

#include <algorithm>
#include <cmath>

namespace lab::shimmer {

namespace pm = chem::portable;

const Constants &constants() {
	static const Constants c = [] {
		Constants o;
		const nlohmann::json j = nlohmann::json::parse(SHIMMER_JSON);
		o.refractivity = j.at("air").at("refractivity").get<double>();
		o.kelvin = j.at("air").at("kelvin").get<double>();
		o.lit_share = j.at("tip").at("lit_share").get<double>();
		o.methane_hf_j_mol = j.at("bunsen").at("methane_hf_kj_mol").get<double>() * 1e3;
		o.radiant_premixed = j.at("bunsen").at("radiant_premixed").get<double>();
		o.radiant_diffusion = j.at("bunsen").at("radiant_diffusion").get<double>();
		o.layer_thickness = j.at("layer").at("thickness").get<double>();
		o.layer_pr_offset = j.at("layer").at("pr_offset").get<double>();
		return o;
	}();
	return c;
}

double refractivity(double kelvin) {
	const Constants &c = constants();
	return kelvin > 0.0 ? c.refractivity * c.kelvin / kelvin : 0.0;
}

Heat bunsen_heat(double valve, const chem::SpeciesTable &table, double vessel_w) {
	const Constants &c = constants();
	Heat h;
	if (!(valve > 0.0)) {
		return h;
	}
	// its gas's methane, mol/s: its stream's cold flow (at the solver's air: its valve shut's stream is pure methane at
	// it), its methane's share of its moles
	const flame_field::Stream s = flame_field::bunsen(valve), shut = flame_field::bunsen(0.0);
	const double area = 3.14159265358979323846 * s.bore_radius_m * s.bore_radius_m;
	const double mol_s = s.cold_speed_m_s * area * 101325.0 / (8.314462618 * shut.kelvin) * s.fuel * s.molar_mass / shut.molar_mass;
	// burnt to steam: CH4 + 2 O2 -> CO2 + 2 H2O(g)
	const double j_mol = -(table.species(chem::builtin::carbon_dioxide).hf + 2.0 * table.species(chem::builtin::steam).hf - c.methane_hf_j_mol - 2.0 * table.species(chem::builtin::oxygen).hf);
	h.released_w = mol_s * j_mol;
	// its light: premixed's share with its primary air wide open, a diffusion flame's with none, between as its air's share
	const double air = std::clamp(valve, 0.0, 1.0), light = c.radiant_diffusion + (c.radiant_premixed - c.radiant_diffusion) * air;
	h.plume_w = std::max(h.released_w * (1.0 - light) - vessel_w, 0.0);
	h.bore_m = 2.0 * s.bore_radius_m;
	return h;
}

std::array<double, 15> Shape::slots() const {
	if (!(half_width_m > 0.0)) {
		return {};
	}
	return { refractivity / half_width_m, half_width_m, zeta, rise, fluctuation, excess, radius, reach, start, eddies, tip, side_delta, side_growth, foot, top };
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

Shape of_wall(const Wall &w, double room_kelvin) {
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

} // namespace lab::shimmer
