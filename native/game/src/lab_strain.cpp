// (Stage 714 prototype) a wall's thermal stress, read from its cells' face fluxes
#include "lab_impl.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace lab {

namespace {
// what a cell touching glass draws from its surface at the instant they meet: its effusivity sqrt(k rho c), J/(m2 K s^1/2)
// (0: gas, or nothing condensed)
double effusivity(const chem::SpeciesTable &table, const chem::CellState &cell, const chem::CellMeta *meta, double kelvin) {
	const chem::Fill fill = chem::fill_of(table, cell, kelvin, meta);
	if (!fill.defined || !(fill.condensed > 1e-12)) {
		return 0.0;
	}
	bool liquid = false;
	double solid_k = 0.0, solid_v = 0.0;
	for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
		const chem::SpeciesDef &d = table.species(chem::SpeciesId{ static_cast<int32_t>(s) });
		if (cell.amount[s] <= 0 || d.wall) {
			continue;
		}
		if (d.phase == chem::Phase::Liquid || d.phase == chem::Phase::Aqueous) {
			liquid = true;
		} else if (d.phase == chem::Phase::Solid && d.conductivity > 0.0) {
			const double v = static_cast<double>(cell.amount[s]) * 1e-12;
			if (v > solid_v) {
				solid_v = v;
				solid_k = d.conductivity;
			}
		}
	}
	const double k = liquid ? chem::solvent_at(table, kelvin).k : solid_k;
	const chem::Thermal th = chem::thermal_state(table, cell, meta);
	if (!(k > 0.0) || !th.defined) {
		return 0.0;
	}
	return std::sqrt(k * th.heat_capacity / fill.condensed);
}
} // namespace

auto Lab::Impl::strain_walls() -> void {
	static const bool show = std::getenv("CHEM_STRAIN") != nullptr;
	if (!show) {
		return;
	}
	const double E = 63e9, nu = 0.2, alpha = 3.3e-6, rho_c = 2230.0 * 800.0;
	const double sigma_f = 13.5e6;
	const double dt = chem::ticks_seconds(sim->step_ticks());
	const uint16_t heat_bit = chem::process_bit(chem::Process::Heat);
	for (Item &x : items) {
		if (x.rings.size() != 3 || x.retired || x.burst || world().meta(x.cell).frozen) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		if (g == nullptr) {
			continue;
		}
		const std::vector<walls::Ring> rings = rings_now(x, g);
		std::vector<CellId> column{ x.cell };
		for (const CellId c : layers_of(x)) {
			column.push_back(c);
		}
		double worst = 0.0;
		std::string why;
		static const char *const names[5] = { "qs_floor", "qs_wall", "onset", "along_foot", "along_rest" };
		const auto term = [&](int i, double v, const char *where) {
			if (v > 1.05 * x.strain_term[i] && v > 2e6) {
				x.strain_term[i] = v;
				std::fprintf(stderr, "term %s %s t=%.1fs %.2f MPa %s\n", names[i], x.id.c_str(), chem::ticks_seconds(world().ticks()), v / 1e6, where);
			}
		};
		const chem::CellState &floor_cell = world().snapshot_cell(x.rings.front());
		const chem::SpeciesDef *wall = nullptr;
		for (size_t s = floor_cell.amount.first(); s < floor_cell.amount.size() && wall == nullptr; s = floor_cell.amount.after(s)) {
			const chem::SpeciesDef &d = table().species(chem::SpeciesId{ static_cast<int32_t>(s) });
			wall = d.wall && floor_cell.amount[s] > 0 ? &d : nullptr;
		}
		if (wall == nullptr || !(wall->conductivity > 0.0)) {
			continue;
		}
		const double kc = wall->conductivity;
		why = std::string(wall->id) + " ";
		for (size_t k = 0; k < 3; ++k) {
			const walls::Ring &r = rings[k];
			double tw = 0.0;
			if (!sim->temperature(x.rings[k], tw)) {
				continue;
			}
			double q_in = 0.0, q_out = 0.0; // W into the glass through each face
			double d_now[2] = { 0.0, 0.0 }; // the onset deviation each face's contacts would give, inside and out (K: + colder surface)
			const double e_glass = std::sqrt(kc * rho_c);
			for (const int32_t at : world().edges_of(x.rings[k])) {
				const Edge &e = world().edges()[static_cast<size_t>(at)];
				const CellId other = e.a == x.rings[k] ? e.b : e.a;
				if (!e.open || e.phases != PHASES_NONE || !(e.conductance > 0.0) || (e.off & heat_bit) != 0) {
					continue;
				}
				if (std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end()) {
					continue;
				}
				double to = 0.0;
				const bool is_room = other == room;
				if (is_room) {
					to = world().meta(room).reservoir_temperature;
				} else if (!sim->temperature(other, to) || !(to > 0.0)) {
					continue;
				}
				const bool inside = std::find(column.begin(), column.end(), other) != column.end() ||
					std::any_of(x.contacts.begin(), x.contacts.end(), [&](const Item::Contact &c) { return c.cell == other; });
				(inside ? q_in : q_out) += e.conductance * (to - tw);
				if (!is_room) {
					const double ec = effusivity(table(), world().snapshot_cell(other), &world().meta(other), to);
					const double d = ec / (ec + e_glass) * (tw - to);
					double &slot = d_now[inside ? 0 : 1];
					slot = std::max(slot, d);
				}
			}
			const double diff = kc / rho_c;
			const double t = r.thickness_cm * 1e-2;
			const double a_in = r.inside_cm2 * 1e-4, a_out = r.outside_cm2 * 1e-4;
			if (!(a_in > 0.0) || !(a_out > 0.0) || !(t > 0.0)) {
				continue;
			}
			const double q0 = q_out / a_out, q1 = -q_in / a_in; // +x from the outside face (x=0) to the inside (x=t)
			const double out_minus_mean = t * (2.0 * q0 + q1) / (6.0 * kc), in_minus_mean = -t * (q0 + 2.0 * q1) / (6.0 * kc);
			// (a) quasi-steady: a floor is a plate free to bow: only the profile's curve stresses it; a wall's ring is held
			// round by its curvature: its faces against its mean
			const double qs = k == 0 ? std::max((q1 - q0) * t / (12.0 * kc), 0.0) : std::max({ -out_minus_mean, -in_minus_mean, 0.0 });
			// (b) onset: what a face's contacts draw at once, relaxing over the slab's own time
			const double tau = t * t / (PI * PI * diff), fade = std::exp(-dt / tau);
			double onset = 0.0;
			for (int f = 0; f < 2; ++f) {
				double &xs = x.strain_x[k][f];
				double &prev = x.strain_d[k][f];
				xs = x.strain_seen ? xs * fade + std::max(d_now[f] - prev, 0.0) : 0.0;
				prev = d_now[f];
				onset = std::max(onset, xs);
			}
			const double s = E * alpha / (1.0 - nu) * std::max(qs, onset);
			{
				char b[200];
				std::snprintf(b, sizeof b, "ring %zu glass %.0fC", k, tw - 273.15);
				term(k == 0 ? 0 : 1, E * alpha / (1.0 - nu) * qs, b);
				term(2, E * alpha / (1.0 - nu) * onset, b);
			}
			if (s > worst) {
				worst = s;
				char b[200];
				std::snprintf(b, sizeof b, "ring %zu glass %.0fC: qs %.1f K onset %.1f K", k, tw - 273.15, qs, onset);
				why = std::string(wall->id) + " " + b;
			}
		}
		// (c) along the wall: the hoop stress of a shell held to its neighbours, the profile against its own smoothing
		if (x.profile.length() > 0.0) {
			const walls::Ring &r = rings[1];
			const double t = r.thickness_cm * 1e-2, radius = std::max(r.radius * 1e-2 + 0.5 * t, 1e-4);
			const double beta = std::pow(3.0 * (1.0 - nu * nu) / (radius * radius * t * t), 0.25);
			const double len = x.profile.length();
			const auto at = [&](double s) { return x.profile.at(std::clamp(s, 0.0, len)); };
			const int n = 48, m = 24;
			const double reach = 2.0 * PI / beta, h = reach / m;
			for (int i = 0; i <= n; ++i) {
				const double s = len * i / n;
				double sum = 0.0, wsum = 0.0;
				for (int j = -m; j <= m; ++j) {
					const double u = h * j, w = std::exp(-beta * std::fabs(u)) * (std::cos(beta * u) + std::sin(beta * std::fabs(u)));
					sum += w * at(s + u);
					wsum += w;
				}
				const double hoop = E * alpha * (sum / wsum - at(s));
				{
					char b[200];
					std::snprintf(b, sizeof b, "at %.1f cm of %.1f (split %.1f)", s * 100, len * 100, x.profile.split() * 100);
					term(s < reach ? 3 : 4, hoop, b);
				}
				if (hoop > worst) {
					worst = hoop;
					char b[200];
					std::snprintf(b, sizeof b, "along at %.1f cm of %.1f (split %.1f): %.1f K", s * 100, len * 100, x.profile.split() * 100, sum / wsum - at(s));
					why = std::string(wall->id) + " " + b;
				}
			}
		}
		x.strain_seen = true;
		if (worst > 1.05 * x.strain_peak && worst > 0.2 * sigma_f) {
			x.strain_peak = worst;
			std::fprintf(stderr, "strain %s t=%.1fs %.2f MPa = %.2f of it: %s\n", x.id.c_str(), chem::ticks_seconds(world().ticks()), worst / 1e6, worst / sigma_f, why.c_str());
		}
	}
}

} // namespace lab
