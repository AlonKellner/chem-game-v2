// spectro, holders, item_view, bubbles, pistons, layers, item, move (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "lab/shock.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"

#include "lab/colour.hpp"
#include "lab/draw.hpp"
#include "lab/drops.hpp"
#include "lab/rivulet.hpp"
#include "lab/surface.hpp"
#include "lab/shimmer.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"

#include <numeric>
#include <array>
#include <algorithm>
#include <atomic>

namespace lab {

auto Lab::Impl::spectro_sample(const Item &x) const -> spectro::Sample {
	if (x.under < 0) {
		return spectro::Sample{};
	}
	const Item &cuvette = items[static_cast<size_t>(x.under)];
	const glass::Vessel *g = glass::find(cuvette.glassware, cuvette.nominal_ml);
	if (g == nullptr || cuvette.pours_into >= 0) {
		return spectro::Sample{};
	}
	const double y = g->floor + spectro::model().beam_mm / 10.0;
	double at = 0.0;
	spectro::Sample out = sample_up_to(cuvette, g->volume_below(y) * 1e-6, false, at);
	out.path_cm = 2.0 * g->radius_inside(y);
	return out;
}

auto Lab::Impl::sample_up_to(const Item &vessel, double below, bool middle, double &at) const -> spectro::Sample {
	spectro::Sample out;
	out.table = &table(); // (Stage 478: what its species absorb is this lab's table's)
	at = below;
	std::vector<CellId> cells{ vessel.cell }; // from the top down
	for (const CellId c : layers_of(vessel)) {
		if (layered_cell(c)) {
			cells.push_back(c);
		}
	}
	if (cells.size() > 1 && !holds_condensed(cells.front())) {
		cells.erase(cells.begin()); // (Stage 838: its top its gas alone)
	}
	double filled = 0.0;
	const double held = std::clamp(vessel.suspended, 0.0, 1.0); // the share of its solids its stirring holds up (Stage 56)
	const bool many = cells.size() == 1 && !(vessel.off_m3 > 0.0) && several(vessel, world().snapshot_cell(cells.front()));
	// (Stage 513) its cloud's sizes, where they are several: what of each stands at the beam's height
	const Whole its = cells.size() == 1 && vessel.falling.held_m3 > 0.0 && !(vessel.off_m3 > 0.0) ? whole_of(vessel) : Whole{};
	const Zones zones = its.liquid_m3 > 0.0 ? sized(vessel, set_of(vessel, false), its) : Zones{};
	for (auto c = cells.rbegin(); c != cells.rend(); ++c) {
		const CellState &state = world().snapshot_cell(*c);
		const double liquid = liquid_m3(state, volume_kelvin(*c)), solid = solid_m3(state);
		if (filled + solid * (1.0 - held) > below) {
			if (!middle || !(liquid > 0.0)) {
				out.opaque = true; // its settled solids stand at the beam
				return out;
			}
			at = filled + solid * (1.0 - held) + 0.5 * (liquid + solid * held); // (Stage 288) the liquid over them, at its middle
			below = at;
		}
		filled += liquid + solid;
		if (filled > below && liquid > 0.0) {
			const double slab = 1e-3 * zones.bulk, foot = std::clamp(at - 0.5 * slab, 0.0, std::max(zones.bulk - slab, 0.0)); // (m^3)
			for (const Sized &p : zones.parts) {
				const double grains = zones.between(p, foot, foot + slab) / (3.14159265358979323846 / 6.0 * p.size_m * p.size_m * p.size_m);
				out.turbidity += spectro::turbidity(grains / (slab * 1e6), p.size_m * 100.0); // (a cm^3 of the liquid there)
			}
			for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
				const SpeciesId id{ static_cast<int32_t>(s) };
				const SpeciesDef &def = table().species(id);
				if (state.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
					out.molar.emplace_back(id, static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM / (liquid * 1000.0));
				}
				if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && held > 0.0 && zones.parts.empty() && s < state.particles.size() && state.particles[s] > 0) {
					// (Stage 56) its grains held up in the liquid, in the beam
					// (Stage 500: of several solids, what its strata do not hold of each: the cloud's own)
					const Held up = many ? held_of(vessel, state, s) : Held{};
					const double grains = (many ? up.grains : static_cast<double>(state.particles[s]) * held) / (liquid * 1e6);
					out.turbidity += spectro::turbidity(grains, (many ? up.size_m : chem::particle_diameter(table(), state, id)) * 100.0);
				}
			}
			return out;
		}
	}
	return out;
}

auto Lab::Impl::liquid_light(const Item &vessel) const -> std::optional<LiquidLight> {
	// (Stage 288, GAME_SPEC §13.18) a vessel's liquid as light crosses it at the middle of what it holds
	const glass::Vessel *g = glass::find(vessel.glassware, vessel.nominal_ml);
	if (g == nullptr || vessel.kind != Kind::Vessel) {
		return std::nullopt;
	}
	std::vector<CellId> cells{ vessel.cell }; // what it holds, as sample_up_to walks it
	for (const CellId c : layers_of(vessel)) {
		if (layered_cell(c)) {
			cells.push_back(c);
		}
	}
	double held = 0.0, liquid = 0.0;
	for (const CellId c : cells) {
		const CellState &state = world().snapshot_cell(c);
		const double l = liquid_m3(state, volume_kelvin(c));
		held += l + solid_m3(state);
		liquid += l;
	}
	if (!(liquid > 0.0)) {
		return std::nullopt;
	}
	double at = 0.0;
	LiquidLight out;
	out.sample = sample_up_to(vessel, 0.5 * held, true, at);
	if (out.sample.opaque) {
		return std::nullopt;
	}
	out.y_cm = g->level(at * 1e6);
	out.sample.path_cm = 2.0 * g->radius_inside(out.y_cm);
	if (!(out.sample.path_cm > 0.0)) {
		return std::nullopt;
	}
	return out;
}

auto Lab::Impl::light_into(const Item &vessel, ItemView &v) const -> void {
	const std::optional<LiquidLight> light = liquid_light(vessel);
	if (!light) {
		return;
	}
	namespace optics = chem::optics;
	const optics::Spectrum a = spectro::absorbance(light->sample);
	optics::Spectrum through{};
	v.spectrum.resize(static_cast<size_t>(optics::COUNT));
	for (int i = 0; i < optics::COUNT; ++i) {
		const double at = spectro::absorbance_at(light->sample, a, static_cast<double>(optics::FIRST_NM + i));
		v.spectrum[static_cast<size_t>(i)] = at;
		through[static_cast<size_t>(i)] = chem::portable::pow(10.0, -at);
		if (i == 0 || at > v.peak_a) {
			v.peak_a = at;
			v.peak_nm = optics::FIRST_NM + i;
		}
	}
	v.path_cm = light->sample.path_cm;
	v.lightness = to_lab(optics::colour(through)).l;
}

auto Lab::Impl::by_hand(const json &c, const std::string &what, const Item &from, const Item &to) -> double {
	if (!c.value("about", false)) {
		return 1.0;
	}
	// (Stage 340) the hand's count, not the world's step: a change to the chemistry that changes the steps the world
	// takes no longer draws every hand's miss again
	// (Stage 405, I1f off: the aim exact, the count still kept, so that a later miss is drawn as it was)
	const std::string key = "hand:" + what + ":" + std::to_string(hands++) + ":" + from.id + ":" + to.id;
	return 1.0 + instruments::hand() * drawn(from, knobs::Knob::ReadingHand, key);
}

auto Lab::Impl::step_kinds() -> void {
	for (Item &x : items) { // (Stage 184) each kind's entry's (a spectrophotometer's cell holder, Stage 56)
		if (const KindDef *k = kind_def(x.kind); k != nullptr && k->step != nullptr) {
			k->step(*this, x);
		}
	}
}

auto Lab::Impl::fixed_under(int thing) const -> int {
	for (size_t i = 0; i < items.size(); ++i) {
		if ((items[i].under == thing && !stands_under(items[i].kind)) || items[i].stands_in == thing) { // (Stage 71: or stands in it)
			return static_cast<int>(i);
		}
	}
	return -1;
}

auto Lab::Impl::on_bench(const Item &x, std::string &why) const -> bool {
	if (x.place == Place::Cabinet || x.place == Place::Outbox || x.place == Place::Trash || x.place == Place::Held) {
		why = refuse("not_bench_2", "\"{id}\" is {value}, not on the bench", { { "id", x.id }, { "value", (x.place == Place::Cabinet ? "in the cabinet" : x.place == Place::Trash ? "in the trash" : x.place == Place::Held ? "in a centrifuge" : "in storage") } });
		return false;
	}
	return true;
}

auto Lab::Impl::speciation(const Item &item, const CellState &cell) const -> const std::vector<double> & {
	std::vector<uint64_t> now{ world().revision(item.cell) };
	for (const CellId c : layers_of(item)) {
		now.push_back(world().revision(c));
	}
	std::pair<std::vector<uint64_t>, std::vector<double>> &kept = speciated[item.cell.index];
	if (kept.first != now || kept.second.empty()) {
		kept.second = sim->speciation(cell, world().meta(item.cell));
		kept.first = std::move(now);
	}
	return kept.second;
}

namespace {
std::atomic<uint64_t> dry_solves{ 0 };

// (Stage 572, GAME_SPEC §11) a liquid frozen at every point of a plume's mixing line: the table's solid of its atoms melts
// above the warmer of the mouth and the room, between which the line runs, so what its vapour gives up there is crystals,
// which the plume does not make (its fog is of liquid). Iodine's vapour over a warm flask is so: a tint, no liquid mist
bool frozen_on_the_line(const chem::SpeciesTable &t, const chem::SpeciesDef &liquid, double warmest_k) {
	for (int k = 0; k < t.species_count(); ++k) {
		const chem::SpeciesDef &solid = t.species(SpeciesId{ k });
		if (solid.phase == Phase::Solid && !solid.wall && solid.has_thermo && solid.atoms == liquid.atoms && liquid.s0 > solid.s0) {
			return (liquid.hf - solid.hf) / (liquid.s0 - solid.s0) > warmest_k;
		}
	}
	return false;
}
} // namespace

uint64_t dry_ph_solves() {
	return dry_solves.load();
}

std::optional<double> Lab::Impl::ph_in_water(const Item &item, const CellState &cell) const {
	const uint64_t now = world().revision(item.cell);
	if (auto at = in_water.find(item.cell.index); at != in_water.end() && at->second.first == now) {
		return at->second.second;
	}
	std::optional<double> out = [&]() -> std::optional<double> {
		const SpeciesTable &t = table();
		const SpeciesId water = t.find("water");
		if (!t.has(water) || t.species(water).phase != chem::Phase::Liquid) {
			return std::nullopt;
		}
		// its solids, 1 g of them as they stand together, in 100 g of water (no liquid: one holding a liquid has its own pH)
		double grams = 0.0;
		for (size_t k = cell.amount.first(); k < cell.amount.size(); k = cell.amount.after(k)) {
			const auto s = static_cast<int32_t>(k);
			const chem::Phase phase = t.species(SpeciesId{ s }).phase;
			if (cell.amount[static_cast<size_t>(s)] > 0 && (phase == chem::Phase::Liquid || phase == chem::Phase::Aqueous)) {
				return std::nullopt;
			}
			if (phase == chem::Phase::Solid) {
				grams += static_cast<double>(cell.amount[static_cast<size_t>(s)]) * chem::MOL_PER_QUANTUM * static_cast<double>(t.molar_mass_ug(SpeciesId{ s })) * 1e-6;
			}
		}
		if (!(grams > 0.0)) {
			return std::nullopt;
		}
		CellState flask;
		flask.amount.assign(static_cast<size_t>(t.species_count()), 0);
		cell.amount.each([&](size_t s, int64_t n) {
			if (t.species(SpeciesId{ static_cast<int32_t>(s) }).phase == chem::Phase::Solid) {
				flask.amount[s] = std::llround(static_cast<double>(n) / grams);
			}
		});
		flask.amount[static_cast<size_t>(water.index)] = std::llround(100.0 / (static_cast<double>(t.molar_mass_ug(water)) * 1e-6) / chem::MOL_PER_QUANTUM);
		double joule = 0.0;
		if (!chem::energy_at(t, flask, nullptr, 298.15, joule)) {
			return std::nullopt;
		}
		flask.energy = std::llround(joule / chem::JOULE_PER_QUANTUM);
		std::vector<Reaction> both;
		for (const Reaction &r : reactions()) {
			const chem::Kinetics &k = r.kinetics();
			if (k.law == chem::Kinetics::Law::Equilibrium || (k.law == chem::Kinetics::Law::Surface && k.dissolves_by_transport)) {
				both.push_back(r);
			}
		}
		const chem::Equilibrium solved = chem::equilibrium_open(t, both, flask);
		dry_solves.fetch_add(1);
		double p = 0.0;
		if (!solved.converged || !chem::ph(t, solved.quanta, solved.temperature, p)) {
			return std::nullopt;
		}
		return p;
	}();
	in_water[item.cell.index] = { now, out };
	return out;
}

auto Lab::Impl::item_view(const Item &item, bool shaped, bool bubbling, bool lit) const -> ItemView {
	struct Restore {
		bool &flag;
		bool was;
		~Restore() { flag = was; }
	} restore{ unlit, unlit };
	unlit = !lit;
	const Impl &m = *this;
	const SpeciesTable &table = m.table();
	static const char PHASE[] = { 's', 'l', 'g', 'a' };
	ItemView v;
	v.table = &table; // (Stage 148)
	v.id = item.id;
	v.kind = KIND_NAME[static_cast<int>(item.kind)];
	v.place = PLACE_NAME[static_cast<int>(item.place)];
	v.col = item.col;
	v.row = item.row;
	if (const int binned_at = item.place == Place::Trash ? trash_at(item.id) : -1; binned_at >= 0) {
		v.col = trash[static_cast<size_t>(binned_at)].col; // in the trash (Stage 34): the square it goes back to
		v.row = trash[static_cast<size_t>(binned_at)].row;
	}
	v.w = item.w;
	v.h = item.h;
	v.on = item.on;
	v.under = item.under;
	v.held_by = item.held_by; // (Stage 423)
	v.held_at = item.held_at;
	v.holds = item.holds;
	v.drains_to = item.drains_to;
	v.pours_into = item.pours_into;
	v.inverted = item.inverted;
	v.tilt = item.tilt;
	v.cap = item.cap;
	if (item.drains_to >= 0 && shaped && outlet_of(item) != nullptr) { // (Stage 172) its outlet's stream
		const glass::Vessel *g = outlet_of(item);
		if (g->tip_bore > 0.0 && !(g->frit_area > 0.0)) {
			// (Stage 174: what its tip let go as a stream in the last step; in drops, nothing runs)
			v.drains_ml_s = item.streams_m3_s * 1e6;
		} else if (const EdgeId edge = drain_from(item, items[static_cast<size_t>(item.drains_to)].cell); edge.index >= 0 && liquid_m3(item) > 0.0) {
			v.drains_ml_s = std::max(world().edges()[static_cast<size_t>(edge.index)].rate, 0.0) * 1e6;
		}
	}
	if (v.drains_ml_s > 0.0 && item.drop_m3 > 0.0) { // (Stage 174) its outlet's stream's length before it breaks
		if (const glass::Vessel *g = outlet_of(item); g != nullptr && g->tip_bore > 0.0) {
			const drops::Liquid of{ item.drop_for[0], item.drop_for[1], item.drop_for[2] };
			v.breaks_cm = drops::breaks_cm(of, g->tip_bore, v.drains_ml_s / (0.25 * PI * g->tip_bore * g->tip_bore));
		}
	}
	if (item.drips_m3_s > 0.0 || item.owed_m3 > 0.0) { // (Stage 174) its drops
		// (volumes of all that is in a drop: what is owed is counted of the liquid itself)
		const double all = 1e6 / item.drop_share;
		v.drips_ml_s = item.drips_m3_s * all;
		v.hangs_ml = item.owed_m3 * all;
		v.drop_ml = item.drop_m3 * 1e6;
		v.drop_rim_cm = item.drop_rim_cm;
	}
	for (const Item::Aloft &a : item.aloft) { // (Stage 174, The air between)
		ItemView::Aloft out;
		out.ml = a.all_m3 * 1e6;
		out.began_s = static_cast<double>(world().ticks() - a.began) / TICKS_PER_SECOND;
		out.ended_s = static_cast<double>(world().ticks() - a.ended) / TICKS_PER_SECOND;
		out.falls_s = static_cast<double>(a.falls) / TICKS_PER_SECOND;
		out.open = a.open;
		out.drop = a.drop;
		out.solid = a.solid;
		out.head_cm = a.head_cm;
		out.turn = a.turn;
		out.cm_s = a.cm_s;
		// (Stage 208) what it is made of, at its vessel's temperature
		out.made.liquid_ml = a.solid ? 0.0 : a.m3 * 1e6;
		const double t = a.made.empty() ? 0.0 : kelvin(item);
		out.made.celsius = t - 273.15;
		for (const Item::Aloft::Part &p : a.made) {
			const SpeciesId id = table.find(p.species);
			if (id.index < 0) {
				continue;
			}
			const SpeciesDef &def = table.species(id);
			SubstanceView row;
			row.species = p.species;
			row.formula = chem::written(def.formula);
			row.phase = PHASE[static_cast<int>(def.phase)];
			row.mol = p.mol;
			row.g = p.mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
			row.ml = p.mol * molar_volume_at(table, def, t > 0.0 ? t : T0) * 1e6;
			out.made.contents.push_back(row);
		}
		v.aloft.push_back(out);
	}
	// (Stage 208) a layered vessel pouring or draining: the layer it takes from (a lip's: its top, its own cell; an
	// outlet's or an upturned mouth's: its lowest that holds anything)
	if (item.kind == Kind::Vessel && (item.pours_into >= 0 || item.drains_to >= 0) && stacked(item)) {
		v.leaving = cell_layer(item.pours_into >= 0 && !item.inverted ? surface_of(item) : lowest_cell(item));
	}
	v.lands_into = item.lands_into;
	// (Stage 716, GAME_SPEC §11 What comes in) what has landed in it, from which, and how soon its liquid blends it
	if (item.kind == Kind::Vessel) {
		v.landed_ml = item.landed_m3 * 1e6;
		v.landed_cm = item.landed_cm;
		v.landed_from = item.landed_from >= 0 && static_cast<size_t>(item.landed_from) < items.size() ? items[static_cast<size_t>(item.landed_from)].id : std::string{};
		blend_times(item, v.blend_s, v.landing_blend_s);
		plume_numbers(item, v);
	}
	// (Stage 264) what ran over its brim: on its wall, over its brim, under its foot
	if (item.coat.index >= 0) {
		const CellState &coat = world().snapshot_cell(item.coat);
		const drops::Liquid of = drops::of(table, coat, kelvin(item.coat));
		const rivulet::Liquid riv = rivulet::of(of.density, of.viscosity, surface::of(table, coat, kelvin(item.coat)).dry_cos);
		const CoatEnd end = coat_end(static_cast<size_t>(&item - items.data()));
		const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
		const std::vector<rivulet::Place> way = g != nullptr ? rivulet::down(*g, end.stop_cm) : std::vector<rivulet::Place>{};
		const rivulet::Along along = rivulet::along(way);
		// (Stage 265) its rivulet along its way
		if (!item.coat_way.dry()) {
			const CoatLaw law = coat_law(static_cast<size_t>(&item - items.data()), end);
			// (its front's length, a short stretch wet with what it holds, drawn no thicker than the length behind it or
			// what its brim's rate carries at the law's section: what has just come onto a dry way is not a blot)
			const double steady = rivulet::area_for(law.law, item.coat_rate);
			double behind = 0.0;
			for (int i = 0; i < rivulet::WAY_CELLS; ++i) {
				ItemView::WayPlace p;
				const double area = rivulet::area_at(item.coat_way, law.law, i);
				const bool front = item.coat_way.front < 1.0 && i == std::min(static_cast<int>(item.coat_way.front * rivulet::WAY_CELLS), rivulet::WAY_CELLS - 1);
				rivulet::drawn_at(law.law, front ? std::min(area, std::max(behind, steady)) : area, p.half_cm, p.deep_cm);
				behind = area;
				p.half_cm *= 100.0;
				p.deep_cm *= 100.0;
				v.coat_way.push_back(p);
			}
			v.coat_front = item.coat_way.front;
			if (item.coat_way.front < 1.0 && law.law.length > 0.0) {
				const int k = std::min(static_cast<int>(item.coat_way.front * rivulet::WAY_CELLS), rivulet::WAY_CELLS - 1);
				for (const int c : { k, k - 1 }) {
					const double a = rivulet::area_at(item.coat_way, law.law, c);
					if (a > 0.0) {
						v.coat_front_s = rivulet::flux(law.law, a) / a / law.law.length;
						break;
					}
				}
			}
			v.coat_comes = item.coat_way.coming > 0.0;
		}
		for (const Item::Aloft &a : item.coat_runs) {
			ItemView::Coat c;
			c.ml = a.all_m3 * 1e6;
			c.began_s = static_cast<double>(world().ticks() - a.began) / TICKS_PER_SECOND;
			c.ended_s = static_cast<double>(world().ticks() - a.ended) / TICKS_PER_SECOND;
			c.falls_s = static_cast<double>(a.falls) / TICKS_PER_SECOND;
			c.drop = a.drop;
			// its width the law's at the way's mean slope, and its middle's depth what carries its rate at the speed it
			// runs at (a parabola's section, (4/3) half-width x middle depth)
			const double half = rivulet::half_width(riv, a.cm_s, along.sin_alpha, along.most), fast = rivulet::run_speed(riv, way, a.cm_s);
			c.half_cm = 100.0 * half;
			c.deep_cm = half > 0.0 && fast > 0.0 ? 100.0 * 0.75 * a.cm_s / (half * fast) : 0.0;
			v.coat.push_back(c);
		}
		// (the user's look, 2026-12-08: the rivulet flickered as the flow changed) its width and depth at its brim's rate,
		// a mean over the last COAT_RATE_S: what its way is drawn about (Stage 265: its sections along it by its way's)
		{
			const double rate = item.coat_rate;
			const double half = rivulet::half_width(riv, rate, along.sin_alpha, along.most), fast = rivulet::run_speed(riv, way, rate);
			v.coat_half_cm = 100.0 * half;
			v.coat_deep_cm = half > 0.0 && fast > 0.0 ? 100.0 * 0.75 * rate / (half * fast) : 0.0;
		}
		v.coat_hangs_ml = item.coat_owed_m3 * 1e6;
		v.coat_hangs_along = item.coat_hangs_along;
		v.coat_stop_cm = end.stop_cm;
		v.foot_lift_cm = end.lift_cm;
		for (const Item::Aloft &a : item.foot.aloft) {
			ItemView::Aloft out;
			out.ml = a.all_m3 * 1e6;
			out.began_s = static_cast<double>(world().ticks() - a.began) / TICKS_PER_SECOND;
			out.ended_s = static_cast<double>(world().ticks() - a.ended) / TICKS_PER_SECOND;
			out.falls_s = static_cast<double>(a.falls) / TICKS_PER_SECOND;
			out.open = a.open;
			out.drop = a.drop;
			out.follows = !a.drop && a.began == item.foot.let_go;
			out.cm_s = a.cm_s;
			out.made.liquid_ml = a.m3 * 1e6;
			v.foot_aloft.push_back(out);
		}
	}
	if (item.kind == Kind::Vessel && item.cell.index >= 0 && world().meta(item.cell).brim > 0.0) {
		const CellMeta &meta = world().meta(item.cell);
		const Fill f = fill(item);
		v.liquid_over_ml = f.defined ? std::max(f.condensed - (meta.column_volume > 0.0 ? meta.column_volume : meta.volume), 0.0) * 1e6 : 0.0;
	}
	if (item.pours_into >= 0 && item.inverted) {
		v.pours_ml_s = item.streams_m3_s * 1e6; // (what its mouth let go as a stream in the last step)
	}
	if (item.pours_into >= 0 && !item.inverted && shaped) {
		if (const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml); g != nullptr) {
			const ByHand p = by_hand(item, *g);
			v.turn = p.turn;
			v.head_cm = p.runs_head_cm(); // (Stage 475: the bed's while it runs alone, its stream leaving as a liquid's does)
			// (Stage 174: what its law passes now, as a stream; in drops, no stream. What is seen in the air is not by
			// this but by what the lab has aloft)
			v.pours_ml_s = item.pour_left_m3 >= 0.0 ? item.tilt * g->pour_ml_s : item.drips_m3_s > 0.0 ? 0.0 : p.runs_ml_s;
			v.pours_solid_ml_s = item.pour_left_m3 >= 0.0 ? 0.0 : p.solids * 1e6;
			// (Stage 265) as it would be a step's run on: its head's and its rate's change a mL poured, for the frame's time
			if (item.pour_left_m3 < 0.0 && !(item.drips_m3_s > 0.0) && p.runs_ml_s > 0.0) {
				const double next = std::max(p.runs_ml_s * sim->step_seconds(), 1e-3);
				const ByHand on = by_hand(item, *g, next);
				v.head_cm_ml = (on.head_cm - p.head_cm) / next;
				v.pours_ml_s_ml = (on.runs_ml_s - p.runs_ml_s) / next;
			}
		}
	}
	v.stirred = item.stirred;
	v.shaken_w_kg = item.shaken;
	v.shut = item.kind == Kind::Vessel && m.shut(item);
	if (item.swirl > 0.0 || item.suspended > 0.0) {
		v.swirl_j = item.swirl;
		v.swirl_most_j = item.swirl_most;
		v.vortex = shaped ? vortex(item) : 0.0;
		v.suspended = item.suspended;
	}
	v.bed_share = item.bed_share > 0.0 ? item.bed_share : flocs::constants().packing;
	// (Stage 650, GAME_SPEC §11 What floats) rising from its floor: its floor's strata as they lay when it came off them, each
	// solid in them less the share of it that left the floor as far as it has risen
	const bool lifting = item.afloat.m3 > 0.0 && item.lift.running();
	const std::vector<Item::Stratum> &lies = lifting ? item.lift.strata : item.strata;
	std::vector<std::pair<std::string, double>> stays; // (each solid's share of it its floor keeps, drawn)
	if (lifting) {
		const auto total = [](const std::vector<Item::Stratum> &of, const std::string &species) {
			double m3 = 0.0;
			for (const Item::Stratum &s : of) {
				for (const Item::Stratum::Solid &in : s.solids) {
					m3 += in.species == species ? in.m3 : 0.0;
				}
			}
			return m3;
		};
		for (const Item::Stratum &s : lies) {
			for (const Item::Stratum::Solid &in : s.solids) {
				if (std::none_of(stays.begin(), stays.end(), [&](const auto &e) { return e.first == in.species; })) {
					const double was = total(lies, in.species), left = was > 0.0 ? std::clamp(1.0 - total(item.strata, in.species) / was, 0.0, 1.0) : 0.0;
					stays.emplace_back(in.species, 1.0 - item.lift.rose() * left);
				}
			}
		}
	}
	const auto kept = [&](const std::string &species) {
		const auto e = std::find_if(stays.begin(), stays.end(), [&](const auto &p) { return p.first == species; });
		return e == stays.end() ? 1.0 : e->second;
	};
	const Whole strata_in = lies.empty() ? Whole{} : whole_of(item);
	for (const Item::Stratum &s : lies) {
		const Mix mix = mix_of(s.solids, strata_in);
		const double share = s.share > 0.0 ? s.share : v.bed_share;
		double m3 = s.m3;
		if (lifting) {
			m3 = 0.0;
			for (const Item::Stratum::Solid &in : s.solids) {
				m3 += in.m3 * kept(in.species);
			}
		}
		// (Stage 500: a stratum of flocs looser than a heap flows level, whatever it arrived as)
		ItemView::Stratum out{ m3 * 1e6, s.u, s.slope, s.rain, {}, share, mix.size_m * 1e6, share < flocs::constants().packing && mix.fine > 0.5, {} };
		for (const Item::Stratum::Solid &in : s.solids) {
			out.solids.emplace_back(in.species, in.m3 * kept(in.species) * 1e6);
			out.grains.push_back(in.grains * kept(in.species));
		}
		v.strata.push_back(std::move(out));
	}
	if (item.cloud_m3 > 0.0 || item.floc_m > 0.0) {
		// (Stage 316, GAME_SPEC §6 A settling suspension) its zones as they stand, and its flocs
		const Whole all = whole_of(item);
		solids_are(item, all);
		const Zones z = sized(item, set_of(item, false), all);
		v.cloud_ml = z.solids > 0.0 && all.liquid_m3 > 0.0 && z.beyond + z.bulk > 0.0 ? (z.beyond + cloud_top(z)) / (z.beyond + z.bulk) : -1.0; // (a share here: of what it holds, below)
		double flocs_face = 0.0, face = 0.0;
		for (const Sized &p : z.parts) { // (Stage 513)
			v.held_sizes.push_back({ std::string(m.table().species(SpeciesId{ static_cast<int32_t>(p.species) }).id), p.m3 * 1e6, p.m3 / (3.14159265358979323846 / 6.0 * p.size_m * p.size_m * p.size_m) });
			face += p.m3 / p.size_m;
			flocs_face += p.clumped ? p.m3 / p.size_m : 0.0;
		}
		v.flocs_shade = face > 0.0 ? flocs_face / face : -1.0;
		v.floc_um = item.floc_m * 1e6;
		v.grain_um = item.grain_m * 1e6;
		v.fine_share = item.fine_share;
		v.held_by_height = held_by_height(z, ItemView::HELD_SAMPLES);
		v.bed_share = z.bed_share;
		const double cloud = z.share < 1.0 ? z.share / (1.0 - z.share) : 0.0; // (m^3 of its solids a m^3 of its liquid)
		v.floc_mm_s = item.grain_m > 0.0 ? flocs::settling_m_s(item.floc_m, suspension(item, 0.0, cloud, all)) * 1e3 : 0.0; // (together, hindered)
		if (item.grain_m > 0.0 && item.floc_m > 0.0) {
			// its flocs a mL where they are: its cohesive solids in its cloud's liquid, over a floc's grains
			const double floc_k = chem::portable::pow(item.floc_m / item.grain_m, flocs::constants().fractal);
			const double grain = 3.14159265358979323846 / 6.0 * item.grain_m * item.grain_m * item.grain_m;
			v.flocs_per_ml = item.fine_share * cloud * 1e-6 / (floc_k * grain);
		}
	}
	if (!item.rise.none() || (item.lying_m3 < 0.0 && item.cell.index >= 0 && item.kind == Kind::Vessel)) {
		// (Stage 485, GAME_SPEC §6 Floating and banding) its rising solids' zones, from its surface down: read from its
		// floor up (as a bench sets them out, before its first step: all in its cream)
		const Whole all = whole_of(item);
		Set rising;
		Whole region;
		const Zones z = zoned(item, all, true, rising, region);
		v.rise_by_height = held_by_height(z, ItemView::HELD_SAMPLES);
		v.cream_ml = z.solids > 0.0 ? z.bed * 1e6 : 0.0;
		v.cream_share = z.bed_share;
		v.cream_top = z.solids > 0.0 && z.beyond + z.bulk > 0.0 ? z.bulk / (z.beyond + z.bulk) : 0.0;
	}
	if (item.grown > 0.0) {
		// (Stage 554, GAME_SPEC §11 What grows in a bed's pores) what rests in it fills more of its bulk than a heap
		v.bed_share = item.grown;
		v.cream_share = v.cream_share > 0.0 ? item.grown : v.cream_share;
		v.block = Lab::Impl::block(item);
		v.let_go = v.block && item.let_go;
		for (ItemView::Stratum &s : v.strata) {
			if (s.share < flocs::constants().packing) {
				continue; // (a sludge, level as it is)
			}
			s.share = item.grown;
			s.slope *= v.heaps();
			s.level = v.block;
		}
	}
	if (item.cell.index >= 0 && item.kind == Kind::Vessel && layered(item)) {
		// (Stage 485) its sinking solids' band: the share of its bulk under it
		const Whole all = whole_of(item);
		const Band b = band_of(item, all, false);
		const double bulk = b.region.liquid_m3 + sinking_of(b.region);
		v.bed_base = b.any && b.beyond_m3 + bulk > 0.0 ? b.beyond_m3 / (b.beyond_m3 + bulk) : 0.0;
	}
	if (item.cell.index >= 0 && item.kind == Kind::Vessel) { // (Stage 468)
		v.field = world().meta(item.cell).field;
		v.field_gradient = world().meta(item.cell).field_gradient;
	}
	v.submitted = item.submitted;
	v.slot = item.slot;
	v.clamped = item.clamped; // (Stage 1199)
	v.burst = item.burst;
	v.strain = item.strain;
	v.cracked = item.cracked;
	v.crack_cm = item.crack_cm;
	v.crack_grown = item.cracked ? std::clamp(chem::ticks_seconds(world().ticks() - item.crack_ticks) / shock::crack().grows_s, 0.0, 1.0) : 0.0;
	v.screwed = item.screwed;
	v.chamber = chamber_of(item) != nullptr; // (Stage 101)
	v.pumping = item.pumping;
	v.hold_n = item.hold_n;
	if (item.kind == Kind::Stopper && item.cell.index >= 0) { // (Stage 959) a stopper's mass: what its own cell holds (its wall)
		world().snapshot_cell(item.cell).amount.each([&](size_t k, int64_t n) {
			const SpeciesId s{ static_cast<int32_t>(k) };
			v.wall_g += n > 0 ? world().amount(item.cell, s).mol() * static_cast<double>(table.molar_mass_ug(s)) * 1e-6 : 0.0;
		});
	}
	v.lid_mm = item.lid_mm; // (Stage 111)
	v.knobs = std::map<std::string, bool>(item.knobs.begin(), item.knobs.end()); // (Stage 269)
	// (Stage 405) its readings' knobs: every digit (I1b), its instruments' offsets nought (I1a), its glass true (I1d)
	v.read_exact = !m.knob_on(item, knobs::Knob::ReadingResolution);
	v.read_true = !m.knob_on(item, knobs::Knob::ReadingError);
	v.glass_true = !m.knob_on(item, knobs::Knob::ReadingTolerance);
	if (item.kind == Kind::Vessel) {
		v.pressure_kpa = m.pressure_pa(item) / 1000.0;
		v.sealed = m.sealed(item);
		v.gives_way_kpa = (m.gives_way(item) + m.world().room_pressure()) / 1000.0;
	}
	if (thermometer_of(item) != nullptr) { // (Stage 100)
		if (const std::optional<double> reads = m.reads_c(item); reads) {
			v.thermometer = true;
			v.reads_c = *reads;
			v.thread_cm = m.thread_cm(item).value_or(0.0);
		}
	}
	if (const glass::Vessel *g = syringe_of(item); g != nullptr && item.cell.index >= 0) {
		// (Stage 79) its plunger: where it stands on its scale, held toward where or free, the hand's force
		const Piston &p = m.world().meta(item.cell).piston;
		const double dead = g->volume_below(g->plunger_least);
		v.syringe = true;
		v.plunger_ml = m.plunger_ml(item);
		v.plunger_most_ml = g->nominal_ml;
		v.plunger_held = p.held;
		v.plunger_locked = item.locked;
		v.plunger_hand = item.hand;
		v.plunger_target_ml = p.held ? p.target * 1e6 - dead : 0.0;
		v.plunger_force_n = p.force;
		v.tube = item.tube;
	}
	v.valve = item.valve;
	v.air = item.air_open(); // (Stage 523)
	v.collared = item.collar >= 0.0;
	v.struck_back = item.gas.on && item.gas.stands == Item::IN_BARREL; // (Stage 531)
	v.blown_out = item.gas.on && item.gas.stands == Item::OUT && item.safety.open();
	// (Stage 608) its flame-failure device
	v.safety = item.safety.fitted;
	v.button_held = item.safety.held;
	v.safety_holds = item.safety.holds;
	v.gas_shut = !item.safety.open();
	v.tip_c = item.safety.fitted ? item.safety.tip_k - 273.15 : 0.0;
	v.flame_load = item.flame_load; // (Stage 82)
	v.lamp = item.lamp; // (Stage 85)
	v.oven = item.oven;
	if (item.kind == Kind::Burner) {
		v.vessel_w = m.vessel_w(item); // (Stage 319)
		if (item.stands_in >= 0 && item.place == Place::In) { // (Stage 783) a burner stood in a vessel
			v.stands_in = m.items[static_cast<size_t>(item.stands_in)].id;
		}
	}
	if (!item.rings.empty()) {
		const std::array<double, 3> outside = m.outside_air(item); // (Stage 380)
		v.outside_air_w = outside[0];
		v.floor_air_w = outside[1];
		v.outside_k = outside[2];
	}
	v.capacity_ml = item.capacity * 1e6;
	v.wall_mm = item.wall_mm;
	v.floor_mm = item.floor_mm;
	v.glassware = item.glassware;
	v.nominal_ml = item.nominal_ml;
	v.probe_on = item.probe_on;
	v.probe_room = item.probe_room;
	v.probe_u = item.probe_u;
	v.probe_v = item.probe_v;
	v.thermal = item.thermal;
	if (const KindDef *k = kind_def(item.kind); k != nullptr && k->view != nullptr) { // (Stage 182) its own readouts
		k->view(m, item, v);
	}
	if (kind_def(item.kind) != nullptr && !kind_def(item.kind)->cell) {
		// it stands in the room's air (Stage 110: a multimeter, no cell; Stage 184: the viewer, a camera, a balance, a
		// spectrophotometer, their own readouts their entries')
		v.celsius = m.world().meta(m.room).reservoir_temperature - 273.15;
	} else if (item.kind != Kind::Burner) {
		// a layered vessel (Stage 47) reads as a whole: its column's contents, at the temperature they come to
		const bool layered = item.kind == Kind::Vessel && m.layered(item);
		const CellState column = layered ? m.whole(item) : CellState{};
		const double kelvin = layered ? m.kelvin(item) : m.kelvin(item.cell);
		v.celsius = kelvin - 273.15;
		const CellState &cell = layered ? column : m.world().snapshot_cell(item.cell);
		const Fill fill = layered ? m.fill(item) : fill_of(table, cell, kelvin, &m.world().meta(item.cell));
		if (layered && (m.stacked(item) || m.split_share(item) > 0.0)) { // (Stage 838: its gas's cell and one layer are one mixed vessel)
			m.layers_into(item, v);
		}
		if (item.kind == Kind::Vessel && m.world().meta(item.cell).drop > 0.0) { // (Stage 560)
			m.drops_into(item, v);
		}
		if (item.kind == Kind::Vessel && m.sim) { // (Stage 546; Stage 1041: by the profile)
			m.fronts_into(item, v);
		}
		if (shaped && item.kind == Kind::Vessel) { // (Stage 165) its liquid's surface's shape is its liquid's
			const surface::Liquid of = surface::of(table, cell, kelvin);
			v.capillary_cm = of.length;
			if (const drops::Liquid thick = drops::of(table, cell, kelvin); thick.tension > 0.0) { // (Stage 174)
				v.viscous_cm = thick.viscosity * thick.viscosity / (thick.density * thick.tension) * 100.0;
			}
			v.wall_cos = of.wall_cos;
			v.dry_cos = of.dry_cos;
		}
		for (size_t r = 0; shaped && r < item.rings.size(); ++r) { // (Stage 53; a full view's: a monitor's reading needs none)
			v.wall_c.push_back(m.kelvin(item.rings[r]) - 273.15);
		}
		if (shaped && item.rings.size() == 3) { // (Stage 591)
			const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
			v.wall_split_cm = wall_split(item, g);
			if (g != nullptr && item.profile.length() > 0.0 && !v.wall_c.empty()) {
				const double length = item.profile.length();
				v.wall_profile.emplace_back(0.5 * g->floor, v.wall_c.front());
				for (size_t j = 0; j < ItemView::PROFILE_SAMPLES; ++j) {
					const double s = length * (static_cast<double>(j) + 0.5) / static_cast<double>(ItemView::PROFILE_SAMPLES);
					v.wall_profile.emplace_back(item.profile_from + s * 100.0, item.profile.at(s) - 273.15);
				}
			}
		}
		// (Stage 161) of its speciation: its species in real numbers, where a few quanta of an ion are no whole number
		// (Stage 256) a probe reads a solution of a drop or more: a film (a humid room's dew, a trace; on mercury, the
		// solvent's share of the liquid) reads nothing
		const chem::CellMixtures mixed = item.kind == Kind::Vessel ? chem::cell_mixtures(table, cell) : chem::CellMixtures{};
		if (const double ml = mixed.liquid > 0.0 ? m.liquid_m3(cell, kelvin) * 1e6 * mixed.solvent / mixed.liquid : 0.0; ml > 0.0) {
			const std::vector<double> &real = m.speciation(item, cell);
			if (double p = 0.0; ml >= instruments::ph_meter().least_ml && chem::ph(table, real, kelvin, p)) {
				v.ph = p;
			}
			// (Stage 402, S5 off: at Kohlrausch's limit, as a circuit through it conducts)
			const bool limiting = (m.world().meta(item.cell).ideal & chem::ideal_bit(chem::Ideal::Kohlrausch)) != 0;
			if (double kappa = 0.0, limit = 0.0; ml >= instruments::conductivity_meter().least_ml && chem::conductivity(table, real, kelvin, kappa, &limit)) {
				v.us_cm = (limiting ? limit : kappa) * 1e4; // (Stage 65: S/m to uS/cm)
			}
		}
		if (item.kind == Kind::Vessel && lit) {
			m.light_into(item, v); // (Stage 288)
		}
		if (item.kind == Kind::Vessel && (shaped || bubbling)) {
			m.bubbles_into(item, kelvin, v);
			m.cloud_into(item, v); // (Stage 369)
		}
		v.gas_ml = fill.gas * 1e6;
		v.condensed_ml = fill.condensed * 1e6;
		v.volume_ml = m.world().meta(item.cell).volume * 1e6;
		// (Stage 71) what it stands in; what stands in it displaces under its surface (so its level is the higher)
		if (item.stands_in >= 0) {
			v.stands_in = m.items[static_cast<size_t>(item.stands_in)].id;
		}
		for (const CellId ring : item.rings) { // (Stage 812) its wall's glass: what its rings hold
			m.world().snapshot_cell(ring).amount.each([&](size_t k, int64_t n) {
				const SpeciesId s{ static_cast<int32_t>(k) };
				v.wall_g += n > 0 ? m.world().amount(ring, s).mol() * static_cast<double>(m.table().molar_mass_ug(s)) * 1e-6 : 0.0;
			});
		}
		if (const int index = static_cast<int>(&item - m.items.data()); m.has_standing(index)) {
			if (const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml); g != nullptr) {
				// (its condensed_ml is its whole column's, layered or not)
				v.displaced_ml = m.displaced_cm3(index, m.shape_with(index, g).level(v.condensed_ml));
			}
		}
		v.swell_ml = item.swell * 1e6; // (Stage 768)
		v.foam_ml = item.foam * 1e6; // (Stage 881)
		for (size_t s = cell.amount.first(); s < cell.amount.size(); s = cell.amount.after(s)) {
			if (cell.amount[s] == 0) {
				continue;
			}
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table.species(id);
			SubstanceView row;
			row.species = std::string(def.id);
			row.formula = chem::written(def.formula);
			row.phase = PHASE[static_cast<int>(def.phase)];
			row.wall = def.wall;
			row.mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM;
			row.g = m.grams(item, id);
			if (def.phase == Phase::Gas) {
				double gas = 0.0;
				for (size_t k = cell.amount.first(); k < cell.amount.size(); k = cell.amount.after(k)) {
					gas += table.species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas ? static_cast<double>(cell.amount[k]) : 0.0;
				}
				row.ml = gas > 0.0 ? fill.gas * 1e6 * static_cast<double>(cell.amount[s]) / gas : 0.0;
			} else if (!def.wall) {
				row.ml = row.mol * molar_volume_at(table, def, kelvin > 0.0 ? kelvin : T0) * 1e6; // at its temperature (Stage 67)
			}
			if (def.phase == Phase::Solid && !def.wall) {
				row.particles = cell.particles[s];
				row.size_um = particle_diameter(table, cell, id) * 1e6;
			}
			if (def.phase == Phase::Liquid && !def.wall) {
				v.liquid_ml += row.mol * molar_volume_at(table, def, kelvin > 0.0 ? kelvin : T0) * 1e6;
			}
			if (def.phase == Phase::Solid && !def.wall) {
				v.solid_ml += row.mol * def.molar_volume * 1e6;
			}
			v.contents.push_back(row);
		}
		if (item.kind == Kind::Vessel && v.solid_ml > 0.0 && v.liquid_ml > 0.0) {
			slabs_of(item, v); // (Stage 485: what lies off its floor)
		}
		if (item.kind == Kind::Vessel && v.solid_ml > 0.0) { // (Stage 485) where each of its solids rests
			const std::vector<double> rests = m.rests_of(item);
			for (SubstanceView &row : v.contents) {
				const SpeciesId id = table.find(row.species);
				if (row.phase == 's' && !row.wall && table.has(id) && static_cast<size_t>(id.index) < rests.size()) {
					row.rests_ml = rests[static_cast<size_t>(id.index)];
				}
			}
		}
		if (v.cloud_ml >= 0.0) { // (Stage 522)
			v.cloud_ml *= v.condensed_ml;
		} else if (item.kind == Kind::Vessel && item.lying_m3 > 0.0 && v.liquid_ml > 0.0) { // (all of it down, and no flocs: its bed)
			v.cloud_ml = std::min(item.lying_m3 * 1e6 / v.bed_share, v.condensed_ml);
		}
		// (Stage 560) two liquids that do not mix: the mark the lowest of them stands clear up to, under the next or their drops
		if (v.drops) {
			v.boundary_ml = v.drops->under_ml;
		} else if (v.layers.size() > 1 && v.layers_right.empty()) {
			double under = 0.0;
			for (size_t k = v.layers.size(); k-- > 0;) {
				if (v.layers[k].apart) {
					v.boundary_ml = under;
					break;
				}
				under += v.layers[k].solution_ml();
			}
		}
		if (v.liquid_ml > 0.0) { // (Stage 427) and its liquids' volume of mixing (ethanol in water takes less than the two apart)
			const double liquids = chem::volume_of_mixing(table, cell, kelvin > 0.0 ? kelvin : T0, false);
			v.liquid_ml += liquids * 1e6;
			v.solutes_mixing_ml = (chem::volume_of_mixing(table, cell, kelvin > 0.0 ? kelvin : T0, true) - liquids) * 1e6; // (Stage 460)
			v.liquids_mixing_ml = liquids * 1e6;
		}
		// its wall, in its rings (Stage 53): a row of each wall species, as when its glass was in its own cell
		if (!item.rings.empty()) {
			if (item.wall_amounts.empty()) {
				std::map<int32_t, int64_t> wall;
				for (const CellId r : item.rings) {
					const CellState &rc = m.world().snapshot_cell(r);
					for (size_t s = rc.amount.first(); s < rc.amount.size(); s = rc.amount.after(s)) {
						if (rc.amount[s] > 0 && table.species(SpeciesId{ static_cast<int32_t>(s) }).wall) {
							wall[static_cast<int32_t>(s)] += rc.amount[s];
						}
					}
				}
				item.wall_amounts.assign(wall.begin(), wall.end());
			}
			for (const auto &[s, q] : item.wall_amounts) {
				const SpeciesDef &def = table.species(SpeciesId{ s });
				SubstanceView row;
				row.species = std::string(def.id);
				row.formula = chem::written(def.formula);
				row.phase = PHASE[static_cast<int>(def.phase)];
				row.wall = true;
				row.mol = static_cast<double>(q) * MOL_PER_QUANTUM;
				row.g = row.mol * static_cast<double>(table.molar_mass_ug(SpeciesId{ s })) * 1e-6;
				v.contents.push_back(row);
			}
			{ // (Stage 538) a flame's soot on its outside: each ring's, and a row of its wall
				const SpeciesId carbon = chem::builtin::graphite;
				const double mg_mol = static_cast<double>(table.molar_mass_ug(carbon)) * 1e-3;
				int64_t total = 0;
				for (const CellId r : item.rings) {
					total += m.world().snapshot_cell(r).amount[static_cast<size_t>(carbon.index)];
				}
				if (total > 0) {
					for (const CellId r : item.rings) {
						v.soot_mg.push_back(static_cast<double>(m.world().snapshot_cell(r).amount[static_cast<size_t>(carbon.index)]) * MOL_PER_QUANTUM * mg_mol);
					}
					for (size_t k = 1; k < item.rings.size() && item.rings.size() == 3; ++k) { // (Stage 591)
						const std::vector<double> at = m.knots_held(item, k, carbon, v.soot_mg[k]);
						v.soot_knots_mg.resize(at.size(), 0.0);
						for (size_t j = 0; j < at.size(); ++j) {
							v.soot_knots_mg[j] += at[j];
						}
					}
					const SpeciesDef &def = table.species(carbon);
					SubstanceView row;
					row.species = std::string(def.id);
					row.formula = chem::written(def.formula);
					row.phase = PHASE[static_cast<int>(def.phase)];
					row.wall = true;
					row.mol = static_cast<double>(total) * MOL_PER_QUANTUM;
					row.g = row.mol * mg_mol * 1e-3;
					v.contents.push_back(row);
				}
			}
			// (Stage 425) a deposit on its wall: each ring's of each solid a gas deposits as, and a row of its wall
			std::vector<int32_t> on_walls; // (Stage 441) the places in `deposits` its rings hold any of
			for (size_t k = 0; k < item.rings.size() && !m.deposits_of.empty(); ++k) {
				m.world().snapshot_cell(item.rings[k]).amount.each([&](size_t s, int64_t) {
					on_walls.insert(on_walls.end(), m.deposits_of[s].begin(), m.deposits_of[s].end());
				});
			}
			std::sort(on_walls.begin(), on_walls.end());
			on_walls.erase(std::unique(on_walls.begin(), on_walls.end()), on_walls.end());
			for (const int32_t at : on_walls) {
				const SpeciesId solid = m.deposits[static_cast<size_t>(at)].second;
				int64_t total = 0;
				for (size_t k = 0; k < item.rings.size(); ++k) {
					const int64_t q = m.world().snapshot_cell(item.rings[k]).amount[static_cast<size_t>(solid.index)];
					if (q > 0) {
						// (Stage 591, question 76) each side's as its faces laid it, inside and outside each a deposit of its own
						// (Stage 441's guess of one side, by the gases', retired)
						const double all = static_cast<double>(q) * MOL_PER_QUANTUM, out_share = m.outside_share(item, k, solid);
						for (int side = 0; side < 2; ++side) {
							const double mol = side == 0 ? all * (1.0 - out_share) : all * out_share;
							if (!(mol > 0.0)) {
								continue;
							}
							ItemView::Deposit d{ k, std::string(table.species(solid).id), mol, mol * table.species(solid).molar_volume * 1e6, side == 1 };
							d.knots = m.knots_held(item, k, solid, mol, side); // (Stage 591)
							double t = 0.0;
							if (table.species(solid).phase == Phase::Liquid && m.sim->temperature(item.rings[k], t) && t > 0.0) {
								d.liquid = true;
								d.cos_theta = m.dew_cos(item.rings[k], solid, t);
							}
							v.deposits.push_back(d);
						}
						total += q;
					}
				}
				if (total > 0) {
					const SpeciesDef &def = table.species(solid);
					SubstanceView row;
					row.species = std::string(def.id);
					row.formula = chem::written(def.formula);
					row.phase = PHASE[static_cast<int>(def.phase)];
					row.wall = true;
					row.mol = static_cast<double>(total) * MOL_PER_QUANTUM;
					row.g = row.mol * static_cast<double>(table.molar_mass_ug(solid)) * 1e-6;
					v.contents.push_back(row);
				}
			}
		}
		// a vessel with a coolant is a condenser: one of its edges goes to a reservoir that is neither the room nor a burner
		// (nor gravity's, Stage 94: the first conduit makes it, and a syringe stood uncapped in a beaker made condensers
		// of both on the screen: the user's playtest, 2026-11-29)
		const CellId gravity = m.world().gravity_cell();
		for (const Edge &e : m.world().edges()) {
			const CellId other = e.a == item.cell ? e.b : e.b == item.cell ? e.a : CellId{};
			if (other.index >= 0 && e.open && m.world().meta(other).reservoir && !(other == m.room) && !(other == m.mains) && !(other == gravity)) {
				bool burner = false;
				for (const Item &b : m.items) {
					burner = burner || (b.kind == Kind::Burner && (b.cell == other || (b.gas.on && b.gas.ideal == other)));
				}
				v.condenser = v.condenser || !burner;
			}
		}
		if (item.kind == Kind::Vessel) {
			// its instruments' readings (GAME_SPEC §13, Readings; Stage 50): the truth and an offset drawn from the seed
			// (Stage 405, §13.19 "The readings' knobs": its offsets nought where I1a is off, its glass's where I1d is, every
			// digit where I1b is, no lag where I1c is)
			v.label = item.label;
			v.second_label = item.second_label; // (Stage 1170)
			v.labels = item.labels; // (Stage 1245)
			for (const StartedSubstance &s : item.started) { // (Stage 1292)
				const SpeciesId id = table.find(s.species);
				if (!table.has(id)) {
					continue;
				}
				const SpeciesDef &def = table.species(id);
				SubstanceView row;
				row.species = s.species;
				row.formula = chem::written(def.formula);
				row.phase = PHASE[static_cast<int>(def.phase)];
				row.mol = s.mol;
				row.g = s.mol * static_cast<double>(table.molar_mass_ug(id)) * 1e-6;
				v.started.push_back(std::move(row));
			}
			using knobs::Knob;
			const instruments::Meter t = instruments::thermometer(), ph = instruments::ph_meter();
			const bool lags = m.knob_on(item, Knob::ReadingLag);
			const double reads_c = m.instruments && lags && !std::isnan(item.read_kelvin) ? item.read_kelvin - 273.15 : v.celsius; // (its lag, Stage 52)
			v.read_c = instruments::rounded(reads_c + t.accuracy * m.drawn(item, Knob::ReadingError, item.id + ":thermometer"), m.digits(item, t.resolution));
			v.read_lag_k = reads_c - v.celsius; // (Stage 111)
			if (v.ph) {
				v.read_ph = instruments::rounded(*v.ph + ph.accuracy * m.drawn(item, Knob::ReadingError, item.id + ":ph"), m.digits(item, ph.resolution));
			}
			if (v.us_cm) { // (Stage 65)
				v.read_us_cm = instruments::conductivity_reading(instruments::conductivity_meter(), *v.us_cm, m.drawn(item, Knob::ReadingError, item.id + ":conductivity"), nullptr, !v.read_exact);
			}
			const instruments::Meter gauge = instruments::gauge(); // (Stage 54)
			v.read_kpa = instruments::rounded(v.pressure_kpa + gauge.accuracy * m.drawn(item, Knob::ReadingError, item.id + ":gauge"), m.digits(item, gauge.resolution));
			const glass::Vessel *g = item.glassware.empty() ? nullptr : glass::find(item.glassware, item.nominal_ml);
			if (g != nullptr && g->marks_ml > 0.0) {
				v.marks_ml = g->marks_ml;
				const double marks = m.drawn(item, Knob::ReadingTolerance, item.id + ":marks");
				v.read_ml = instruments::marks_ml(v.liquid_ml, m.digits(item, g->marks_ml), g->marks_error, marks);
				v.print_scale = 1.0 + g->marks_error * marks; // (Stage 345: its print, as read)
				if (v.boundary_ml >= 0.0) { // (Stage 560) and where its lowest liquid ends
					v.read_boundary_ml = instruments::marks_ml(v.boundary_ml, m.digits(item, g->marks_ml), g->marks_error, marks);
				}
				if (v.cloud_ml >= 0.0) { // (Stage 522) and where its cloud's top stands
					v.read_cloud_ml = instruments::marks_ml(v.cloud_ml, m.digits(item, g->marks_ml), g->marks_error, marks);
				}
				for (SubstanceView &row : v.contents) { // (Stage 485) where a solid rests, by the same marks
					if (row.rests_ml >= 0.0) {
						row.read_rests_ml = instruments::marks_ml(row.rests_ml, m.digits(item, g->marks_ml), g->marks_error, marks);
					}
				}
			}
			if (g != nullptr && g->syringe) {
				// (Stage 79) a syringe's scale at its plunger, read to half a division
				v.graduation_ml = g->graduation_ml;
				v.read_ml = instruments::rounded(v.plunger_ml, m.digits(item, 0.5 * g->graduation_ml));
				v.print_scale = 1.0; // (its scale true)
			}
			// volumetric glass (Stage 52): its class's tolerance; a mark's true volume; a burette's scale, read down from
			// its zero line; a graduated cylinder's; each read by instruments with its scale's error, in proportion to
			// how far along it the reading is, to a tenth of a division (one digit past the scale, as it is read)
			if (g != nullptr && g->tolerance_ml > 0.0) {
				v.tolerance_ml = g->tolerance_ml;
				v.graduation_ml = g->graduation_ml;
				if (g->mark) {
					v.mark_ml = m.mark_ml(item);
				}
				const double share = m.drawn(item, Knob::ReadingTolerance, item.id + ":scale");
				// (Stage 345) its print where its readings have it: a mark's at its true volume; a scale's off in proportion
				v.print_scale = g->mark && v.mark_ml && *v.mark_ml > 0.0 ? g->nominal_ml / *v.mark_ml : 1.0 + g->tolerance_ml * share / g->nominal_ml;
				if (g->zero > 0.0) {
					v.scale_ml = g->volume_below(g->zero) - v.condensed_ml;
					v.read_ml = instruments::rounded(*v.scale_ml + g->tolerance_ml * share * std::clamp(*v.scale_ml / g->nominal_ml, 0.0, 1.0), m.digits(item, g->graduation_ml / 10.0));
					v.marks_ml = g->graduation_ml;
				} else if (g->graduation_ml > 0.0) {
					v.read_ml = instruments::rounded(v.condensed_ml + g->tolerance_ml * share * std::clamp(v.condensed_ml / g->nominal_ml, 0.0, 1.0), m.digits(item, g->graduation_ml / 10.0));
					v.marks_ml = g->graduation_ml;
					if (v.boundary_ml >= 0.0) { // (Stage 560)
						v.read_boundary_ml = instruments::rounded(v.boundary_ml + g->tolerance_ml * share * std::clamp(v.boundary_ml / g->nominal_ml, 0.0, 1.0), m.digits(item, g->graduation_ml / 10.0));
					}
					if (v.cloud_ml >= 0.0) { // (Stage 522)
						v.read_cloud_ml = instruments::rounded(v.cloud_ml + g->tolerance_ml * share * std::clamp(v.cloud_ml / g->nominal_ml, 0.0, 1.0), m.digits(item, g->graduation_ml / 10.0));
					}
					for (SubstanceView &row : v.contents) { // (Stage 485) where a solid rests, on the same scale
						if (row.rests_ml >= 0.0) {
							row.read_rests_ml = instruments::rounded(row.rests_ml + g->tolerance_ml * share * std::clamp(row.rests_ml / g->nominal_ml, 0.0, 1.0), m.digits(item, g->graduation_ml / 10.0));
						}
					}
				}
			}
		}
	} else if (item.gas.on) {
		// (Stage 514) a Bunsen: its flame's temperature, its account of its heat
		v.celsius = m.kelvin(m.flame_cell(item)) - 273.15;
		v.gas = true;
		v.flame_c = m.kelvin(item.gas.ideal) - 273.15;
		v.released_kj = item.gas.released_j * 1e-3;
		v.vessel_kj = item.gas.vessel_j * 1e-3;
		v.plume_kj = item.gas.plume_j * 1e-3;
		v.light_kj = item.gas.light_j * 1e-3;
		v.released_w = m.released_w(item.cell);
		v.unburnt = knob_on(item, knobs::Knob::BurnerGas) && !(v.released_w > 0.0); // (Stage 1152)
		v.plume_w = m.edge_w(item.gas.plume, item.cell);
		v.gas_mol_s = item.valve > 0.0 ? m.gas_of(item, item.valve).mol_s : 0.0; // (Stage 769)
		if (!item.gas.make.empty()) { // (Stage 565) a cartridge's can; (Stage 595) a Meker's on the main, no can
			v.make = item.gas.make;
			const flame::Bunsen &make = m.make_of(item);
			if (make.can_volume > 0.0) {
				const CellState &can = m.world().snapshot_cell(item.gas.main);
				const CellMeta &meta = m.world().meta(item.gas.main);
				const Thermal t = thermal_state(m.table(), can, &meta);
				v.can_c = m.kelvin(item.gas.main) - 273.15;
				v.can_kpa = (t.defined ? t.pressure : m.world().room_pressure()) / 1000.0;
			}
			const SpeciesId liquid = make.can_volume > 0.0 ? m.table().liquid_of(m.fuel_of(item)) : SpeciesId{};
			const double rated = flame::gas_at(make, item.valve, item.air_open(), item.gas.ml_min).mol_s, now = m.gas_of(item, item.valve).mol_s;
			const double share = rated > 0.0 ? now / rated * (make.least + (1.0 - make.least) * std::min(item.valve, 1.0)) : 0.0; // (of its gas wide open)
			v.flame_valve = std::clamp((share - make.least) / (1.0 - make.least), 0.0, 1.0);
			v.starved = item.valve > 0.0 && share < 0.5 * make.least;
			v.fuel_left_g = liquid.index >= 0 ? m.world().amount(item.gas.main, liquid).mol() * static_cast<double>(m.table().molar_mass_ug(liquid)) * 1e-6 : 0.0;
		}
	} else if (item.spirit.on) {
		// (Stage 124) a spirit burner: its flame's zone's temperature; what its bottle and its wick's top hold, and its
		// glass (a balance weighs it as it weighs a vessel)
		v.celsius = m.kelvin(item.cell) - 273.15;
		v.flame_c = v.celsius;
		v.spirit = true;
		v.lit = m.spirit_lit(item);
		v.capped = item.spirit.capped;
		v.striking = item.spirit.struck > 0;
		{ // (Stage 587) its fuel and its wick
			const flame::Spirit &s = m.spirit_make(item);
			v.fuel = std::string(table.species(m.spirit_fuel(item)).id);
			v.make = item.spirit.fuel_name;
			v.spirit_kind = v.make.empty() ? std::string("spirit") : "spirit_" + v.make;
			v.wick_mm = item.spirit.wick_mm < 0.0 ? s.wick_mm : item.spirit.wick_mm;
			v.valve = (v.wick_mm - s.wick_least_mm) / (s.wick_most_mm - s.wick_least_mm);
		}
		v.released_kj = item.spirit.released_j * 1e-3; // (Stage 302)
		v.unburnt = !(m.released_w(item.cell) > 0.0); // (Stage 1152)
		v.vessel_kj = item.spirit.vessel_j * 1e-3;
		v.plume_kj = item.spirit.plume_j * 1e-3;
		v.light_kj = item.spirit.light_j * 1e-3;
		if (v.lit) {
			// (Stage 313) what it burns, a share of what its wick gives: its flame's size
			const double kg_mol = static_cast<double>(table.molar_mass_ug(m.spirit_fuel(item))) * 1e-9;
			v.burning = m.released_w(item.cell) / (flame::wick_kg_s(m.spirit_make(item)) / kg_mol * m.spirit_heat_j_mol(item));
			v.released_w = m.released_w(item.cell); // (Stage 319)
			v.plume_w = m.edge_w(item.spirit.plume, item.cell);
		}
		std::map<int32_t, int64_t> held;
		double kelvin = 0.0;
		for (const CellId c : { item.spirit.fuel, item.spirit.wick }) {
			const CellState &cell = m.world().snapshot_cell(c);
			cell.amount.each([&](size_t s, int64_t n) { held[static_cast<int32_t>(s)] += n; });
		}
		kelvin = m.kelvin(item.spirit.fuel);
		for (const auto &[s, q] : held) {
			if (q == 0) {
				continue;
			}
			const SpeciesDef &def = table.species(SpeciesId{ s });
			SubstanceView row;
			row.species = std::string(def.id);
			row.formula = chem::written(def.formula);
			row.phase = PHASE[static_cast<int>(def.phase)];
			row.mol = static_cast<double>(q) * MOL_PER_QUANTUM;
			row.g = row.mol * static_cast<double>(table.molar_mass_ug(SpeciesId{ s })) * 1e-6;
			row.ml = (def.phase == Phase::Gas ? row.mol * GAS_CONSTANT * kelvin / world().room_pressure() : row.mol * molar_volume_at(table, def, kelvin)) * 1e6;
			if (def.phase == Phase::Liquid) {
				v.liquid_ml += row.ml;
			}
			v.contents.push_back(row);
		}
		if (item.spirit.glass_g > 0.0) {
			const SpeciesDef &def = table.species(builtin::glass);
			SubstanceView row;
			row.species = std::string(def.id);
			row.formula = chem::written(def.formula);
			row.phase = PHASE[static_cast<int>(def.phase)];
			row.wall = true;
			row.g = item.spirit.glass_g;
			row.mol = row.g / (static_cast<double>(table.molar_mass_ug(builtin::glass)) * 1e-6);
			v.contents.push_back(row);
		}
	} else {
		v.celsius = m.world().meta(item.cell).reservoir_temperature - 273.15;
	}
	if (shaped && item.kind == Kind::Vessel) {
		m.going_into(item, v); // (Stage 701)
	}
	if (shaped && holds_matter(item)) { // (Stage 1165, GAME_SPEC §13.24) what turned in it over the last lab second: the screen's view
		signs_into(item, v);
		const std::string rs1 = check_RS1(v); // (§18 RS1)
		CHEM_ASSERT(rs1.empty(), rs1.c_str());
	}
	return v;
}

// (Stage 159, design) an electrode's plume of bubbles: a column about its rod 8 mm in radius, the width hydrogen's
// bubbles spread to as they rise from a rod (seen either side of the rod, which stands in front of it)
constexpr double PLUME_RADIUS_M = 0.008;

// (Stage 45; Stage 768: the step's boil-over reads it too) what a vessel's floor is under its liquid: the heat it passed
// in the last step (its contacts' flows, a burner's under a vessel with no rings), its depth, its pressure; false for
// one with no water in it on the bench, upright
auto Lab::Impl::floor_now(const Item &item, double kelvin, bubbles::Floor &f) const -> bool {
	// (Stage 1077, the user's "Two layers") a layered vessel boils by its layers: its floor's liquid is its lowest
	// layer's, at that layer's own temperature, under the whole column's depth; its bubbles rise through each layer
	// above at that layer's own (bubbles::Floor::layers). (Stage 838) its floor's liquid is its lowest layer's always
	const bool layers = layered(item);
	const CellId on_floor = lowest_cell(item);
	kelvin = on_floor != item.cell ? this->kelvin(on_floor) : kelvin;
	const CellState &cell = world().snapshot_cell(on_floor);
	if (item.place != Place::Bench || item.inverted || item.pours_into >= 0 || cell.amount[static_cast<size_t>(builtin::water.index)] <= 0) {
		return false;
	}
	const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
	const Fill fill = this->fill(item);
	if (g == nullptr || !fill.defined) {
		return false;
	}
	f = bubbles::Floor{};
	f.table = &table(); // (Stage 148)
	const double r = g->radius_inside(g->floor + 1e-3) * 1e-2; // m
	f.floor_m2 = 3.14159265358979323846 * r * r;
	f.perimeter_m = 2.0 * 3.14159265358979323846 * r;
	f.depth_m = std::max(g->level(fill.condensed * 1e6) - g->floor, 0.0) * 1e-2;
	f.bulk_c = kelvin - 273.15;
	f.pressure_pa = pressure_pa(item);
	f.water_activity = activity(table(), cell, builtin::water, &world().meta(on_floor));
	f.water_kg = static_cast<double>(cell.amount[static_cast<size_t>(builtin::water.index)]) * chem::MOL_PER_QUANTUM * static_cast<double>(table().molar_mass_ug(builtin::water)) * 1e-9; // (Stage 1192)
	if (layers) { // (Stage 1077) its layers from the floor up: each one's top, at the volume under it, and its temperature
		std::vector<CellId> up = layers_of(item);
		std::reverse(up.begin(), up.end());
		up.push_back(item.cell);
		double under_m3 = 0.0;
		for (const CellId c : up) {
			const double at = this->kelvin(c);
			const Fill own = fill_of(table(), world().snapshot_cell(c), at, &world().meta(c));
			if (own.defined && own.condensed > 0.0) {
				under_m3 += own.condensed;
				f.layers.push_back({ std::max(g->level(under_m3 * 1e6) - g->floor, 0.0) * 1e-2, at - 273.15, activity(table(), world().snapshot_cell(c), builtin::water, &world().meta(c)) });
			}
		}
	}
	f.nucleating = item.floor_nucleating;
	f.level = !knob_on(item, knobs::Knob::PressureHead); // (Stage 428)
	f.heat_w = floor_heat_w(item);
	return true;
}

auto Lab::Impl::floor_heat_w(const Item &item) const -> double {
	double heat_w = 0.0;
	const StepFlows &flows = sim->flows();
	const std::span<const Edge> edges = world().edges();
	for (const Item::Contact &c : item.contacts) { // (Stage 53) what its floor passed into its column
		const size_t slot = static_cast<size_t>(c.edge.index) * PROCESSES + static_cast<size_t>(Process::Heat);
		if (c.ring == 0 && c.edge.index >= 0 && slot < flows.energy.size()) {
			const Edge &e = edges[static_cast<size_t>(c.edge.index)];
			heat_w += (e.b == c.cell ? 1.0 : -1.0) * static_cast<double>(flows.energy[slot]) * JOULE_PER_QUANTUM / sim->flows_seconds();
		}
	}
	for (const Item &b : items) {
		if (b.kind != Kind::Burner || b.heats.index < 0 || static_cast<size_t>(b.heats.index) >= edges.size() || !item.rings.empty()) {
			continue;
		}
		const Edge &e = edges[static_cast<size_t>(b.heats.index)];
		const size_t slot = static_cast<size_t>(b.heats.index) * PROCESSES + static_cast<size_t>(Process::Heat);
		const std::vector<CellId> column = layers_of(item);
		const bool ours = e.a == item.cell || e.b == item.cell || std::find(column.begin(), column.end(), e.a) != column.end();
		if (ours && slot < flows.energy.size()) {
			heat_w += (e.b == item.cell ? 1.0 : -1.0) * static_cast<double>(flows.energy[slot]) * JOULE_PER_QUANTUM / sim->flows_seconds();
		}
	}
	return heat_w;
}

auto Lab::Impl::bubbles_into(const Item &item, double kelvin, ItemView &v) const -> void {
	bubbles::Floor f;
	if (!floor_now(item, kelvin, f)) {
		return;
	}
	const CellState &cell = world().snapshot_cell(lowest_cell(item));
	const StepFlows &flows = sim->flows();
	// the gas its rated reactions made this step in the liquid, at its temperature and pressure. (Stage 316) A vapour of
	// its own liquid (water's from a hydroxide's dehydration) condenses in it under its boiling point and leaves in no
	// bubble of its own: what boils is the heat's (bubbles::boil)
	const auto condenses = [&](SpeciesId gas) {
		const std::string_view formula = table().species(gas).formula;
		for (size_t k = cell.amount.first(); k < cell.amount.size(); k = cell.amount.after(k)) {
			const chem::SpeciesDef &d = table().species(SpeciesId{ static_cast<int32_t>(k) });
			if (d.phase == Phase::Liquid && d.formula == formula && cell.amount[k] > 0) {
				return true;
			}
		}
		return false;
	};
	double gas_mol = 0.0;
	for (const CellId c : holding(item)) { // (Stage 838: its liquid's reactions, in its layers)
		const auto at = static_cast<size_t>(c.index);
		for (size_t k = at < flows.extent.size() ? flows.extent[at].first() : SIZE_MAX; k < sim->rated().size(); k = flows.extent[at].after(k)) {
			for (const Term &t : sim->rated()[k].terms()) {
				if (table().species(t.species).phase == Phase::Gas && !condenses(t.species)) {
					gas_mol += std::max(static_cast<double>(flows.extent[at][k]) * t.nu, 0.0) * MOL_PER_QUANTUM;
				}
			}
		}
	}
	// (Stage 151) the gas its electrodes made this step in its liquid (hydrogen at a cathode); (Stage 159) a plume about the
	// rod that makes the most, its bubbles rising through a column about it as a floor's would through the floor's
	std::vector<double> rod_mol;
	std::vector<std::string> names;
	{
		std::vector<CellId> column = layers_of(item);
		column.push_back(item.cell);
		const chem::Circuit c = circuit_now(&names);
		rod_mol.assign(c.electrodes.size(), 0.0);
		for (const Conducted &k : sim->conducted()) {
			for (const Conducted::Interface &i : k.interfaces) {
				if (i.electrons == 0 || i.electrode >= rod_mol.size() || std::find(column.begin(), column.end(), i.liquid) == column.end()) {
					continue;
				}
				const HalfReaction &half = table().electrodes().halves()[static_cast<size_t>(i.half)]; // (Stage 478: the lab's table's)
				for (const Term &t : half.terms()) {
					if (table().species(t.species).phase == Phase::Gas) {
						rod_mol[i.electrode] += std::max(static_cast<double>(i.electrons) / static_cast<double>(half.electrons()) * static_cast<double>(t.nu), 0.0) * MOL_PER_QUANTUM;
					}
				}
			}
		}
	}
	const auto most = std::max_element(rod_mol.begin(), rod_mol.end());
	if (most != rod_mol.end() && *most > 0.0) {
		const chem::Circuit::Electrode rod;
		const double radius = PLUME_RADIUS_M;
		bubbles::Floor p = f;
		p.floor_m2 = 3.14159265358979323846 * radius * radius;
		p.perimeter_m = 2.0 * 3.14159265358979323846 * radius;
		p.depth_m = f.depth_m; // (its gate, and its foot's pressure)
		p.heat_w = 0.0;
		p.gas_m3_s = *most * GAS_CONSTANT * kelvin / f.pressure_pa / sim->flows_seconds();
		const bubbles::Bubbles column = bubbles::boil(p);
		v.plume_extinction = column.gas_extinction * 0.01; // a cm
		v.plume_number = column.gas_number * 1e-6; // a cubic cm
		v.gas_radius_cm = column.gas_diameter_m * 50.0;
		v.gas_rise_cm_s = column.gas_rise * 100.0;
		v.plume_radius_cm = radius * 100.0;
		v.plume_foot_cm = rod.foot * 100.0;
		v.plume_rod = names[static_cast<size_t>(most - rod_mol.begin())];
		if (column.gas_diameter_m > 0.0) { // (Stage 715) its bubbles a second, for the sound
			v.plume_per_s = p.gas_m3_s / (3.14159265358979323846 / 6.0 * column.gas_diameter_m * column.gas_diameter_m * column.gas_diameter_m);
			v.plume_bubble_cm = column.gas_diameter_m * 50.0;
		}
		for (size_t k = 0; k < rod_mol.size(); ++k) {
			gas_mol += k == static_cast<size_t>(most - rod_mol.begin()) ? 0.0 : rod_mol[k]; // (any other rod's: through the liquid)
		}
	}
	f.gas_m3_s = gas_mol * GAS_CONSTANT * kelvin / f.pressure_pa / sim->flows_seconds();
	const bubbles::Bubbles b = bubbles::boil(f);
	v.depth_cm = f.depth_m * 100.0;
	if (const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml); g != nullptr && item.swell > 0.0) {
		// (Stage 768) swollen by its vapour: its bubbles to its swollen surface
		v.depth_cm = std::max(g->level(this->fill(item).condensed * 1e6 + item.swell * 1e6) - g->floor, v.depth_cm);
	}
	v.floor_c = b.floor_c;
	v.floor_boils_c = b.saturation_floor_c;
	v.boiling = b.boiling;
	v.bubbles_surface = (b.boiling && b.surface) || b.gas_extinction > 0.0;
	v.bubbles_cm = v.bubbles_surface ? v.depth_cm : b.boiling ? b.end_m * 100.0 : 0.0;
	v.bubble_mm = b.diameter_m * 1000.0;
	v.bubble_extinction = b.extinction_floor * 0.01; // a cm
	v.bubble_exponent = b.exponent;
	v.gas_extinction = b.gas_extinction * 0.01;
	// (Stage 1357) where they end: at the surface, the surface its vapour swells it to (Stage 768), as the sound hears them
	// burst there; the column's own depth (b.end_m's) stopped the picture's short of it by the swell
	v.bubbles_end_cm = b.surface && b.boiling ? std::max(v.depth_cm, b.end_m * 100.0) : b.end_m * 100.0;
	// (Stage 233) each bubble's size, rise and number, for the picture
	v.bubble_number = b.number_floor * 1e-6;
	v.bubble_radius_cm = b.diameter_m * 50.0;
	v.bubble_rise_cm_s = b.rise_floor * 100.0;
	v.gas_number = b.gas_number * 1e-6;
	if (b.gas_number > 0.0) { // (the plume's, where there is no other gas)
		v.gas_radius_cm = b.gas_diameter_m * 50.0;
		v.gas_rise_cm_s = b.gas_rise * 100.0;
	}
	// (Stage 715, GAME_SPEC §13.22) what the sound takes: the bubbles a second, the liquid, what crushes a steam bubble
	v.steam_per_s = b.boiling ? b.per_second : 0.0;
	v.gas_per_s = b.gas_diameter_m > 0.0 ? f.gas_m3_s / (3.14159265358979323846 / 6.0 * b.gas_diameter_m * b.gas_diameter_m * b.gas_diameter_m) : 0.0;
	const bubbles::Water liquid = bubbles::water_at(f.bulk_c, &table());
	v.liquid_kg_m3 = liquid.rho;
	v.liquid_nu = liquid.nu;
	v.liquid_pa = f.pressure_pa;
	v.subcooled_pa = std::max(f.pressure_pa - f.water_activity * bubbles::saturation_pressure(kelvin, &table()), 0.0);
	v.subcooled_k = b.boiling ? std::max(b.saturation_top_c - f.bulk_c, 0.0) : 0.0;
	v.steam_void = b.boiling && f.depth_m > 0.0 ? b.holdup_floor * std::min(b.end_m / f.depth_m, 1.0) / (b.exponent + 1.0) : 0.0;
}

// (Stage 369, GAME_SPEC §11 Steam over a mouth) what an open mouth sends out into the room, a second: each gas by the
// step's own law at the mouth (Simulation::exchange_gases: by diffusion and by buoyancy, D c G + c_q Q, times its
// fractions' difference, the rate the step's relaxation starts at) and what the last step's settling drove out (the
// vessel's gas, as it is mixed); the liquids' vapours among them, the heat they carry over the room's, and how much
// lighter they are than as much of the room's air. Derived from the state: a load draws the same steam
auto Lab::Impl::cloud_into(const Item &x, ItemView &v) const -> void {
	v.cloud = cloud::Source{};
	if (x.kind != Kind::Vessel || x.burst || x.mouth.index < 0 || x.glassware.empty() || x.cell.index < 0) {
		return;
	}
	const Edge &e = world().edges()[static_cast<size_t>(x.mouth.index)];
	if (!e.open || e.conduit.count > 0 || (e.a != air && e.b != air) || (e.a != x.cell && e.b != x.cell)) {
		return; // (shut, a nozzle, or a mouth on anything but the room)
	}
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr) {
		return;
	}
	const chem::SpeciesTable &t = table();
	const CellState &in = world().snapshot_cell(x.cell), &out = world().snapshot_cell(air);
	const double tin = kelvin(x.cell), tout = kelvin(air);
	double na = 0.0, nb = 0.0, m_in = 0.0, m_out = 0.0, cp_out = 0.0, cp_in = 0.0;
	for (size_t s = either_from(in.amount, out.amount, 0); s < in.amount.size(); s = either_from(in.amount, out.amount, s + 1)) {
		const chem::SpeciesDef &d = t.species(SpeciesId{ static_cast<int32_t>(s) });
		if (d.phase == Phase::Gas) {
			const double mass = static_cast<double>(t.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9; // kg/mol
			na += static_cast<double>(in.amount[s]) * MOL_PER_QUANTUM;
			nb += static_cast<double>(out.amount[s]) * MOL_PER_QUANTUM;
			m_in += static_cast<double>(in.amount[s]) * MOL_PER_QUANTUM * mass;
			m_out += static_cast<double>(out.amount[s]) * MOL_PER_QUANTUM * mass;
			cp_out += static_cast<double>(out.amount[s]) * MOL_PER_QUANTUM * d.cp;
			cp_in += static_cast<double>(in.amount[s]) * MOL_PER_QUANTUM * d.cp;
		}
	}
	if (!(na > 0.0) || !(nb > 0.0) || !(tin > 0.0) || !(tout > 0.0)) {
		return;
	}
	const double mean_k = 0.5 * (tin + tout), c = chem::P_ATMOSPHERE / (chem::GAS_CONSTANT * mean_k);
	const double pa_in = pressure_pa(x), pa_out = world().room_pressure();
	const double c_q = 0.5 * ((pa_in > 0.0 ? pa_in : pa_out) + pa_out) / (chem::GAS_CONSTANT * mean_k);
	// what settling drove out, mol/s of the vessel's gas as it is mixed
	double settled = 0.0;
	const StepFlows &flows = sim->flows();
	const size_t slot = static_cast<size_t>(x.mouth.index) * PROCESSES + static_cast<size_t>(Process::Settle);
	if (slot < flows.grams.size() && sim->flows_seconds() > 0.0 && m_in > 0.0) {
		const double out_g = (e.a == x.cell ? 1.0 : -1.0) * flows.grams[slot];
		settled = std::max(out_g, 0.0) * 1e-3 / sim->flows_seconds() / (m_in / na);
	}
	cloud::Source &src = v.cloud;
	src.table = &table(); // (Stage 478)
	// (Stage 813) its gas at its mouth's height, by its layer (§6 Gas layers): what the plumes' reader sends
	std::vector<double> at_mouth;
	if (!world().gas_at(x.cell, in, world().meta(x.cell).gas_mouth, at_mouth)) {
		at_mouth.clear();
	}
	src.mouth_m = 0.01 * g->mouth();
	if (x.holds >= 0 && items[static_cast<size_t>(x.holds)].kind == Kind::Stopper && items[static_cast<size_t>(x.holds)].bore_mm > 0.0) {
		src.mouth_m = 0.5e-3 * items[static_cast<size_t>(x.holds)].bore_mm; // (through its stopper's bore)
	}
	src.mouth_k = tin;
	src.room_k = tout;
	src.pressure_pa = pa_out;
	src.air_kg_m3 = gas_density(air);
	src.air_cp = m_out > 0.0 ? cp_out / m_out : src.air_cp;
	const double air_molar = m_out / nb;
	// (Stage 382) the buoyant exchange: as many moles out at the vessel's gas as come in at the room's, so its heat over
	// the room's and its lightness are its whole gas's (the room's air it carries out warm rises too; counted by the
	// gases it sends out on net alone, a flask of iodine's heavy vapour sank)
	const double swapped = c_q * e.convection;
	src.sensible_w += swapped * (cp_in / na) * (tin - tout);
	src.light_kg_s += swapped * (air_molar - m_in / na);
	// (GAME_SPEC §11, "The heat it rises by") the heater under it: what its burning's gas carries past the vessel joins
	// the plume, its heat, its gas and the water it made
	const int self = static_cast<int>(&x - items.data());
	for (const Item &burner : items) {
		if (burner.kind != Kind::Burner || burner.under != self) {
			continue;
		}
		if (burner.spirit.on) {
			if (!spirit_lit(burner)) {
				continue;
			}
			// ethanol burnt with the air it takes: C2H5OH + 3 O2 (+ 11.28 N2) -> 2 CO2 + 3 H2O (+ 11.28 N2); (Stage 587) another
			// fuel CxHyOz the same way, x CO2, y/2 H2O and its oxygen's nitrogen
			const double j_mol = spirit_heat_j_mol(burner);
			const double mol_s = j_mol > 0.0 ? released_w(burner.cell) / j_mol : 0.0;
			src.heater_w += std::max(edge_w(burner.spirit.plume, burner.cell), 0.0);
			if (burner.spirit.fuel_name.empty()) {
				src.heater_mol_s += 16.28 * mol_s;
				src.heater_water_mol_s += 3.0 * mol_s;
			} else {
				double carbon = 0.0, hydrogen = 0.0, oxygen = 0.0;
				const SpeciesDef &fuel = t.species(spirit_fuel(burner));
				for (int el = 0; el < t.element_count(); ++el) {
					const double n = static_cast<double>(fuel.atoms[static_cast<size_t>(el)]);
					carbon = t.element(el).symbol == "C" ? n : carbon;
					hydrogen = t.element(el).symbol == "H" ? n : hydrogen;
					oxygen = t.element(el).symbol == "O" ? n : oxygen;
				}
				src.heater_mol_s += (carbon + 0.5 * hydrogen + 3.76 * (carbon + 0.25 * hydrogen - 0.5 * oxygen)) * mol_s;
				src.heater_water_mol_s += 0.5 * hydrogen * mol_s;
			}
		} else {
			// methane burnt with the air it takes: CH4 + 2 O2 (+ 7.52 N2) -> CO2 + 2 H2O (+ 7.52 N2)
			// (Stage 514: as the kernel burned it; a body's, its gas's burning off, what its valve's gas would give)
			shimmer::Heat heat = shimmer::bunsen_heat({ burner.valve, burner.air_open() }, t, vessel_w(burner));
			if (burner.gas.on && knob_on(burner, knobs::Knob::BurnerGas)) {
				heat.released_w = released_w(burner.cell);
				heat.plume_w = heat.released_w > 0.0 ? std::max(edge_w(burner.gas.plume, burner.cell), 0.0) : 0.0; // (shut, what stood in it leaves as it goes out)
			}
			// (Stage 565) a cartridge's fuel CxHyOz the same way: x CO2, y/2 H2O and the oxygen's nitrogen, 3.76 a mole
			const SpeciesId fuel = burner.gas.on ? fuel_of(burner) : chem::builtin::methane;
			const double j_mol = flame::burnt_j_mol(t, fuel);
			const double mol_s = j_mol > 0.0 ? heat.released_w / j_mol : 0.0;
			double carbon = 1.0, hydrogen = 4.0, oxygen = 0.0;
			if (fuel != chem::builtin::methane) {
				for (int el = 0; el < t.element_count(); ++el) {
					const double n = static_cast<double>(t.species(fuel).atoms[static_cast<size_t>(el)]);
					carbon = t.element(el).symbol == "C" ? n : carbon;
					hydrogen = t.element(el).symbol == "H" ? n : hydrogen;
					oxygen = t.element(el).symbol == "O" ? n : oxygen;
				}
			}
			src.heater_w += heat.plume_w;
			src.heater_mol_s += (fuel == chem::builtin::methane ? 10.52 : carbon + 0.5 * hydrogen + 3.76 * (carbon + 0.25 * hydrogen - 0.5 * oxygen)) * mol_s; // (methane's as it was, to its bit)
			src.heater_water_mol_s += 0.5 * hydrogen * mol_s;
		}
	}
	for (size_t s = either_from(in.amount, out.amount, 0); s < in.amount.size(); s = either_from(in.amount, out.amount, s + 1)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const chem::SpeciesDef &d = t.species(id);
		if (d.phase != Phase::Gas || (in.amount[s] == 0 && out.amount[s] == 0)) {
			continue;
		}
		const double xa = static_cast<double>(in.amount[s]) * MOL_PER_QUANTUM / na, xb = static_cast<double>(out.amount[s]) * MOL_PER_QUANTUM / nb;
		const double diffusion = e.exchange > 0.0 ? chem::gas_diffusion(t, id, mean_k) : 0.0;
		const double mol_s = ((diffusion > 0.0 ? diffusion * c * e.exchange : 0.0) + c_q * e.convection_of(id)) * (xa - xb) + settled * xa; // (Stage 721)
		if (!(mol_s > 0.0)) {
			continue;
		}
		const double mass = static_cast<double>(t.molar_mass_ug(id)) * 1e-9;
		// (Stage 382) its heat and lightness by diffusion and settling; the buoyant exchange's are its whole gas's, below
		const double own = std::max(mol_s - c_q * e.convection_of(id) * (xa - xb), 0.0);
		src.sensible_w += own * d.cp * (tin - tout);
		src.light_kg_s += own * (air_molar - mass);
		src.gases.push_back(cloud::Source::Gas{ id.index, mol_s, xa, xb, at_mouth.size() > s ? at_mouth[s] : xa });
		// a liquid's vapour: the table's liquid of the same atoms
		if (const SpeciesId l = t.liquid_of(id); t.has(l) && !frozen_on_the_line(t, t.species(l), std::max(tin, tout))) {
			const chem::SpeciesDef &liquid = t.species(l);
			cloud::Vapour vapour;
			vapour.mol_s = mol_s;
			vapour.x_mouth = xa;
			vapour.x_room = xb;
			vapour.dh = d.hf - liquid.hf;
			vapour.ds = d.s0 - liquid.s0;
			vapour.dcp = d.cp - liquid.cp;
			vapour.molar_kg = mass;
			vapour.liquid_kg_m3 = mass / liquid.molar_volume;
			vapour.water = id == builtin::steam;
			src.vapours.push_back(vapour);
		}
	}
}

auto Lab::Impl::pressure_pa(const Item &x) const -> double {
	if (x.kind == Kind::Burner || x.cell.index < 0) {
		return world().room_pressure();
	}
	const CellMeta &meta = world().meta(x.cell);
	const Thermal t = thermal_state(table(), world().snapshot_cell(x.cell), &meta);
	// (Stage 79) a sealed syringe with next to no gas: the pressure its plunger stood at (its liquid's, as the forces
	// on the plunger hold it)
	if (meta.piston.area > 0.0 && meta.sealed && meta.piston.pressure > 0.0 && (!t.defined || t.free_volume < meta.volume * 1e-6)) {
		return meta.piston.pressure;
	}
	return t.defined ? t.pressure : world().room_pressure();
}

auto Lab::Impl::fit_piston(const Item &x) -> bool {
	const glass::Vessel *g = syringe_of(x);
	if (g == nullptr) {
		return false;
	}
	const bool held = x.hand || x.locked;
	if (!held && x.weight_g > 0.0) { // (Stage 780) a weight on it: a steady force inward, all the way to its stop
		return fit_piston(x, true, 0.0, x.weight_g * 1e-3 * chem::STANDARD_GRAVITY);
	}
	return fit_piston(x, held, x.hand ? x.hand_m3 : x.lock_m3, x.hand ? instruments::hand_force() : g->clamp);
}

auto Lab::Impl::fit_piston(const Item &x, bool held, double target, double most) -> bool {
	const glass::Vessel *g = syringe_of(x);
	if (g == nullptr || x.plunges.index < 0) {
		return false;
	}
	Piston p;
	p.area = g->plunger_area() * 1e-4;
	// (Stage 402, W1 off) a frictionless plunger, its drag a thousandth: its losses at a hand's pace some 1e-4 of the
	// compression's work (a drag of none the closure could not solve: a free plunger's speed is its force over it)
	const bool losses = knob_on(x, knobs::Knob::PistonLosses);
	p.friction = losses ? g->plunger_friction : 0.0;
	p.drag = losses ? g->plunger_drag : g->plunger_drag * 1e-3;
	p.least = g->volume_below(g->plunger_least) * 1e-6;
	p.most = g->volume_below(g->plunger_most) * 1e-6;
	p.held = held;
	p.target = held ? std::clamp(target, p.least, p.most) : 0.0;
	p.hand_most = most;
	p.hand_speed = x.hand ? instruments::hand_speed() : 0.0; // (a hand's pace; a lock holds where it stands)
	p.work = x.plunges;
	const Piston &was = world().meta(x.cell).piston;
	p.force = was.force;
	p.pressure = was.pressure;
	p.moved = was.moved;
	return world().set_piston(x.cell, p) == Refusal::None;
}

auto Lab::Impl::chains_of(const Item &x) const -> std::vector<std::vector<CellId>> {
	const World &w = world();
	const std::span<const Edge> edges = w.edges();
	if (above_of != &w || above_version != w.topology_version() || above_edges != edges.size()) {
		below_of.assign(static_cast<size_t>(w.cell_count()), {});
		for (const Edge &e : edges) {
			const auto b = static_cast<size_t>(e.b.index);
			if (e.open && e.column && e.b.index >= 0 && e.a.index >= 0 && b < below_of.size()) {
				below_of[b].push_back(e.a.index);
			}
		}
		above_of = &w;
		above_version = w.topology_version();
		above_edges = edges.size();
	}
	std::vector<std::vector<CellId>> out;
	if (x.cell.index < 0 || static_cast<size_t>(x.cell.index) >= below_of.size()) {
		return out;
	}
	for (const int32_t head : below_of[static_cast<size_t>(x.cell.index)]) {
		std::vector<CellId> chain;
		for (int32_t at = head; at >= 0 && chain.size() <= below_of.size();) {
			chain.push_back(CellId{ at });
			const std::vector<int32_t> &next = below_of[static_cast<size_t>(at)];
			at = next.empty() ? -1 : next.front();
		}
		out.push_back(std::move(chain));
	}
	std::stable_sort(out.begin(), out.end(), [&](const auto &p, const auto &q) { return w.meta(p.front()).side < w.meta(q.front()).side; });
	return out;
}

auto Lab::Impl::layers_of(const Item &x) const -> std::vector<CellId> {
	std::vector<CellId> out;
	for (const std::vector<CellId> &chain : chains_of(x)) {
		out.insert(out.end(), chain.begin(), chain.end());
	}
	return out;
}

auto Lab::Impl::layered(const Item &x) const -> bool {
	const std::vector<CellId> layers = layers_of(x);
	return std::any_of(layers.begin(), layers.end(), [&](CellId c) { return world().snapshot_cell(c).amount.any(); });
}

auto Lab::Impl::holding(const Item &x) const -> std::vector<CellId> {
	std::vector<CellId> cells{ x.cell };
	if (layered(x)) {
		const std::vector<CellId> layers = layers_of(x);
		cells.insert(cells.end(), layers.begin(), layers.end());
	}
	return cells;
}

auto Lab::Impl::whole(const Item &x) const -> CellState {
	CellState out = world().snapshot_cell(x.cell);
	for (const CellId c : layers_of(x)) {
		const CellState &l = world().snapshot_cell(c);
		l.amount.each([&](size_t s, int64_t n) { out.amount[s] += n; });
		l.particles.each([&](size_t s, int64_t n) { out.particles[s] += n; });
		out.energy += l.energy;
	}
	return out;
}

auto Lab::Impl::holds_condensed(CellId c) const -> bool {
	if (c.index < 0 || c.index >= static_cast<int32_t>(world().cell_count())) {
		return false; // (an item with no cell of its own)
	}
	const chem::SparseCounts &held = world().snapshot_cell(c).amount;
	for (size_t s = held.first(); s < held.size(); s = held.after(s)) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (held[s] > 0 && !def.wall && def.phase != Phase::Gas) {
			return true;
		}
	}
	return false;
}

auto Lab::Impl::surface_of(const Item &x) const -> CellId {
	// (Stage 838) a top that holds gas is the vessel's gas: a trace of dew or spray in it is not the liquid's surface,
	// which is its first layer that holds any (what is poured joins that liquid, and mixes with it at once)
	bool gas = false;
	if (x.cell.index >= 0 && x.cell.index < static_cast<int32_t>(world().cell_count())) {
		const chem::SparseCounts &held = world().snapshot_cell(x.cell).amount;
		for (size_t s = held.first(); s < held.size() && !gas; s = held.after(s)) {
			gas = held[s] > 0 && table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas;
		}
	}
	if (holds_condensed(x.cell) && !gas) {
		return x.cell;
	}
	for (const CellId c : layers_of(x)) {
		if (holds_condensed(c)) {
			return c;
		}
	}
	return x.cell;
}

auto Lab::Impl::top_cells(const Item &x) const -> std::vector<CellId> {
	std::vector<CellId> cells{ x.cell };
	for (const CellId c : layers_of(x)) {
		if (holds_condensed(c)) {
			cells.push_back(c);
			break;
		}
	}
	return cells;
}

auto Lab::Impl::top_of(const Item &x) const -> CellState {
	const std::vector<CellId> cells = top_cells(x);
	CellState out = world().snapshot_cell(x.cell);
	for (size_t k = 1; k < cells.size(); ++k) {
		const CellState &l = world().snapshot_cell(cells[k]);
		l.amount.each([&](size_t s, int64_t n) { out.amount[s] += n; });
		l.particles.each([&](size_t s, int64_t n) { out.particles[s] += n; });
		out.energy += l.energy;
	}
	return out;
}

auto Lab::Impl::stacked(const Item &x) const -> bool {
	int cells = holds_condensed(x.cell) ? 1 : 0;
	for (const CellId c : layers_of(x)) {
		cells += holds_condensed(c) ? 1 : 0;
	}
	return cells > 1;
}

auto Lab::Impl::grams(const Item &x, SpeciesId s) const -> double {
	if (table().has(s) && table().species(s).retired) {
		// (Stage 63) a retired formula unit: as many of it as the item's dissolved matter makes (as lab::grams reads it
		// from the view)
		std::vector<std::pair<SpeciesId, double>> dissolved;
		for (const CellId c : holding(x)) {
			if (c.index < 0) {
				continue; // (nothing's: as World::amount answers of it)
			}
			world().snapshot_cell(c).amount.each([&](size_t k, int64_t n) {
				const SpeciesId held{ static_cast<int32_t>(k) };
				if (table().species(held).phase == Phase::Aqueous && n > 0) {
					dissolved.emplace_back(held, world().amount(c, held).mol());
				}
			});
		}
		return formula_units(table(), dissolved, s) * static_cast<double>(table().molar_mass_ug(s)) * 1e-6;
	}
	return grams(holding(x), s);
}

auto Lab::Impl::grams(const std::vector<CellId> &cells, SpeciesId s) const -> double {
	double g = grams(cells.front(), s);
	for (size_t k = 1; k < cells.size(); ++k) {
		g += grams(cells[k], s);
	}
	return g;
}

double LayerView::solution_ml() const {
	double ml = liquid_ml;
	for (const SubstanceView &s : contents) {
		ml += liquid_ml > 0.0 && s.phase == 'a' && !s.wall ? s.ml : 0.0;
	}
	return liquid_ml > 0.0 ? std::max(ml + solutes_mixing_ml, 0.0) : 0.0;
}

// (Stage 716, GAME_SPEC §11 What comes in) a mix of a stream's liquid (the cell it leaves from, as `leaving` has it) and
// the liquid it lands in (its top's), the stream's `share` of the volume, its gases left out, at the liquid's temperature
// (no heat of mixing: a drop is a hundredth of the liquid it is drawn in): its whole amounts taken to the kernel's own
// solve of them, the speciation that settles a cell (Stage 161), and made a layer as a cell is
auto Lab::Impl::mixed(const Item &into, const Item &from, std::span<const double> shares) const -> std::vector<LayerView> {
	std::vector<LayerView> out;
	if (into.cell.index < 0 || from.cell.index < 0) {
		return out;
	}
	const CellId into_cell = into.cell, leaves = from.pours_into >= 0 && !from.inverted ? from.cell : lowest_cell(from);
	const CellState &b = world().snapshot_cell(into_cell), &s = world().snapshot_cell(leaves);
	const double vb = liquid_m3(b, volume_kelvin(into_cell)), vs = liquid_m3(s, volume_kelvin(leaves)), kelvin_b = kelvin(into_cell);
	if (!(vb > 0.0) || !(vs > 0.0)) {
		return out;
	}
	const SpeciesTable &t = table();
	for (const double share : shares) {
		// (as much as the liquid it lands in: the stream's share of it, the liquid's the rest)
		CellState mix;
		mix.amount = SparseCounts(static_cast<size_t>(t.species_count()));
		const auto add = [&](const CellState &c, double times) {
			for (size_t k = c.amount.first(); k < c.amount.size(); k = c.amount.after(k)) {
				const SpeciesDef &def = t.species(SpeciesId{ static_cast<int32_t>(k) });
				if (def.phase != Phase::Gas && !def.wall) {
					mix.amount[k] = mix.amount[k] + static_cast<int64_t>(static_cast<double>(c.amount[k]) * times);
				}
			}
		};
		add(s, share * vb / vs);
		add(b, 1.0 - share);
		bool ok = true;
		const double joules = chem::enthalpy_at(t, mix, kelvin_b, ok);
		if (!ok) {
			continue;
		}
		mix.energy = static_cast<int64_t>(joules / JOULE_PER_QUANTUM);
		const std::vector<double> real = sim->speciation(mix, world().meta(into_cell));
		LayerView l;
		l.liquid_ml = liquid_m3(mix, kelvin_b) * 1e6;
		if (l.liquid_ml > 0.0) {
			l.liquids_mixing_ml = chem::volume_of_mixing(t, mix, kelvin_b, false) * 1e6;
			l.solutes_mixing_ml = chem::volume_of_mixing(t, mix, kelvin_b, true) * 1e6 - l.liquids_mixing_ml;
		}
		l.celsius = kelvin_b - 273.15;
		static const char PHASE[] = { 's', 'l', 'g', 'a' };
		for (size_t k = 0; k < real.size() && k < static_cast<size_t>(t.species_count()); ++k) {
			const SpeciesId id{ static_cast<int32_t>(k) };
			const SpeciesDef &def = t.species(id);
			if (!(real[k] > 0.0) || def.wall || def.phase == Phase::Gas) {
				continue;
			}
			SubstanceView row;
			row.species = std::string(def.id);
			row.formula = chem::written(def.formula);
			row.phase = PHASE[static_cast<int>(def.phase)];
			row.mol = real[k] * MOL_PER_QUANTUM;
			row.g = row.mol * static_cast<double>(t.molar_mass_ug(id)) * 1e-6;
			row.ml = def.phase != Phase::Gas ? row.mol * molar_volume_at(t, def, kelvin_b) * 1e6 : 0.0;
			if (def.phase == Phase::Solid) {
				l.solid_ml += row.mol * def.molar_volume * 1e6;
			}
			l.contents.push_back(row);
		}
		out.push_back(std::move(l));
	}
	return out;
}

auto Lab::mixed(const std::string &into, const std::string &from, std::span<const double> shares) const -> std::vector<LayerView> {
	const Impl &m = *impl_;
	const int i = m.find(into), f = m.find(from);
	if (i < 0 || f < 0) {
		return {};
	}
	return m.mixed(m.items[static_cast<size_t>(i)], m.items[static_cast<size_t>(f)], shares);
}

// one cell as a layer (a column's; Stage 97: a tubing's slug)
auto Lab::Impl::cell_layer(CellId c) const -> LayerView {
	static const char PHASE[] = { 's', 'l', 'g', 'a' };
	LayerView l;
	const CellState &state = world().snapshot_cell(c);
	l.liquid_ml = liquid_m3(state, volume_kelvin(c)) * 1e6;
	if (l.liquid_ml > 0.0) { // (Stage 460)
		l.liquids_mixing_ml = chem::volume_of_mixing(table(), state, volume_kelvin(c), false) * 1e6;
		l.solutes_mixing_ml = chem::volume_of_mixing(table(), state, volume_kelvin(c), true) * 1e6 - l.liquids_mixing_ml;
	}
	l.solid_ml = solid_m3(state) * 1e6;
	l.celsius = kelvin(c) - 273.15;
	for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase == Phase::Gas) {
			continue;
		}
		SubstanceView row;
		row.species = std::string(def.id);
		row.formula = chem::written(def.formula);
		row.phase = PHASE[static_cast<int>(def.phase)];
		row.mol = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM;
		row.g = grams(c, id);
		row.ml = def.phase == Phase::Solid || def.phase == Phase::Liquid || def.phase == Phase::Aqueous ? row.mol * molar_volume_at(table(), def, volume_kelvin(c)) * 1e6 : 0.0;
		l.contents.push_back(row);
	}
	return l;
}

// (Stage 560, GAME_SPEC §6 Drops) the layer of its column that is drops: the one that holds the most of both its liquids, as
// the core's step has it
auto Lab::Impl::drops_into(const Item &x, ItemView &v) const -> void {
	const CellMeta &top = world().meta(x.cell);
	std::vector<CellId> cells{ x.cell };
	for (const CellId c : layers_of(x)) {
		if (layered_cell(c)) {
			cells.push_back(c);
		}
	}
	std::vector<double> ml(cells.size(), 0.0);
	std::optional<ItemView::Drops> found;
	size_t at = 0;
	chem::DropsIn of;
	for (size_t k = 0; k < cells.size(); ++k) {
		const CellState &state = world().snapshot_cell(cells[k]);
		ml[k] = chem::cell_liquid_volume(table(), state, volume_kelvin(cells[k]), true) * 1e6;
		chem::DropsIn in;
		if (!(ml[k] > 0.0) || !chem::drops_in(table(), state, volume_kelvin(cells[k]), top.field, in, (top.ideal & chem::ideal_bit(chem::Ideal::Soap)) == 0)) {
			continue;
		}
		if (!found || std::min(in.light_m3, in.dense_m3) > std::min(of.light_m3, of.dense_m3)) {
			of = std::move(in);
			at = k;
			found = ItemView::Drops{};
		}
	}
	if (!found) {
		return;
	}
	ItemView::Drops &d = *found;
	d.layer = static_cast<int>(at);
	d.light_ml = of.light_m3 * 1e6;
	d.dense_ml = of.dense_m3 * 1e6;
	d.rising = !top.drops_sink;
	d.drop_mm = top.drop * 1e3;
	d.share = top.drops;
	d.front_mm_s = chem::emulsion::front_m_s(of.pair, top.drop, top.drops, d.rising) * 1e3;
	chem::emulsion::Batch batch;
	batch.light_m3 = of.light_m3;
	batch.dense_m3 = of.dense_m3;
	batch.drop_m = top.drop;
	batch.share = top.drops;
	batch.rising = d.rising;
	d.packed_ml = top.grown > 0.0 ? chem::emulsion::packed_m3(batch) * 1e6 : 0.0; // (while it is stirred, mixed through)
	d.packed_mm = std::max(top.grown, top.drop) * 1e3;
	for (size_t k = 0; k < ml.size(); ++k) {
		(k < at ? d.over_ml : d.under_ml) += k == at ? 0.0 : ml[k];
	}
	const auto index_of = [&](const CellState &liquid, double m3) {
		double sum = 0.0;
		for (size_t s = liquid.amount.first(); s < liquid.amount.size(); s = liquid.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const SpeciesDef &def = table().species(id);
			if (def.phase == Phase::Liquid) {
				sum += static_cast<double>(liquid.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table(), def, volume_kelvin(cells[at])) * table().media().refractive_index(id)[589 - chem::optics::FIRST_NM];
			}
		}
		return m3 > 0.0 ? sum / m3 : 0.0;
	};
	d.light_n = index_of(of.light, of.light_m3);
	d.dense_n = index_of(of.dense, of.dense_m3);
	v.drops = found;
}

auto Lab::Impl::layers_into(const Item &x, ItemView &v) const -> void {
	const auto one = [&](CellId c) { return cell_layer(c); };
	const std::vector<std::vector<CellId>> chains = chains_of(x);
	v.split = chains.size() == 2 ? world().meta(chains[0].front()).share : 0.0;
	v.divider_mm = v.split > 0.0 ? world().meta(chains[0].front()).divider.thickness * 1e3 : 0.0;
	v.split_held = v.split > 0.0 && world().meta(chains[0].front()).held;
	if (v.split > 0.0) {
		// (Stage 112) the gradient across: its mean age over the side edges whose layers face each other, and what is
		// dissolved's diffusion, by its moles, at the vessel's temperature
		double age = 0.0, ages = 0.0, d = 0.0, mol = 0.0;
		for (const Edge &e : world().edges()) {
			const bool ours = e.open && e.side && std::find(chains[0].begin(), chains[0].end(), e.a) != chains[0].end();
			if (ours && e.age > 0.0) {
				age += e.age;
				ages += 1.0;
			}
		}
		const double t = kelvin(x);
		for (const std::vector<CellId> &chain : chains) {
			for (const CellId c : chain) {
				const CellState &state = world().snapshot_cell(c);
				for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
					const SpeciesId id{ static_cast<int32_t>(s) };
					if (state.amount[s] > 0 && table().species(id).phase == Phase::Aqueous) {
						const double n = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM;
						d += chem::diffusion(table(), id, t) * n;
						mol += n;
					}
				}
			}
		}
		if (ages > 0.0 && mol > 0.0) {
			age /= ages;
			d /= mol;
			const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
			const double r = g != nullptr ? g->radius_inside(g->floor + 0.25 * g->height) * 1e-2 : 0.03;
			const double dx = 3.14159265358979323846 * r * r / (2.0 * chem::split_chord(3.14159265358979323846 * r * r, v.split)); // (the middles' distance, as the core's)
			const double liquid = std::min(2.0 * std::sqrt(3.14159265358979323846 * d * age), dx); // (the profile's path, both sides', as the core's)
			const CellMeta::Divider &divider = world().meta(chains[0].front()).divider;
			const double slab = divider.thickness * divider.formation, total = liquid + slab;
			v.across_mm = 2.0 * std::sqrt(d * age) * 1e3;
			v.across_left = total > 0.0 ? 0.5 * liquid / total : 0.5;
			v.across_right = v.across_left;
		}
	}
	// (Stage 127) each side's cells beside its layers: which meet the liquid under them at a boundary
	std::vector<CellId> cells, cells_right;
	if (v.split > 0.0 || holds_condensed(x.cell)) {
		cells.push_back(x.cell);
	}
	if (v.split > 0.0 || holds_condensed(x.cell)) { // (Stage 838: its top its gas alone, no layer of the picture)
		v.layers.push_back(one(x.cell));
	}
	if (v.split > 0.0) {
		v.layers_right.push_back(v.layers.back()); // (its surface film, over both sides)
		cells_right.push_back(x.cell);
	}
	for (size_t k = 0; k < chains.size(); ++k) {
		for (const CellId c : chains[k]) {
			if (layered_cell(c)) {
				const bool right = v.split > 0.0 && k == 1;
				(right ? v.layers_right : v.layers).push_back(one(c));
				(right ? cells_right : cells).push_back(c);
			}
		}
	}
	// (Stage 955, GAME_SPEC §6) a front between two layers (Stage 909): the age its column's link holds (none: no link
	// between the two, the lower `a`, the upper `b`)
	const auto link_age = [&](CellId upper, CellId lower) {
		for (const Edge &e : world().edges()) {
			if (e.open && e.column && e.b.index == upper.index && e.a.index == lower.index) {
				return e.age;
			}
		}
		return 0.0;
	};
	const double t = kelvin(x);
	const auto mark = [&](std::vector<LayerView> &side, const std::vector<CellId> &its) {
		int over = -1; // the last layer that holds liquid
		for (size_t k = 0; k < side.size(); ++k) {
			if (!(side[k].liquid_ml > 0.0)) {
				continue;
			}
			if (over >= 0) {
				LayerView &upper = side[static_cast<size_t>(over)];
				upper.apart = chem::liquids_apart(table(), world().snapshot_cell(its[static_cast<size_t>(over)]), world().snapshot_cell(its[k]));
				// (Stage 955) where they mix, the front on their link: its half-width sqrt(D age), D what is dissolved in the
				// two's by its moles, as the gradient across's (Stage 112); a settled link none (the middles' law, a flat one)
				const double age = upper.apart ? 0.0 : link_age(its[static_cast<size_t>(over)], its[k]);
				if (age > 0.0 && age < chem::SETTLED) {
					double d = 0.0, mol = 0.0;
					for (const CellId c : { its[static_cast<size_t>(over)], its[k] }) {
						const CellState &state = world().snapshot_cell(c);
						for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
							const SpeciesId id{ static_cast<int32_t>(s) };
							if (state.amount[s] > 0 && table().species(id).phase == Phase::Aqueous) {
								const double n = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM;
								d += chem::diffusion(table(), id, t) * n;
								mol += n;
							}
						}
					}
					upper.front_mm = mol > 0.0 ? std::sqrt(d / mol * age) * 1e3 : 0.0;
				}
			}
			over = static_cast<int>(k);
		}
	};
	mark(v.layers, cells);
	mark(v.layers_right, cells_right);
}

// (Stage 1041, GAME_SPEC §6 "Cells and profiles"; Stage 546's fronts before it) a layer whose profile orders what it holds
// dissolved (its colour, its density, its index: a seen species' alone before), as the picture takes it: cut into slabs of even height, each with what its profile holds there (its mean over the slab
// by Gauss's four points); slabs alike to a hundredth of the layer's mean are one. Their whole amounts are the layer's; its
// solids lie in its lowest slab. A layer whose species stand within a hundredth of their mean from foot to top: as it is.
auto Lab::Impl::fronts_into(const Item &x, ItemView &v) const -> void {
	if (v.split > 0.0 || contents_only) { // (its slabs are its layers' alone: the contents they share out are the view's already)
		return;
	}
	Simulation &column = const_cast<Simulation &>(*sim); // (its shapes read: a memo, nothing of its state)
	constexpr size_t SLABS = 24;
	constexpr double ALIKE = 0.01;
	constexpr std::array<double, 4> X = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
	constexpr std::array<double, 4> W = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };
	std::vector<CellId> cells;
	if (holds_condensed(x.cell)) { // (Stage 838: its top its gas alone, a layer only as a command left it some)
		cells.push_back(x.cell);
	}
	for (const CellId c : layers_of(x)) {
		if (layered_cell(c)) {
			cells.push_back(c);
		}
	}
	// each layer's seen species whose profile orders it past ALIKE, foot to top
	struct Ordered {
		CellId cell;
		double h = 0.0;
		std::vector<int32_t> species;
	};
	std::vector<Ordered> ordered;
	bool any = false;
	for (const CellId c : cells) {
		Ordered o{ c, column.layer_thickness(c), {} };
		const CellState &state = world().snapshot_cell(c);
		for (size_t s = state.amount.first(); s < state.amount.size() && o.h > 0.0; s = state.amount.after(s)) {
			const SpeciesId id{ static_cast<int32_t>(s) };
			const chem::Phase phase = table().species(id).phase;
			if (state.amount[s] > 0 && (phase == chem::Phase::Aqueous || phase == chem::Phase::Liquid) &&
					std::fabs(column.profile(c, id, 0.0) - column.profile(c, id, o.h)) > ALIKE) {
				o.species.push_back(id.index);
			}
		}
		any = any || !o.species.empty();
		ordered.push_back(std::move(o));
	}
	if (!any) {
		return;
	}
	// each layer's liquid under it (m^3), from the floor: where its slabs stand in the vessel's own shape
	const glass::Vessel *g = x.glassware.empty() ? nullptr : glass::find(x.glassware, x.nominal_ml);
	std::vector<double> under(ordered.size(), 0.0), own(ordered.size(), 0.0);
	for (size_t k = ordered.size(); k-- > 0;) {
		own[k] = draw::solution_m3(table(), world().snapshot_cell(ordered[k].cell), kelvin(ordered[k].cell));
		under[k] = k + 1 < ordered.size() ? under[k + 1] + own[k + 1] : 0.0;
	}
	std::vector<LayerView> layers;
	for (size_t i = 0; i < ordered.size(); ++i) {
		const Ordered &o = ordered[i];
		const LayerView l = cell_layer(o.cell);
		if (o.species.empty()) {
			layers.push_back(l);
			continue;
		}
		// each slab's share of the layer's volume (from its top), by the vessel's section where it stands
		std::array<double, SLABS> slab_room{};
		slab_room.fill(1.0 / SLABS);
		if (g != nullptr && own[i] > 0.0) {
			const double base = g->level(under[i] * 1e6), span = g->level((under[i] + own[i]) * 1e6) - base, whole = g->volume_below(base + span) - g->volume_below(base);
			for (size_t k = 0; k < SLABS && span > 0.0 && whole > 0.0; ++k) {
				const double lo = base + span * static_cast<double>(SLABS - 1 - k) / SLABS, hi = base + span * static_cast<double>(SLABS - k) / SLABS;
				slab_room[k] = (g->volume_below(hi) - g->volume_below(lo)) / whole;
			}
		}
		struct Row {
			size_t row;
			std::array<double, SLABS> share; // of the layer's amount, in each slab, from its top
			std::array<double, SLABS> mean; // its profile's mean over each slab
		};
		std::vector<Row> held;
		// (each ordered species' profile at each slab's points, read together)
		std::vector<double> heights;
		for (size_t k = 0; k < SLABS; ++k) {
			const double lo = o.h * static_cast<double>(SLABS - 1 - k) / SLABS, hi = o.h * static_cast<double>(SLABS - k) / SLABS;
			for (size_t q = 0; q < X.size(); ++q) {
				heights.push_back(0.5 * (lo + hi) + 0.5 * (hi - lo) * X[q]);
			}
		}
		std::vector<std::vector<double>> read;
		column.profiles(o.cell, o.species, heights, read);
		for (size_t r = 0; r < l.contents.size(); ++r) {
			const int32_t id = table().find(l.contents[r].species).index;
			const auto at = std::find(o.species.begin(), o.species.end(), id);
			if (at == o.species.end()) {
				continue;
			}
			const std::vector<double> &of = read[static_cast<size_t>(at - o.species.begin())];
			Row row{ r, {}, {} };
			double sum = 0.0;
			for (size_t k = 0; k < SLABS; ++k) {
				double mean = 0.0;
				for (size_t q = 0; q < X.size(); ++q) {
					mean += 0.5 * W[q] * of[k * X.size() + q];
				}
				row.mean[k] = mean;
				row.share[k] = mean * slab_room[k];
				sum += row.share[k];
			}
			for (double &share : row.share) {
				share = sum > 0.0 ? share / sum : 1.0 / SLABS;
			}
			held.push_back(row);
		}
		for (size_t s = 0; s < SLABS;) {
			// this slab, and those under it alike
			size_t e = s + 1;
			while (e < SLABS && std::all_of(held.begin(), held.end(), [&](const Row &h) { return std::fabs(h.mean[e] - h.mean[s]) <= ALIKE; })) {
				++e;
			}
			const double part = std::accumulate(slab_room.begin() + static_cast<std::ptrdiff_t>(s), slab_room.begin() + static_cast<std::ptrdiff_t>(e), 0.0);
			const bool foot = e == SLABS;
			LayerView slab = l;
			slab.liquid_ml *= part;
			slab.solutes_mixing_ml *= part;
			slab.liquids_mixing_ml *= part;
			slab.solid_ml = foot ? l.solid_ml : 0.0;
			slab.off_ml = foot ? l.off_ml : 0.0;
			slab.apart = foot && l.apart;
			slab.front_mm = foot ? l.front_mm : 0.0; // (Stage 955: the front under the layer, under its lowest slab)
			for (size_t r = 0; r < slab.contents.size(); ++r) {
				SubstanceView &row = slab.contents[r];
				double of = row.phase == 's' ? (foot ? 1.0 : 0.0) : part;
				for (const Row &h : held) {
					of = h.row == r ? std::accumulate(h.share.begin() + static_cast<std::ptrdiff_t>(s), h.share.begin() + static_cast<std::ptrdiff_t>(e), 0.0) : of;
				}
				row.mol *= of;
				row.g *= of;
				row.ml *= of;
			}
			// (its solution the slab's share of the layer's: a profile's liquid fills the room its solutes leave at every
			// height, so its solvent's volume is what they leave)
			double solutes = 0.0;
			for (const SubstanceView &row : slab.contents) {
				solutes += row.phase == 'a' && !row.wall ? row.ml : 0.0;
			}
			slab.liquid_ml = l.liquid_ml > 0.0 ? std::max(part * l.solution_ml() - solutes - slab.solutes_mixing_ml, 1e-9 * l.liquid_ml) : 0.0;
			layers.push_back(std::move(slab));
			s = e;
		}
	}
	v.layers = std::move(layers);
}

auto Lab::Impl::layered_cell(CellId c) const -> bool {
	for (const int64_t a : world().snapshot_cell(c).amount) {
		if (a != 0) {
			return true;
		}
	}
	return false;
}

auto Lab::Impl::kelvin(const Item &x) const -> double {
	if (!layered(x)) {
		return kelvin(x.cell);
	}
	if (const CellMeta &top = world().meta(x.cell); top.sealed && top.rigid && !top.reservoir) {
		// (Stage 838) a sealed vessel's gas is a cell of its own, its energy counted at its own pressure: put through the
		// room's (the open whole) a jar pumped to a tenth of an atmosphere read 500 K hot. Its cells' temperatures,
		// weighed by their heat capacities, each at its own
		double held = 0.0, sum = 0.0;
		const auto add = [&](CellId c, const CellMeta *m) {
			const Thermal t = thermal_state(table(), world().snapshot_cell(c), m);
			if (t.defined && t.heat_capacity > 0.0) {
				held += t.heat_capacity;
				sum += t.heat_capacity * t.temperature;
			}
		};
		add(x.cell, &world().meta(x.cell));
		for (const CellId c : layers_of(x)) {
			add(c, &world().meta(c));
		}
		return held > 0.0 ? sum / held : kelvin(x.cell);
	}
	const Thermal t = thermal_state(table(), whole(x), &world().open_meta());
	return t.defined ? t.temperature : kelvin(x.cell);
}

auto Lab::Impl::fill(const Item &x) const -> Fill {
	if (!layered(x)) {
		return fill_of(table(), world().snapshot_cell(x.cell), kelvin(x.cell), &world().meta(x.cell));
	}
	Fill f = fill_of(table(), world().snapshot_cell(x.cell), kelvin(x.cell), &world().meta(x.cell));
	for (const CellId c : layers_of(x)) {
		const Fill l = fill_of(table(), world().snapshot_cell(c), kelvin(c), &world().open_meta());
		f.condensed += l.defined ? l.condensed : 0.0;
	}
	return f;
}

auto Lab::Impl::item(const json &c, const char *key, Kind kind, int &index, std::string &why) -> bool {
	if (!c.contains(key) || !c.at(key).is_string()) {
		why = refuse("command_needs", "the command needs \"{key}\"", { { "key", key } });
		return false;
	}
	const std::string id = c.at(key).get<std::string>();
	why.clear();
	index = find_or_take(id, why); // (a supply of that id: taken out, Stage 61)
	if (index < 0) {
		why = why.empty() ? refuse("no_bench", "there is no \"{id}\" on the bench", { { "id", id } }) : why;
		return false;
	}
	const Kind is = items[static_cast<size_t>(index)].kind;
	const bool ok = kind == Kind::Vessel ? is == Kind::Vessel || is == Kind::Bag : is == kind; // "vessel": anything a hand moves that holds matter
	if (!ok) {
		why = refuse("not_2", "\"{id}\" is not {value}", { { "id", id }, { "value", (kind == Kind::Burner ? "a burner" : kind == Kind::Bag ? "a balloon" : kind_def(kind) != nullptr && kind_def(kind)->a != nullptr ? kind_def(kind)->a : "a vessel") } });
		return false;
	}
	if (is == Kind::Vessel && items[static_cast<size_t>(index)].burst) {
		why = refuse("broken_glass_burst", "\"{id}\" is broken: its glass burst", { { "id", id } });
		return false;
	}
	// (Stage 468, GAME_SPEC §13 centrifuge) held in a centrifuge, it is out of a hand's reach: only loaded and unloaded
	if (items[static_cast<size_t>(index)].place == Place::Held && c.is_object()) {
		const std::string verb = c.value("do", std::string());
		if (verb != "load" && verb != "unload") {
			why = refuse("in_centrifuge_unload_first", "\"{id}\" is in a centrifuge: unload it first", { { "id", id } });
			return false;
		}
	}
	return true;
}

auto Lab::Impl::instrument(const json &c, const char *key, int &index, std::string &why) -> bool {
	// (Stage 184) of the kind whose entry takes the command (its key, none given: the kind's own name); (Stage 468) of
	// several kinds that take it (a rack's and a centrifuge's load), the one the command names
	const std::string command = c.at("do").get<std::string>();
	const KindDef *k = kind_taking(command);
	for (const KindDef &other : kind_defs()) {
		const bool takes = std::any_of(other.commands.begin(), other.commands.end(), [&](const char *n) { return command == n; });
		if (key == nullptr && takes && c.contains(other.name)) {
			k = &other;
			break;
		}
	}
	return item(c, key != nullptr ? key : k->name, k->kind, index, why);
}

auto Lab::Impl::move(const Item &from, const Item &to, const std::vector<SpeciesAmount> &amounts, std::string &why) -> bool {
	if (amounts.empty()) {
		why = refuse("nothing", "there is nothing of that in \"{id}\"", { { "id", from.id } });
		return false;
	}
	// does it fit?
	const CellMeta &meta = world().meta(to.cell);
	if (meta.rigid) {
		double adds = 0.0;
		for (const SpeciesAmount &a : amounts) {
			const SpeciesDef &def = table().species(a.species);
			if (def.phase == Phase::Liquid || def.phase == Phase::Solid) {
				adds += a.amount.mol() * molar_volume_at(table(), def, volume_kelvin(surface_of(to))); // at its temperature (Stage 67)
			}
		}
		const Fill there = fill(to); // (Stage 838: its layers' with its own)
		const double fits_m3 = meta.column_volume > 0.0 ? meta.column_volume : meta.volume; // (its whole: its top's is what its layers leave)
		if (!there.defined || there.condensed + adds > fits_m3) {
			why = refuse("does_not_fit_2", "that does not fit in \"{id}\"", { { "id", to.id } });
			return false;
		}
	}
	// (Stage 838) from the source's own cell, then the layer at its surface; into the layer at the vessel's surface,
	// where what it pours joins what is there at once (a solution made up to its mark reads its mark), or into its top
	// where any of it is gas
	bool any_gas = false;
	for (const SpeciesAmount &a : amounts) {
		any_gas = any_gas || table().species(a.species).phase == Phase::Gas;
	}
	const CellId into = any_gas ? to.cell : surface_of(to);
	std::vector<SpeciesAmount> left = amounts;
	for (const CellId source : top_cells(from)) {
		const CellState &held = world().snapshot_cell(source);
		std::vector<SpeciesAmount> takes;
		for (SpeciesAmount &a : left) {
			const int64_t q = std::min(a.amount.quanta, held.amount[static_cast<size_t>(a.species.index)]);
			if (q > 0) {
				takes.push_back(SpeciesAmount{ a.species, Amount{ q } });
				a.amount.quanta -= q;
			}
		}
		if (takes.empty()) {
			continue;
		}
		size_t kinds = 0; // (a cell left with nothing gives all its energy, T3)
		bool emptied = true;
		for (const SpeciesAmount &a : takes) {
			emptied = emptied && a.amount.quanta == held.amount[static_cast<size_t>(a.species.index)];
		}
		for (size_t s = held.amount.first(); s < held.amount.size(); s = held.amount.after(s)) {
			kinds += held.amount[s] != 0 ? 1 : 0;
		}
		emptied = emptied && kinds == takes.size();
		EdgeId edge;
		const std::span<const Edge> edges = world().edges();
		for (size_t i = 0; i < edges.size(); ++i) {
			const Edge &e = edges[i];
			const bool joins = (e.a == source && e.b == into) || (e.a == into && e.b == source);
			if (e.open && joins && e.phases == HANDLED && !e.drain) {
				edge = EdgeId{ static_cast<int32_t>(i) };
			}
		}
		if (edge.index < 0 && world().connect(source, into, HANDLED, &edge) != Refusal::None) {
			why = refuse("two_cannot_joined", "the two cannot be joined");
			return false;
		}
		const Refusal refused = world().transfer(edge, source, takes, emptied ? Energy{ held.energy } : enthalpy_carried(table(), takes, kelvin(source)));
		if (refused != Refusal::None) {
			why = refusal_text(refused);
			return false;
		}
	}
	mid_step = true;
	return true;
}

// (Stage 265, GAME_SPEC §11 The floor and its puddles) each puddle that holds anything, its shape and what it is made
// of; each merge the screen draws still, its two as they were (their shapes of what each held, of the liquid they are
// now; what each was made of, at the temperature they are now)
auto Lab::Impl::puddle_views(LabView &out) const -> void {
	const int64_t now = world().ticks();
	const auto view_of = [&](const Puddle &p) {
		LabView::PuddleView v;
		v.id = world().cell_name(p.cell);
		v.x_cm = p.x_cm;
		v.made = cell_layer(p.cell);
		puddle_shape(p.cell, liquid_m3(p.cell) * 1e6, v.radius_cm, v.thick_cm);
		return v;
	};
	std::vector<int> shown(puddles.size(), -1);
	for (size_t k = 0; k < puddles.size(); ++k) {
		const Puddle &p = puddles[k];
		if (p.used && liquid_m3(p.cell) > 0.0) {
			shown[k] = static_cast<int>(out.puddles.size());
			out.puddles.push_back(view_of(p));
		}
	}
	static const char PHASE[] = { 's', 'l', 'g', 'a' };
	for (const PuddleMerge &m : merges) {
		if (m.into < 0 || static_cast<size_t>(m.into) >= puddles.size() || shown[static_cast<size_t>(m.into)] < 0) {
			continue;
		}
		const LabView::PuddleView &now_is = out.puddles[static_cast<size_t>(shown[static_cast<size_t>(m.into)])];
		const CellId cell = puddles[static_cast<size_t>(m.into)].cell;
		const double t = kelvin(cell);
		LabView::MergeView v;
		v.into = shown[static_cast<size_t>(m.into)];
		v.since_s = static_cast<double>(now - m.at) / TICKS_PER_SECOND;
		const auto was = [&](double x_cm, double ml, const std::vector<Air::Aloft::Part> &of) {
			LabView::PuddleView p;
			p.id = now_is.id;
			p.x_cm = x_cm;
			puddle_shape(cell, ml, p.radius_cm, p.thick_cm);
			p.made.liquid_ml = ml;
			p.made.celsius = now_is.made.celsius;
			for (const Air::Aloft::Part &part : of) {
				const SpeciesId id = table().find(part.species);
				if (id.index < 0) {
					continue;
				}
				const SpeciesDef &def = table().species(id);
				SubstanceView row;
				row.species = part.species;
				row.formula = chem::written(def.formula);
				row.phase = PHASE[static_cast<int>(def.phase)];
				row.mol = part.mol;
				row.g = part.mol * static_cast<double>(table().molar_mass_ug(id)) * 1e-6;
				row.ml = part.mol * molar_volume_at(table(), def, t > 0.0 ? t : T0) * 1e6;
				p.made.contents.push_back(row);
			}
			return p;
		};
		v.kept = was(m.kept_cm, m.kept_ml, m.kept_made);
		v.gone = was(m.gone_cm, m.gone_ml, m.gone_made);
		out.merges.push_back(std::move(v));
	}
}

std::string check_H4(const ItemView &before, const ItemView &after) {
	if (after.block && !after.let_go && after.off_ml > 0.0) {
		return "H4: " + after.id + "'s block is held by its glass, yet " + std::to_string(after.off_ml) + " mL of it is off its floor";
	}
	if (after.let_go && !after.block) {
		return "H4: " + after.id + " has let go of its glass with no block";
	}
	if (after.let_go && !before.let_go && before.block && !(after.solid_ml < before.solid_ml)) {
		return "H4: " + after.id + "'s block let go of its glass with nothing of it melted (" + std::to_string(before.solid_ml) + " to " + std::to_string(after.solid_ml) + " mL)";
	}
	return "";
}

std::string check_WP2(const ItemView &v) {
	const glass::Vessel *g = glass::find(v.glassware, v.nominal_ml);
	for (const ItemView::Deposit &d : v.deposits) {
		if (d.knots.empty()) {
			continue;
		}
		if (g == nullptr || d.knots.size() != walls::KNOTS || d.ring < 1 || d.ring > 2) {
			return "WP2: " + v.id + "'s " + d.species + " lies at knots of a wall it has none of";
		}
		double sum = 0.0;
		for (size_t j = 0; j < d.knots.size(); ++j) {
			const double mid = 0.5 * (walls::knot_from(*g, j) + walls::knot_from(*g, j + 1));
			const size_t owner = mid < v.wall_split_cm ? 1 : 2;
			if (d.knots[j] < 0.0) {
				return "WP2: " + v.id + "'s " + d.species + " lies at knot " + std::to_string(j) + " less than nothing";
			}
			if (d.knots[j] > 0.0 && owner != d.ring) {
				return "WP2: " + v.id + "'s " + d.species + " of its " + (d.ring == 1 ? "wet" : "dry") + " wall lies at knot " + std::to_string(j) + ", its " + (owner == 1 ? "wet" : "dry") + " wall's";
			}
			sum += d.knots[j];
		}
		if (std::fabs(sum - d.mol) > 1e-9 * std::max(d.mol, 1e-300)) {
			return "WP2: " + v.id + "'s " + d.species + " at its knots adds to " + std::to_string(sum) + " mol, not its " + std::to_string(d.mol);
		}
	}
	return "";
}

} // namespace lab

