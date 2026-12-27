// A balloon's rubber and its bursts (Stage 1430, GAME_SPEC §13 "A balloon bursts"; docs/TDD_1430_BALLOON_BURSTS.md): its
// latex as two wall cells of its own, as a vessel's glass is rings (the patch a flame under it washes, and the rest), each
// passing heat to its gas, to any liquid against it, to the room by its own outside and to the other along the rubber; the
// patch's latex moved with the flame's reach by `transfer` (its enthalpy carried). Its capacity is where its rubber bursts on
// its mouth (the law's own limit, lab/balloon.hpp). Its patch past its rubber's fail temperature, found inside the step:
// taut, it bursts; slack, a hole melted in it lets its gas out by its density (walls::exchange_flow_turned).
#include "lab_impl.hpp"
#include "chem/math.hpp"
#include "lab/balloon.hpp"
#include "lab/bubbles.hpp"
#include "lab/walls.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace lab {

namespace {

// a wall species' grams in a cell
double wall_grams(const chem::SpeciesTable &table, const CellState &c) {
	double g = 0.0;
	for (size_t s = c.amount.first(); s < c.amount.size(); s = c.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		g += table.species(id).wall && c.amount[s] > 0 ? static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(id)) * 1e-6 : 0.0;
	}
	return g;
}

// its profile's inside area, m^2 (each piece a cone's frustum)
double area_m2(const balloon::Profile &p) {
	double a = 0.0;
	for (size_t k = 0; k + 1 < p.points.size(); ++k) {
		const double dr = p.points[k + 1].r - p.points[k].r, dy = p.points[k + 1].y - p.points[k].y;
		a += PI * (p.points[k].r + p.points[k + 1].r) * std::sqrt(dr * dr + dy * dy);
	}
	return a * 1e-4;
}

} // namespace

auto Lab::Impl::bag_mouth_cm(const Item &x) const -> double {
	if (x.on >= 0) {
		const Item &v = items[static_cast<size_t>(x.on)];
		if (const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml); g != nullptr) {
			return std::max(g->radius_outside(g->height), balloon::neck_cm());
		}
	}
	return balloon::neck_cm();
}

auto Lab::Impl::bag_capacity_m3(const Item &x) const -> double {
	return balloon::burst_ml(bag_mouth_cm(x)) * 1e-6;
}

auto Lab::Impl::rubber_g(const Item &x) const -> double {
	if (x.rubber.index < 0) {
		return wall_grams(table(), world().snapshot_cell(x.cell));
	}
	return wall_grams(table(), world().snapshot_cell(x.rubber)) + wall_grams(table(), world().snapshot_cell(x.patch));
}

auto Lab::Impl::set_rubbers() -> void {
	const double room_k = world().meta(room).reservoir_temperature;
	for (size_t i = 0; i < items.size(); ++i) {
		Item &x = items[i];
		if (x.kind != Kind::Bag) {
			continue;
		}
		x.capacity = bag_capacity_m3(x);
		x.failed_at = -1;
		if (x.rubber.index < 0 || x.retired || world().meta(x.rubber).frozen) {
			continue;
		}
		if (!world().edges()[static_cast<size_t>(x.along_rubber.index)].glass) {
			world().set_glass(x.along_rubber, true);
		}
		// the flame under it, and the share of its rubber that flame's gas washed at the last step
		bool flamed = false;
		for (const Item &y : items) {
			flamed = flamed || (y.kind == Kind::Burner && y.under == static_cast<int>(i) && y.heats.index >= 0 && world().edges()[static_cast<size_t>(y.heats.index)].open);
		}
		flamed = flamed && x.hole.index < 0; // (holed: its patch melted away, and no heat goes into a patch that is gone)
		const CellState &inside = world().snapshot_cell(x.cell);
		const double gas_k = kelvin(x.cell);
		const Fill fill = fill_of(table(), inside, gas_k, &world().open_meta());
		const double held_ml = x.burst ? balloon::torn_ml() : (fill.gas + fill.condensed) * 1e6;
		const balloon::Profile p = balloon::step_profile(held_ml, bag_mouth_cm(x));
		const double area = std::max(area_m2(p), 1e-6), height_m = std::max(p.height * 1e-2, 1e-3);
		x.patch_m2 = std::min(x.patch_m2, area); // (an oven's "all of it" is the rubber's own area: a hole in it is no wider than its patch)
		const double share = flamed && !x.burst ? std::clamp(x.patch_m2 / area, 0.0, 1.0) : 0.0;
		x.patch_share = share; // (its latex moved there last before the step, move_rubbers: a transfer holds every edge where it is)
		// (as it will be: its patch at that share, at its own temperature where it has latex, else the rest's)
		const double was_patch_g = wall_grams(table(), world().snapshot_cell(x.patch)), whole_g = was_patch_g + wall_grams(table(), world().snapshot_cell(x.rubber));
		const double patch_g = whole_g * share, rest_g = whole_g - patch_g;
		const double patch_a = area * share, rest_a = area - patch_a;
		const double rest_k = kelvin(x.rubber), patch_k = was_patch_g > 0.0 ? kelvin(x.patch) : rest_k;
		// its rubber's thickness (its latex over its area: one temperature through it, k / t some 1300 W/m^2 K at 0.1 mm against
		// its outsides' 5 to 1000), half of it between its middle and each face
		const SpeciesDef *latex = nullptr;
		world().snapshot_cell(was_patch_g < whole_g ? x.rubber : x.patch).amount.each([&](size_t s, int64_t n) {
			latex = latex == nullptr && n > 0 && table().species(SpeciesId{ static_cast<int32_t>(s) }).wall ? &table().species(SpeciesId{ static_cast<int32_t>(s) }) : latex;
		});
		const double thick_m = balloon::rubber_cm3(whole_g) * 1e-6 / area;
		const double k = latex != nullptr && latex->conductivity > 0.0 ? latex->conductivity : 0.0;
		const double half = k > 0.0 ? 0.5 * thick_m / k : 0.0;
		const auto across = [&](double a, double h) { return a > 0.0 && h > 0.0 ? a / (half + 1.0 / h) : 0.0; };
		const auto set_if = [&](EdgeId e, double conductance) {
			if (e.index >= 0 && world().edges()[static_cast<size_t>(e.index)].conductance != conductance) {
				world().set_conductance(e, conductance);
			}
		};
		// to the room by its own outside: the air's natural convection over its height and its radiation (latex's emittance);
		// the patch in the flame's gas by its radiation alone (the flame's edge carries the rest)
		const auto outside = [&](double wall_k, double a, bool washed) {
			const double rad = walls::radiation(latex != nullptr ? walls::emittance(latex->id, wall_k) : 0.0, wall_k, room_k);
			return across(a, (washed ? 0.0 : walls::into_air(height_m, wall_k, room_k)) + rad);
		};
		set_if(x.rubber_out, rest_g > 0.0 ? outside(rest_k, rest_a, false) : 0.0);
		set_if(x.patch_out, patch_g > 0.0 ? outside(patch_k, patch_a, true) : 0.0);
		// along the rubber, patch to rest: a disc's rim to the ring round it, k t 2 pi / ln(r2 / r1)
		const double r1 = std::sqrt(patch_a / PI), r2 = std::sqrt(area / PI);
		set_if(x.along_rubber, patch_g > 0.0 && rest_g > 0.0 && k > 0.0 ? k * thick_m * 2.0 * PI / chem::portable::log(std::max(r2 / std::max(r1, 1e-9), 1.01)) : 0.0);
		// to what it holds: any liquid lies against its lowest rubber, the patch's first (the flame under it), its gas the rest;
		// natural convection in each, and boiling where the patch is hotter than its liquid's boiling (a floor's, bubbles::)
		const double liquid_share = !x.burst && fill.gas + fill.condensed > 0.0 ? fill.condensed / (fill.gas + fill.condensed) : 0.0;
		const double wet_a = liquid_share * area;
		const double patch_wet = std::min(wet_a, patch_a), rest_wet = std::max(wet_a - patch_a, 0.0);
		const auto into = [&](double wall_k, double a, double wet, bool floor) {
			if (x.burst || !(a > 0.0)) {
				return 0.0;
			}
			const double dry = across(a - wet, walls::into_air(height_m, wall_k, gas_k));
			if (!(wet > 0.0)) {
				return dry;
			}
			double w = across(wet, walls::into_water(height_m, wall_k, gas_k, &inside, &table()));
			if (floor && wall_k > gas_k) {
				bubbles::Floor f;
				f.table = &table();
				f.floor_m2 = wet;
				f.perimeter_m = 2.0 * PI * std::sqrt(wet / PI);
				f.depth_m = std::max(fill.condensed / std::max(wet, 1e-9), 1e-3);
				f.bulk_c = gas_k - 273.15;
				f.nucleating = true; // (latex's pores and folds: its nuclei held, declared)
				const bubbles::Through q = bubbles::floor_through(f, wall_k - 273.15, half / wet);
				w = std::max(w, q.heat_w / std::max(wall_k - gas_k, 1e-9));
			}
			return w + dry;
		};
		set_if(x.patch_in, patch_g > 0.0 ? into(patch_k, patch_a, patch_wet, true) : 0.0);
		set_if(x.rubber_in, rest_g > 0.0 ? into(rest_k, rest_a, rest_wet, false) : 0.0);
		// a hole melted in it: its gas and the room's air exchanged through it by their densities (a turned opening's: its
		// diameter its width, the rubber's thickness its depth, facing down where the flame melted it)
		if (x.hole.index >= 0 && world().edges()[static_cast<size_t>(x.hole.index)].open) {
			const double flow = fill.gas > 0.0 ? walls::exchange_flow_turned(x.hole_m, thick_m, gas_density(x.cell), gas_density(air), PI) : 0.0;
			const double was = world().edges()[static_cast<size_t>(x.hole.index)].convection;
			if (std::fabs(flow - was) > 1e-3 * std::max(flow, was)) {
				world().set_convection(x.hole, flow);
			}
		}
	}
}

auto Lab::Impl::move_rubbers() -> void {
	// (Stage 1430) each balloon's patch's latex to the share set_rubbers found, from the cell that holds it, along the
	// rubber (its enthalpy carried): last before the step, after every pass that sets an edge (a transfer holds them)
	for (Item &x : items) {
		if (x.kind != Kind::Bag || x.rubber.index < 0 || x.retired || world().meta(x.rubber).frozen) {
			continue;
		}
		{
			const CellState &pc = world().snapshot_cell(x.patch), &rc = world().snapshot_cell(x.rubber);
			int64_t in_patch = 0, all = 0;
			for (const CellState *c : { &pc, &rc }) {
				for (size_t s = c->amount.first(); s < c->amount.size(); s = c->amount.after(s)) {
					if (table().species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
						all += c->amount[s];
						in_patch += c == &pc ? c->amount[s] : 0;
					}
				}
			}
			const int64_t move = static_cast<int64_t>(std::llround(x.patch_share * static_cast<double>(all))) - in_patch;
			if (move != 0) {
				const CellId from = move > 0 ? x.rubber : x.patch;
				const CellState &source = world().snapshot_cell(from);
				int64_t held = 0;
				for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
					held += table().species(SpeciesId{ static_cast<int32_t>(s) }).wall ? source.amount[s] : 0;
				}
				const double part = held > 0 ? std::min(static_cast<double>(move > 0 ? move : -move) / static_cast<double>(held), 1.0) : 0.0;
				std::vector<SpeciesAmount> moved;
				for (size_t s = source.amount.first(); s < source.amount.size(); s = source.amount.after(s)) {
					// (all of it where all goes: what lies on it besides, none in a balloon, stays)
					const int64_t q = part >= 1.0 ? source.amount[s] : static_cast<int64_t>(std::floor(part * static_cast<double>(source.amount[s])));
					if (q > 0 && table().species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
						moved.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ q } });
					}
				}
				if (!moved.empty()) {
					[[maybe_unused]] const Refusal r = world().transfer(x.along_rubber, from, moved, enthalpy_carried(table(), moved, kelvin(from)));
					assert(r == Refusal::None);
					mid_step = true;
				}
			}
		}
		x.patch_k_before = wall_grams(table(), world().snapshot_cell(x.patch)) > 0.0 ? kelvin(x.patch) : kelvin(x.rubber);
	}
}

auto Lab::Impl::fail_rubbers() -> void {
	// (Stage 1430) the moment in the step its patch reached its rubber's fail temperature, found inside it: its patch relaxes
	// toward what its edges hold it to (each neighbour's temperature by its conductance), T(t) = T_inf + (T0 - T_inf) e^(-t / tau),
	// tau read from where the step left it
	const double fail = balloon::fail_kelvin();
	const int64_t step = sim->step_ticks(), start = world().ticks() - step;
	for (Item &x : items) {
		if (x.kind != Kind::Bag || x.burst || x.retired || x.rubber.index < 0 || x.hole.index >= 0 || !(wall_grams(table(), world().snapshot_cell(x.patch)) > 0.0)) {
			continue;
		}
		const double t1 = kelvin(x.patch), t0 = x.patch_k_before;
		if (!(t1 >= fail)) {
			continue;
		}
		double g = 0.0, gt = 0.0;
		for (const int32_t e : world().edges_of(x.patch)) {
			const Edge &edge = world().edges()[static_cast<size_t>(e)];
			if (edge.open && edge.phases == PHASES_NONE && edge.conductance > 0.0) {
				const CellId other = edge.a == x.patch ? edge.b : edge.a;
				g += edge.conductance;
				gt += edge.conductance * (world().meta(other).reservoir ? world().meta(other).reservoir_temperature : kelvin(other));
			}
		}
		const double t_inf = g > 0.0 ? gt / g : t1;
		double share = 0.0;
		if (t0 >= fail) {
			share = 0.0;
		} else if (t_inf > t1 && t1 > t0) {
			share = chem::portable::log((t_inf - t0) / (t_inf - fail)) / chem::portable::log((t_inf - t0) / (t_inf - t1));
		} else {
			share = t1 > t0 ? (fail - t0) / (t1 - t0) : 1.0;
		}
		x.failed_at = start + static_cast<int64_t>(std::llround(std::clamp(share, 0.0, 1.0) * static_cast<double>(step)));
	}
}

} // namespace lab
