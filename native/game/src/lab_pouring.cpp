// amounts, pours, stirring, swirls, landings, surfaces, flames, thermometers (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "chem/math.hpp"

#include <cstdio>
#include <cstdlib>
#include <limits>
#include "lab/flocs.hpp"
#include "lab/reasons.hpp"

namespace lab {

auto Lab::Impl::liquid_m3(const CellState &state, double kelvin) const -> double {
	double volume = 0.0;
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall) {
			volume += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	return volume != 0.0 ? chem::cell_liquid_volume(table(), state, kelvin, false) : 0.0; // (Stage 108: each liquid by its own)
}

auto Lab::Impl::start_pour(int thing, int over, bool inverted, std::string &why) -> bool {
	Item &x = items[static_cast<size_t>(thing)];
	const Item &t = items[static_cast<size_t>(over)];
	if (thing == over) {
		why = refuse("vessel_not_poured_into_itself", "a vessel is not poured into itself");
		return false;
	}
	if (x.kind != Kind::Vessel || t.kind != Kind::Vessel || glass::find(x.glassware, x.nominal_ml) == nullptr) {
		why = refuse("vessel_made_glassware_pours_into_vessel", "a vessel made as glassware pours, into a vessel");
		return false;
	}
	// (from the bench, or straight from Storage, as a burner or a balloon is used: Stage 61)
	if (!on_bench(t, why)) {
		return false;
	}
	if (x.holds >= 0 || x.drains_to >= 0) {
		why = refuse("has_under_take_away_first", "\"{id}\" has \"{id2}\" on it or under it: take it away first", { { "id", x.id }, { "id2", items[static_cast<size_t>(x.holds >= 0 ? x.holds : x.drains_to)].id } });
		return false;
	}
	if (has_standing(thing) || x.stands_in >= 0) { // (Stage 71) a bath with a tube in it, or a tube in a bath
		why = refuse("refused_3", "\"{id}\" {id2}", { { "id", x.id }, { "id2", (x.stands_in >= 0 ? "stands in \"" + items[static_cast<size_t>(x.stands_in)].id + "\": take it out first" : "has a vessel standing in it: take that out first") } });
		return false;
	}
	for (const Item &b : items) {
		if (inverted && (b.kind == Kind::Burner || stands_under(b.kind)) && b.under == thing) { // a held pour lifts it a moment; upside down it would stand there
			why = refuse("stands_over_take_away_first", "\"{id}\" stands over \"{id2}\": take it away first", { { "id", x.id }, { "id2", b.id } });
			return false;
		}
	}
	if (t.pours_into == thing) {
		why = refuse("pouring_into", "\"{id}\" is pouring into \"{id2}\"", { { "id", t.id }, { "id2", x.id } });
		return false;
	}
	if (sealed(t) || (sealed(x) && !x.screwed)) { // nothing pours in or out of what is sealed (Stage 28)
		why = refuse("sealed_open_first", "\"{id}\" is sealed: open it first", { { "id", (sealed(t) ? t.id : x.id) } });
		return false;
	}
	if (!end_pour(static_cast<size_t>(thing), why) || !boundary(why)) {
		return false;
	}
	if (x.screwed) { // a capped bottle tipped over another: its cap off first (upside down, the cap is the orifice)
		world().connect(x.cell, gas_around(x), PHASES_GAS, &x.mouth);
		x.screwed = false;
	}
	EdgeId edge;
	if (world().connect_drain(x.cell, t.cell, &edge) != Refusal::None) {
		why = refuse("cannot_pour_into", "\"{id}\" cannot pour into \"{id2}\"", { { "id", x.id }, { "id2", t.id } });
		return false;
	}
	world().set_drain(edge, 0.0, false);
	x.pours_into = over;
	x.pour = edge;
	x.inverted = inverted;
	x.tilt = x.cap = 0.0;
	x.runs = false;
	// (Stage 174) nothing stands out over its lip (it is in it still); what has left it is aloft, and lands
	x.owed_m3 = x.drips_m3_s = x.streams_m3_s = 0.0;
	x.owed_began = -1;
	forget(x.id, "cap"); // the cap it has now is another control (Stage 28)
	return true;
}

auto Lab::Impl::end_pour(size_t u, std::string &why) -> bool {
	Item &x = items[u];
	if (x.pours_into < 0) {
		return true;
	}
	if (!boundary(why)) {
		return false;
	}
	world().disconnect(x.pour);
	x.pours_into = -1;
	x.landed = 0;
	x.pour = EdgeId{};
	x.inverted = false;
	x.tilt = x.cap = 0.0;
	x.runs = false;
	// (Stage 174) nothing stands out over its lip (it is in it still); what has left it is aloft, and lands
	x.owed_m3 = x.drips_m3_s = x.streams_m3_s = 0.0;
	x.owed_began = -1;
	forget(x.id, "cap");
	return true;
}

auto Lab::Impl::end_pours(int thing, std::string &why) -> bool {
	for (size_t u = 0; u < items.size(); ++u) {
		if (items[u].pours_into >= 0 && (static_cast<int>(u) == thing || items[u].pours_into == thing) && !end_pour(u, why)) {
			return false;
		}
	}
	return true;
}

auto Lab::Impl::solid_m3(const CellState &state) const -> double {
	double volume = 0.0;
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (state.amount[s] > 0 && def.phase == Phase::Solid && !def.wall) {
			volume += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	return volume;
}

auto Lab::Impl::liquid_g(const CellState &state) const -> double {
	double g = 0.0;
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] > 0 && !def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous)) {
			g += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table().molar_mass_ug(id)) * 1e-6;
		}
	}
	return g;
}

auto Lab::Impl::lying_in(const Item &x, double &mixture, double &sediment) const -> void {
	const Fill held = fill(x);
	const double condensed = held.defined ? held.condensed * 1e6 : 0.0, solid = solid_m3(x) * 1e6;
	sediment = (1.0 - x.suspended) * solid;
	mixture = liquid_m3(x) > 0.0 ? std::max(condensed - sediment, 0.0) : 0.0;
}

auto Lab::Impl::swirl_of(const Item &x) const -> contents::Swirl {
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	if (g == nullptr || !(x.swirl > 0.0)) {
		return contents::Swirl{};
	}
	double mixture = 0.0, sediment = 0.0;
	lying_in(x, mixture, sediment);
	return contents::swirl(*g, turn_of(x), mixture, sediment, liquid_g(x), x.swirl);
}

auto Lab::Impl::vortex(const Item &x) const -> double {
	if (!(x.swirl > 0.0)) {
		return 0.0;
	}
	if (!(x.share_energy > 0.0) || std::fabs(x.swirl - x.share_energy) > 1e-2 * x.share_energy || x.swirl_for != x.share_for || !(std::fabs(x.suspended - x.share_held_up) <= 1e-3)) {
		x.share = swirl_of(x).share;
		x.share_energy = x.swirl;
		x.share_for = x.swirl_for;
		x.share_held_up = x.suspended;
	}
	return x.share < 1.0 ? std::min(1.0, x.share * chem::portable::cbrt(x.swirl / x.share_energy)) : 1.0;
}

auto Lab::Impl::sinking_m3(const Item &x) const -> double {
	const double liquid = liquid_m3(x);
	if (!(liquid > 0.0)) {
		return 0.0;
	}
	const double density = liquid_g(x) * 1e-3 / liquid; // kg/m^3
	const CellState state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	double m3 = 0.0;
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume > density) {
			m3 += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
		}
	}
	return m3;
}

auto Lab::Impl::holds_solid_in_liquid(const Item &x) const -> bool {
	bool solid = false, liquid = false;
	const auto look = [&](CellId c) {
		const CellState &state = world().snapshot_cell(c);
		for (size_t s = 0; s < state.amount.size() && !(solid && liquid); ++s) {
			if (state.amount[s] <= 0) {
				continue;
			}
			const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
			solid = solid || (!def.wall && def.phase == Phase::Solid);
			liquid = liquid || (!def.wall && (def.phase == Phase::Liquid || def.phase == Phase::Aqueous));
		}
	};
	look(x.cell);
	if (!(solid && liquid)) {
		for (const CellId c : layers_of(x)) {
			look(c);
		}
	}
	return solid && liquid;
}

auto Lab::Impl::whole_of(const Item &x) const -> Whole {
	Whole out;
	out.state = layered(x) ? whole(x) : world().snapshot_cell(x.cell);
	out.kelvin = kelvin(x);
	out.liquid_m3 = liquid_m3(out.state, out.kelvin);
	out.density = out.liquid_m3 > 0.0 ? liquid_g(out.state) * 1e-3 / out.liquid_m3 : 0.0;
	return out;
}

auto Lab::Impl::suspension(const Item &x, double gives_w, double cloud) const -> flocs::Suspension {
	return suspension(x, gives_w, cloud, whole_of(x));
}

auto Lab::Impl::suspension(const Item &x, double gives_w, double cloud, const Whole &all) const -> flocs::Suspension {
	flocs::Suspension sus;
	if (!(all.liquid_m3 > 0.0) || !(x.grain_m > 0.0)) {
		return sus;
	}
	sus.grain_m = x.grain_m;
	sus.grain_excess_kg_m3 = x.grain_excess;
	sus.liquid_kg_m3 = all.density;
	sus.kelvin = all.kelvin;
	sus.viscosity = chem::cell_liquid_viscosity(table(), all.state, sus.kelvin);
	// (the column profile: at its cloud's concentration, its cohesive grains a cubic metre of the cloud's liquid)
	sus.grains_m3 = x.fine_share * cloud / (3.14159265358979323846 / 6.0 * x.grain_m * x.grain_m * x.grain_m);
	sus.shear_s = gives_w > 0.0 && sus.viscosity > 0.0 ? std::sqrt(gives_w / (sus.viscosity * all.liquid_m3)) : 0.0;
	return sus;
}

auto Lab::Impl::solids_are(const Item &x) const -> void {
	solids_are(x, whole_of(x));
}

auto Lab::Impl::solids_are(const Item &x, const Whole &all) const -> void {
	// what its sinking solids are (Stage 316): its cohesive grains, which floc, by their volume's share that sticks; the
	// rest, which fall as grains, at their speed (Ferguson and Church's). Read from its whole each step (not saved: what it
	// holds is)
	x.grain_m = x.grain_excess = x.fine_share = x.coarse_fall = 0.0;
	if (!(all.liquid_m3 > 0.0)) {
		return;
	}
	const CellState &state = all.state;
	const double density = all.density; // kg/m^3
	const double viscosity = chem::cell_liquid_viscosity(table(), state, all.kelvin);
	double weight = 0.0, fine = 0.0; // m^3
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		const SpeciesDef &def = table().species(id);
		if (state.amount[s] <= 0 || def.wall || def.phase != Phase::Solid || !(def.molar_volume > 0.0)) {
			continue;
		}
		const double heavier = static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume - density; // kg/m^3
		if (!(heavier > 0.0)) {
			continue; // (what floats is no part of what settles)
		}
		const double volume = static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume; // m^3
		const double grain = particle_diameter(table(), state, id); // m
		const double sticks = flocs::sticks(grain), falls = flocs::fall_m_s(heavier, grain, density, viscosity); // m/s
		x.coarse_fall += volume * (1.0 - sticks) * falls;
		x.grain_m += volume * sticks * grain;
		x.grain_excess += volume * sticks * heavier;
		fine += volume * sticks;
		weight += volume;
	}
	x.grain_m = fine > 0.0 ? x.grain_m / fine : 0.0;
	x.grain_excess = fine > 0.0 ? x.grain_excess / fine : 0.0;
	x.fine_share = weight > 0.0 ? fine / weight : 0.0;
	x.coarse_fall = weight > 0.0 ? x.coarse_fall / weight : 0.0;
}

auto Lab::Impl::cloud_of(const Item &x, const std::array<double, chem::SETTLING_POINTS> *law) const -> Cloud {
	// (Stage 316, GAME_SPEC §6 A settling suspension) what its column's layers hold of its sinking solids, from the floor
	// up: what lies (the layers from the floor up whose solids fill their share of the bed or more: where its flocs fill
	// the liquid, a heap's half packing where none floc; and, in its lowest liquid, solids its law lets fall through it
	// within a second, or all of them where it has no law), and what is held up over it, to the top of its highest
	// layer that holds a hundredth of the cloud's fullest share
	Cloud out;
	struct Layer {
		double liquid = 0.0, solid = 0.0;
		CellId cell;
	};
	std::vector<Layer> layers; // from the floor up
	{
		std::vector<CellId> cells{ x.cell };
		for (const CellId c : layers_of(x)) {
			if (layered_cell(c)) {
				cells.push_back(c);
			}
		}
		for (auto c = cells.rbegin(); c != cells.rend(); ++c) {
			const CellState &state = world().snapshot_cell(*c);
			const double liquid = liquid_m3(state, volume_kelvin(*c));
			if (!(liquid > 0.0)) {
				continue;
			}
			const double density = liquid_g(state) * 1e-3 / liquid; // kg/m^3
			double solid = 0.0;
			for (size_t s = 0; s < state.amount.size(); ++s) {
				const SpeciesId id{ static_cast<int32_t>(s) };
				const SpeciesDef &def = table().species(id);
				if (state.amount[s] > 0 && !def.wall && def.phase == Phase::Solid && def.molar_volume > 0.0 && static_cast<double>(table().molar_mass_ug(id)) * 1e-9 / def.molar_volume > density) {
					solid += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * def.molar_volume;
				}
			}
			layers.push_back(Layer{ liquid, solid, *c });
		}
	}
	double solids = 0.0, volume = 0.0;
	for (const Layer &l : layers) {
		solids += l.solid;
		volume += l.liquid + l.solid;
	}
	if (!(solids > 0.0) || !(volume > 0.0)) {
		return out;
	}
	const flocs::Constants &k = flocs::constants();
	const double bed = x.grain_m > 0.0 && x.floc_m > x.grain_m && x.fine_share > 0.5 ? std::min(chem::portable::pow(x.floc_m / x.grain_m, k.fractal - 3.0), 0.5 * k.packing) : 0.5 * k.packing;
	const double area = world().meta(x.cell).column_area;
	size_t lying = 0; // the layers from the floor up that are its bed
	double lies = 0.0, bulk = 0.0;
	// (K3) a stirred liquid of one layer holds up what its stirrer's work lifts, mixed through it, of grains that fall
	// through a quarter of it within a second: the rest lie under it (slower grains its column parts for, as its kernel
	// has them: mixed through it until it does)
	const double stirring = world().meta(x.cell).stirring;
	const bool stirred_one = layers.size() == 1 && stirring > 0.0 && law != nullptr;
	if (stirred_one) {
		const double phi = layers[0].solid / (layers[0].liquid + layers[0].solid);
		const bool parts_for = area > 0.0 && chem::settling_speed(*law, phi) * chem::SETTLING_HELD_S < volume / chem::SETTLING_STIRRED_RESOLVED / area;
		const double lifting = parts_for ? 0.0 : chem::lifting_w(table(), world().snapshot_cell(layers[0].cell), volume_kelvin(layers[0].cell), *law);
		const double lifted = lifting > chem::MIXING_EFFICIENCY * stirring ? chem::MIXING_EFFICIENCY * stirring / lifting : 1.0;
		lies = layers[0].solid * (1.0 - lifted);
		bulk = lies / k.packing;
		lying = lies > 0.0 ? 1 : 0;
	}
	// what lies: what is under the height at which its column's share, from the floor up, first falls under the bed's
	// share, each layer's share read at its middle and between them linearly (Kynch's: the bed is where its flocs fill
	// their network; within a layer, its own solids by the part of it under that height): so the bed grows as its column
	// fills and as its flocs grow (their bed's share falls), and holds as its layers part and merge
	std::vector<double> rests(layers.size(), 0.0);
	if (stirred_one) {
		rests[0] = lies;
	} else if (layers.size() < 2) {
		// (one layer: grains its column does not part for lie where they fall through its finest within a second, or
		// all of them where it has no law)
		const Layer &l = layers[0];
		const double whole = l.liquid + l.solid, phi = l.solid / whole;
		const bool falls = law == nullptr || !(area > 0.0) || chem::settling_speed(*law, phi) * chem::SETTLING_HELD_S >= std::min(whole, volume / chem::SETTLING_RESOLVED) / area;
		if (l.solid > 0.0 && (phi >= bed || falls)) {
			lying = 1;
			lies = rests[0] = l.solid;
			bulk = phi >= bed ? whole : l.solid / k.packing;
		}
	} else {
		const auto share_of = [&](size_t i) { return layers[i].solid / (layers[i].liquid + layers[i].solid); };
		const auto middle_of = [&](size_t i) {
			double below = 0.0;
			for (size_t j = 0; j < i; ++j) {
				below += layers[j].liquid + layers[j].solid;
			}
			return below + 0.5 * (layers[i].liquid + layers[i].solid);
		};
		// (under its lowest layer's middle and over its highest's, the line through the two nearest: at its floor and its
		// top, the share they lean to)
		const size_t n = layers.size();
		const double floor_share = share_of(0) + (share_of(0) - share_of(1)) * middle_of(0) / (middle_of(1) - middle_of(0));
		double height = -1.0;
		if (share_of(0) < bed) {
			height = floor_share > bed ? middle_of(0) * (floor_share - bed) / (floor_share - share_of(0)) : 0.0;
		} else {
			for (size_t i = 1; i < n && height < 0.0; ++i) {
				if (share_of(i) < bed) {
					height = middle_of(i - 1) + (middle_of(i) - middle_of(i - 1)) * (share_of(i - 1) - bed) / (share_of(i - 1) - share_of(i));
				}
			}
			if (height < 0.0) {
				const double slope = (share_of(n - 1) - share_of(n - 2)) / (middle_of(n - 1) - middle_of(n - 2));
				height = slope < 0.0 ? std::min(middle_of(n - 1) + (bed - share_of(n - 1)) / slope, volume) : volume;
			}
		}
		if (height > 0.0) {
			double below = 0.0;
			for (size_t i = 0; i < layers.size(); ++i) {
				const double whole = layers[i].liquid + layers[i].solid;
				const double part = std::clamp((height - below) / whole, 0.0, 1.0);
				rests[i] = layers[i].solid * part;
				lies += rests[i];
				lying += part >= 1.0 ? 1 : 0;
				// (its bulk: what of it lies, at its own share where that is the bed's or over, else at the bed's; a
				// clear layer the line reaches into, none)
				bulk += rests[i] > 0.0 ? rests[i] / std::max(layers[i].solid / whole, bed) : 0.0;
				below += whole;
			}
		}
	}
	// (under a millionth of them: the last of a haze, nothing to see)
	const double held = solids - lies > 1e-6 * solids ? solids - lies : 0.0;
	out.held = held / solids;
	out.bed_share = lies > 0.0 && bulk > 0.0 ? std::clamp(lies / bulk, 1e-6, k.packing) : k.packing;
	if (!(held > 0.0)) {
		return out;
	}
	double under = 0.0, cloud_liquid = 0.0;
	for (size_t i = 0; i < layers.size(); ++i) {
		under += layers[i].liquid + layers[i].solid;
		const double whole = layers[i].liquid + layers[i].solid;
		out.by_height.emplace_back(under / volume, stirred_one || i >= lying ? (layers[i].solid - (stirred_one ? 0.0 : rests[i])) / whole / (held / volume) : 0.0);
		// (a layer the bed rests in part of: the liquid over it, the bed's own its pores')
		cloud_liquid += stirred_one ? layers[i].liquid : i >= lying ? std::max(layers[i].liquid - (rests[i] > 0.0 ? rests[i] / bed - rests[i] : 0.0), 0.0) : 0.0;
	}
	if (layers.size() < 2) {
		out.by_height.clear(); // (one layer: mixed through)
	}
	out.cloud = cloud_liquid > 0.0 ? held / cloud_liquid : 0.0;
	return out;
}

auto Lab::Impl::held_by_height(const Cloud &cloud, int samples) -> std::vector<float> {
	std::vector<float> out;
	if (cloud.by_height.empty() || samples < 1) {
		return out;
	}
	out.resize(static_cast<size_t>(samples));
	size_t layer = 0;
	double below = 0.0;
	for (int k = 0; k < samples; ++k) {
		const double from = static_cast<double>(k) / samples, to = static_cast<double>(k + 1) / samples;
		double sum = 0.0;
		while (layer < cloud.by_height.size()) {
			const double top = std::min(cloud.by_height[layer].first, 1.0), lo = std::max(below, from), hi = std::min(top, to);
			sum += hi > lo ? (hi - lo) * cloud.by_height[layer].second : 0.0;
			if (top > to) {
				break;
			}
			below = top;
			++layer;
		}
		out[static_cast<size_t>(k)] = static_cast<float>(sum * samples);
	}
	return out;
}

auto Lab::Impl::law_of(const Item &x, const flocs::Suspension &sus) const -> std::array<double, chem::SETTLING_POINTS> {
	// how fast its solids settle at each share of a layer: its flocs' (lab/flocs.hpp at their size: hindered, or as their
	// network drains), its coarse grains' at their own fall, hindered (to a thousandth in its logarithm: a law that
	// changes by less keeps the column's revision)
	const double n = flocs::constants().hindered;
	std::array<double, chem::SETTLING_POINTS> law{};
	for (size_t i = 0; i < chem::SETTLING_POINTS; ++i) {
		const double phi = chem::settling_share(i);
		double v = (1.0 - x.fine_share) * x.coarse_fall * chem::portable::pow(1.0 - phi, n);
		if (x.fine_share > 0.0 && x.grain_m > 0.0) {
			flocs::Suspension at = sus;
			at.grains_m3 = x.fine_share * phi / (1.0 - phi) / (3.14159265358979323846 / 6.0 * x.grain_m * x.grain_m * x.grain_m);
			v += x.fine_share * flocs::settling_m_s(x.floc_m, at);
		}
		law[i] = v > 0.0 ? chem::portable::exp(std::round(chem::portable::log(v) * 1e3) * 1e-3) : 0.0;
	}
	return law;
}

auto Lab::Impl::set_settling_law(Item &x, double gives) -> void {
	// (Stage 316, GAME_SPEC §6 A settling suspension) its column's law, as it sets its stirring, from its flocs as they
	// are (what it holds up read by it), then its flocs grown over the step at its cloud's concentration and the liquid's
	// shear, and its law again. None where it holds no sinking solid in a liquid or its solids are a few crystals (each
	// whole: they lie), and none with M7 off (they lie at once)
	// but while its stirrer turns: what the turning holds up is the grains' balance with it, not settling's lag
	const bool had = world().meta(x.cell).settles;
	const Whole all = whole_of(x);
	solids_are(x, all);
	if (!(all.liquid_m3 > 0.0) || !(x.fine_share > 0.0 || x.coarse_fall > 0.0) || !chem::many_grains(table(), all.state)) {
		x.floc_m = all.liquid_m3 > 0.0 ? 0.0 : x.floc_m; // (no sinking solid; dried, its grains are as they were)
		x.suspended = 0.0;
		if (had) {
			world().set_settling(x.cell, {});
		}
		return;
	}
	// (and none while an open outlet under it drains it: what it holds runs out through its paper or tap, its solids
	// on them, as before; a funnel's paper hides its column)
	const bool on = (knob_on(x, knobs::Knob::Settling) || x.stirred) && !(x.drains_to >= 0 && x.cap > 0.0);
	const std::array<double, chem::SETTLING_POINTS> now = law_of(x, suspension(x, gives, 0.0, all));
	const Cloud cloud = cloud_of(x, on ? &now : nullptr);
	x.suspended = cloud.held;
	const flocs::Suspension sus = suspension(x, gives, cloud.cloud, all);
	x.floc_m = x.grain_m > 0.0 ? flocs::grown_m(x.floc_m, sim->step_seconds(), sus) : 0.0;
	if (!on) {
		if (had) {
			world().set_settling(x.cell, {});
		}
		return;
	}
	world().set_settling(x.cell, law_of(x, sus));
}

auto Lab::Impl::parts_for(const Item &x) const -> bool {
	const Whole all = whole_of(x);
	if (!(all.liquid_m3 > 0.0) || !chem::many_grains(table(), all.state)) {
		return false;
	}
	solids_are(x, all);
	const double area = world().meta(x.cell).column_area, solid = sinking_m3(x);
	if (!(x.fine_share > 0.0 || x.coarse_fall > 0.0) || !(area > 0.0) || !(solid > 0.0)) {
		return false;
	}
	const std::array<double, chem::SETTLING_POINTS> law = law_of(x, suspension(x, 0.0, 0.0, all));
	const double depth = (all.liquid_m3 + solid) / area;
	return chem::settling_speed(law, solid / (all.liquid_m3 + solid)) * chem::SETTLING_HELD_S < depth / chem::SETTLING_RESOLVED;
}

// (Stage 316) what each stream that landed in a vessel's liquid in the step brought it: half its mass times the speed it
// landed at squared, which it gives up as its swirl does
auto Lab::Impl::follow_jets() -> void {
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.cell.index < 0) {
			continue;
		}
		const double kg = sim->landed_kg(x.cell), speed = world().meta(x.cell).landing;
		if (kg > 0.0 && speed > 0.0) {
			x.jet_j += 0.5 * kg * speed * speed;
		}
	}
}

auto Lab::Impl::set_stirring() -> void {
	const double keeps = chem::portable::exp(-sim->step_seconds() / SWIRL_SECONDS); // (Stage 115: over the step's own length)
	for (Item &x : items) {
		if (x.kind != Kind::Vessel) {
			continue;
		}
		const bool working = x.stirs.index >= 0 && world().edges()[static_cast<size_t>(x.stirs.index)].power != 0.0;
		double gives = 0.0; // W: what the turning dissipates (and a stream landing in it)
		if (x.stirred || working || x.swirl > 0.0) {
			const bool turning = x.stirred && liquid_m3(x) > 0.0;
			if (x.stirs.index >= 0 && turning != working) {
				world().set_power(x.stirs, turning ? STIR_WATTS : 0.0);
			}
			const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
			const Fill held = fill(x);
			const double condensed = held.defined ? held.condensed * 1e6 : 0.0;
			const double solid = solid_m3(x) * 1e6, liquid = liquid_m3(x) * 1e6;
			if (!(liquid > 0.0)) {
				x.swirl = 0.0;
				world().set_stirring(x.cell, 0.0);
			} else if (turning || x.swirl > 0.0) {
				// what the liquid can hold: worked out when it holds something else (within a part in a thousand), and when
				// it is tilted (a signature of the three: each part in two hundred of its volume, each fiftieth of its solids,
				// each thousandth of a radian is another)
				const double holds = 1.0 + std::floor(200.0 * chem::portable::log(std::max(condensed, 1e-9))) + 1e4 * std::floor(50.0 * chem::portable::log(std::max(solid, 1e-9))) + 1e9 * std::floor(1000.0 * turn_of(x));
				if (holds != x.swirl_for) {
					x.swirl_for = holds;
					const double mass = liquid_g(x);
					if (g != nullptr) {
						x.swirl_most = contents::swirl(*g, turn_of(x), std::max(condensed - solid, 0.0), 0.0, mass, 0.0).most;
					} else {
						const double depth = chem::portable::cbrt(condensed); // a vessel made to no shape: as deep as it is wide
						x.swirl_most = mass * 1e-3 * GRAVITY * depth * 1e-2 / 3.0;
					}
				}
				// (Stage 213) the swirl goes toward what the turning holds it at exponentially over the step: what the step
				// dissipates is its mean over the step, not its end's (a cup's ice melted by a stirrer spinning up took the
				// end's pace for the whole of a long step, and led short steps' by a quarter)
				const double toward = turning ? STIR_WATTS * SWIRL_SECONDS : 0.0, span = sim->step_seconds() / SWIRL_SECONDS;
				const double mean = std::min(toward + (x.swirl - toward) * (span > 0.0 ? (1.0 - keeps) / span : 1.0), x.swirl_most);
				x.swirl = std::min(x.swirl * keeps + toward * (1.0 - keeps), x.swirl_most);
				if (x.swirl < 1e-9) {
					x.swirl = 0.0;
				}
				// what the turning dissipates, which mixes a layered column as far as it pays (§6, Stage 49), its
				// suspension's solids too (Stage 316: what lifts them)
				world().set_stirring(x.cell, x.swirl > 0.0 ? mean / SWIRL_SECONDS : 0.0);
				gives = x.swirl / SWIRL_SECONDS;
			}
		}
		// (Stage 316) and what a stream that landed in it left turning, given up as the swirl is (its flocs' shear)
		if (x.jet_j > 0.0) {
			gives += x.jet_j * (1.0 - keeps) / sim->step_seconds();
			x.jet_j = x.jet_j * keeps > 1e-12 ? x.jet_j * keeps : 0.0;
		}
		// (most vessels, most steps: no solid in a liquid, nothing to do)
		if (x.cell.index >= 0 && (x.suspended > 0.0 || world().meta(x.cell).settles || x.floc_m > 0.0 || holds_solid_in_liquid(x))) {
			set_settling_law(x, gives);
		}
	}
}

auto Lab::Impl::lip_hold_cm(const Item &x) const -> double {
	const bool whole_column = x.kind == Kind::Vessel && layered(x);
	const CellState column = whole_column ? whole(x) : CellState{};
	return surface::puddle(surface::of(table(), whole_column ? column : world().snapshot_cell(x.cell), whole_column ? kelvin(x) : kelvin(x.cell)));
}

auto Lab::Impl::aired(Item &x, const Outflow &o, CellId from, int under) -> bool {
	return aired(x, x.id, x.cell, o, from, under >= 0 ? items[static_cast<size_t>(under)].cell : CellId{}, under, -1.0);
}

auto Lab::Impl::aired(Air &x, const std::string &name, CellId liquid, const Outflow &o, CellId from, CellId into, int under, double drop_cm) -> bool {
	const double dt = sim->step_seconds();
	const int64_t now = world().ticks(), step = sim->step_ticks();
	const bool lip = o.rim_cm < 0.0; // a pouring lip: no tip of its own, its liquid's own length the neck a drop leaves by
	x.aired = now;
	x.drips_m3_s = x.streams_m3_s = 0.0;
	// how long a fall from it to what is under it takes, for what leaves so: along its stream's own path (lab/stream.hpp)
	// to the liquid there, as a pour's landing has it (set_landings)
	const auto falls = [&](double all_ml_s, double from_cm_s) -> int64_t {
		double under_cm = drop_cm >= 0.0 ? drop_cm : 100.0 * LIP_GAP; // (Stage 264: a coat's foot's own fall)
		if (under >= 0 && drop_cm < 0.0) {
			const Item &t = items[static_cast<size_t>(under)];
			if (const glass::Vessel *g = glass::find(t.glassware, t.nominal_ml); g != nullptr) {
				const Fill held = fill(t);
				const double level = held.defined ? std::max(shape_of(g).level(held.condensed * 1e6), g->floor) : g->floor;
				under_cm += std::max(g->height - level, 0.0);
			}
		}
		const stream::Exit exit = lip && o.lip != nullptr ? stream::lip(*o.lip, 1, o.turn, o.head_cm, all_ml_s) : stream::tip(o.bore_cm, all_ml_s);
		return std::max<int64_t>(std::llround(stream::seconds_to(exit, stream::along_to(exit, under_cm), from_cm_s) * TICKS_PER_SECOND), 0);
	};
	const bool was_open = !x.aloft.empty() && x.aloft.back().open;
	for (Item::Aloft &a : x.aloft) {
		a.open = false; // (what leaves this step is open again, below)
	}
	// (Stage 208) what `m3` of liquid leaving takes with it: of each liquid or dissolved species of the cell it leaves
	// from, the share of that cell's liquid it is (at its temperature, as the drain reckons it), added to what `a` is
	// made of; (Stage 345) more than that cell holds, the rest of it from the layer under it, which comes up as it
	// empties within the step, and so on down its column
	const auto made_of = [&](Item::Aloft &a, double m3) {
		CellId cell_id = from;
		for (int depth = 0; m3 > 0.0 && cell_id.index >= 0 && depth < 64; ++depth) {
			const CellState &cell = world().snapshot_cell(cell_id);
			const double t = kelvin(cell_id);
			double runs = 0.0;
			for (size_t s = 0; s < cell.amount.size(); ++s) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (cell.amount[s] > 0 && def.phase == Phase::Liquid && !def.wall) {
					runs += static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * molar_volume_at(table(), def, t > 0.0 ? t : T0);
				}
			}
			runs += runs > 0.0 ? chem::volume_of_mixing(table(), cell, t > 0.0 ? t : T0, false) : 0.0; // (Stage 427)
			const double share = runs > 0.0 ? std::min(m3 / runs, 1.0) : 0.0;
			for (size_t s = 0; s < cell.amount.size() && share > 0.0; ++s) {
				const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
				if (cell.amount[s] <= 0 || def.wall || (def.phase != Phase::Liquid && def.phase != Phase::Aqueous)) {
					continue;
				}
				const double mol = static_cast<double>(cell.amount[s]) * MOL_PER_QUANTUM * share;
				auto part = std::find_if(a.made.begin(), a.made.end(), [&](const Item::Aloft::Part &p) { return p.species == def.id; });
				if (part == a.made.end()) {
					a.made.push_back(Item::Aloft::Part{ std::string(def.id), mol });
				} else {
					part->mol += mol;
				}
			}
			m3 -= runs;
			cell_id = column_under(cell_id);
		}
	};
	// what leaves as a stream this step: on the length that is leaving still, if it is short yet; else a new one,
	// begun where that ended
	// (a length is of one way of leaving: how it left is as its first bit did, and it is no longer than ALOFT_SLICE,
	// nor goes on once its rate or its lip's head is a tenth off what it began with; each bit of it is then where its
	// own fall has brought it, whatever leaves after it)
	const auto stream_leaves = [&](double m3, double all_m3, bool solid) {
		const double rate = all_m3 / dt;
		Item::Aloft *last = was_open && !x.aloft.empty() && !x.aloft.back().drop && x.aloft.back().solid == solid && x.aloft.back().ended == now &&
											now - x.aloft.back().began < ALOFT_SLICE && std::fabs(rate - x.aloft.back().cm_s) <= 0.1 * x.aloft.back().cm_s &&
											std::fabs(o.head_cm - x.aloft.back().head_cm) <= 0.1 * std::max(x.aloft.back().head_cm, 0.05) && std::fabs(o.turn - x.aloft.back().turn) <= 0.01
									? &x.aloft.back()
									: nullptr;
		if (last == nullptr) {
			if (x.aloft.size() >= static_cast<size_t>(ALOFT_MOST)) {
				// (more lengths than are kept: the two that left first with no time between are one from here on)
				for (size_t i = 0; i + 1 < x.aloft.size(); ++i) {
					Item::Aloft &a = x.aloft[i], &b = x.aloft[i + 1];
					if (!a.drop && !b.drop && a.solid == b.solid && a.ended == b.began) {
						a.m3 += b.m3;
						a.all_m3 += b.all_m3;
						a.ended = b.ended;
						for (const Item::Aloft::Part &p : b.made) {
							auto part = std::find_if(a.made.begin(), a.made.end(), [&](const Item::Aloft::Part &q) { return q.species == p.species; });
							if (part == a.made.end()) {
								a.made.push_back(p);
							} else {
								part->mol += p.mol;
							}
						}
						x.aloft.erase(x.aloft.begin() + static_cast<std::ptrdiff_t>(i) + 1);
						break;
					}
				}
			}
			x.aloft.push_back(Item::Aloft{});
			last = &x.aloft.back();
			last->began = now;
			last->solid = solid;
			last->falls = falls(rate * 1e6, -1.0);
			last->head_cm = o.head_cm;
			last->turn = o.turn;
			last->cm_s = rate; // (a stream's length: the rate it began at, m^3/s with what it carries; a drop's: its speed)
		}
		last->m3 += m3;
		last->all_m3 += all_m3;
		last->ended = now + step;
		last->open = true;
		if (!solid) {
			made_of(*last, m3);
		}
	};
	double exits = 0.0; // what leaves its vessel this step, m^3/s of the liquid itself
	// (Stage 264) at a lip, a drop RIM_DROP_S on its way leaves whatever it is: so long at most between drops; (Stage 265)
	// at a coat's foot as well, more coming or not (a foot held up over the floor lets the last of its coat go)
	const bool timed = lip || o.edge;
	const bool overdue = timed && x.owed_m3 > 0.0 && x.owed_began >= 0 && now - x.owed_began >= static_cast<int64_t>(RIM_DROP_S * TICKS_PER_SECOND);
	// a drop leaves, whole (a long step's several together), or, on its way so long, what it is; at the speed its liquid
	// was passed to it
	const auto drop_leaves = [&](double drop) {
		const double left = x.owed_m3 >= drop ? std::floor(x.owed_m3 / drop) * drop : x.owed_m3;
		x.owed_m3 -= left;
		x.owed_began = timed && x.owed_m3 > 0.0 ? now : -1;
		exits = left / dt;
		Item::Aloft a;
		a.m3 = left;
		a.all_m3 = left / x.drop_share;
		a.began = a.ended = now;
		a.drop = true;
		a.head_cm = o.head_cm;
		a.turn = o.turn;
		if (lip && o.lip != nullptr) {
			const stream::Exit exit = stream::lip(*o.lip, 1, o.turn, o.head_cm, 0.0);
			a.cm_s = o.law / x.drop_share * 1.0e6 / (3.14159265358979323846 * exit.a0 * exit.b0);
		}
		a.falls = falls(0.0, a.cm_s);
		made_of(a, left);
		x.aloft.push_back(a);
	};
	if (o.law > 0.0) {
		// its liquid's drop and the rate it leaves as a stream at: worked out again when the liquid or the tip has changed
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(liquid), kelvin(liquid));
		if (of.tension != x.drop_for[0] || of.density != x.drop_for[1] || of.viscosity != x.drop_for[2] || o.rim_cm + 1.0e3 * o.bore_cm != x.drop_for[3]) {
			x.drop_for[0] = of.tension;
			x.drop_for[1] = of.density;
			x.drop_for[2] = of.viscosity;
			x.drop_for[3] = o.rim_cm + 1.0e3 * o.bore_cm;
			// (a lip: the liquid's capillary length, sqrt(gamma / rho g), the neck a wet edge with no rim of its own gives)
			const double rim = lip ? (of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * GRAVITY)) : 0.0) : o.rim_cm;
			x.drop_rim_cm = drops::rim_cm(of, rim);
			x.drop_m3 = drops::drop_cm3(of, x.drop_rim_cm) * 1.0e-6;
			x.jets_m3_s = drops::jets_ml_s(of, std::min(o.bore_cm, 2.0 * x.drop_rim_cm), 2.0 * x.drop_rim_cm) * 1.0e-6;
		}
		x.drop_share = o.share > 0.0 && o.share <= 1.0 ? o.share : 1.0;
		const double drop = x.drop_m3 * x.drop_share; // (of the liquid itself)
		if (!(x.drop_m3 > 0.0) || o.law >= x.jets_m3_s * x.drop_share) {
			// a stream (or what is no liquid, which hangs from nothing): and with it what was owed
			const double leaves = o.law * dt + x.owed_m3;
			x.owed_m3 = 0.0;
			x.owed_began = -1;
			x.streams_m3_s = o.law;
			exits = leaves / dt;
			stream_leaves(leaves, leaves / x.drop_share, false);
		} else {
			x.drips_m3_s = o.law;
			if (timed && !(x.owed_m3 > 0.0)) {
				x.owed_began = now; // (Stage 264, the user 2026-12-08: a lip's drop begins, and is on its way to leaving)
			}
			x.owed_m3 += o.law * dt;
			if ((x.owed_m3 >= drop || overdue) && x.aloft.size() < static_cast<size_t>(ALOFT_MOST)) {
				drop_leaves(drop);
			}
		}
	} else if (o.edge && overdue && x.aloft.size() < static_cast<size_t>(ALOFT_MOST)) {
		drop_leaves(x.drop_m3 * x.drop_share); // (Stage 265) nothing more comes to a coat's foot: what hangs there leaves in its time
	} else if (lip && x.owed_m3 > 0.0) {
		// nothing passes over a lip: what stood out over it is drawn back behind it (at a tip, what hangs, hangs)
		x.owed_m3 = x.drop_m3 > 0.0 ? std::max(x.owed_m3 - x.drop_m3 * x.drop_share * dt / LIP_BACK_S, 0.0) : 0.0;
	}
	if (!(x.owed_m3 > 0.0)) {
		x.owed_began = -1;
	}
	if (o.solids > 0.0 && !(o.law > 0.0)) {
		stream_leaves(o.solids * dt, o.solids * dt, true); // a powder alone: its stream
	}
	// the air between: a cell of its own, made when first something leaves; its drains from the vessel and into the
	// one under it (the first before the second, so that what a long step lets go can land in it)
	const bool anything = exits > 0.0 || o.solids > 0.0 || !x.aloft.empty();
	if (anything && into.index >= 0) {
		if (x.aloft_cell.index < 0) {
			Refusal why = Refusal::None;
			CellMeta aloft_meta = world().open_meta();
			aloft_meta.passing = true; // (its liquid only passes through it: no state of the step's guide)
			x.aloft_cell = world().add_cell(name + "~aloft", aloft_meta, &why);
			CHEM_ASSERT(why == Refusal::None, refusal_text(why));
		}
		const std::span<const Edge> edges = world().edges();
		const bool exits_as_is = x.exits.index >= 0 && edges[static_cast<size_t>(x.exits.index)].open && edges[static_cast<size_t>(x.exits.index)].a == from;
		const bool lands_as_is = x.lands.index >= 0 && edges[static_cast<size_t>(x.lands.index)].open && edges[static_cast<size_t>(x.lands.index)].b == into;
		if (!exits_as_is || !lands_as_is) {
			if (x.exits.index >= 0 && edges[static_cast<size_t>(x.exits.index)].open) {
				world().disconnect(x.exits);
			}
			if (x.lands.index >= 0 && world().edges()[static_cast<size_t>(x.lands.index)].open) {
				world().disconnect(x.lands);
			}
			x.exits = x.lands = EdgeId{};
			Refusal joined = world().connect_drain(from, x.aloft_cell, &x.exits);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
			joined = world().connect_drain(x.aloft_cell, into, &x.lands);
			CHEM_ASSERT(joined == Refusal::None, refusal_text(joined));
		}
		x.lands_into = under;
	}
	if (x.exits.index >= 0) {
		world().set_drain(x.exits, exits, o.carried, o.solids);
	}
	// what lands this step: of each length the share of its fall's end that is within the step (a drop: whole, when
	// its fall is over); a length whose last has landed is gone
	double due = 0.0, due_solids = 0.0;
	const bool had = !x.aloft.empty();
	for (size_t i = 0; i < x.aloft.size();) {
		const Item::Aloft &a = x.aloft[i];
		const int64_t first = a.began + a.falls, last = a.ended + a.falls;
		double part = 0.0;
		if (last > first) {
			const int64_t lo = std::max(first, now), hi = std::min(last, now + step);
			part = hi > lo ? static_cast<double>(hi - lo) / static_cast<double>(last - first) : 0.0;
		} else {
			part = first < now + step ? 1.0 : 0.0;
		}
		(a.solid ? due_solids : due) += a.m3 * part;
		if (!a.open && last <= now + step && (last > first || part > 0.0)) {
			x.let_go = a.drop ? x.let_go : a.ended;
			x.aloft.erase(x.aloft.begin() + static_cast<std::ptrdiff_t>(i));
		} else {
			++i;
		}
	}
	if (x.lands.index >= 0) {
		if (had && x.aloft.empty()) {
			world().set_drain(x.lands, -1.0, 1.0, 1.0e9); // its last lands: all that is in the air, to the last of it
		} else {
			world().set_drain(x.lands, due / dt, 1.0, due_solids / dt);
		}
	}
	return due > 0.0 || due_solids > 0.0 || (had && x.aloft.empty());
}

auto Lab::Impl::air_lands() -> void {
	const int64_t now = world().ticks();
	for (Item &x : items) {
		if (x.aired == now || (x.aloft.empty() && x.exits.index < 0 && x.lands.index < 0)) {
			continue;
		}
		// its tip or its lip is at nothing now: what of it is aloft lands where it was going (that vessel gone: on the
		// floor under it, in the puddle there: Stage 265)
		int under = x.lands_into;
		if (x.lands.index >= 0 && !world().edges()[static_cast<size_t>(x.lands.index)].open) {
			x.lands = EdgeId{};
			const double at_cm = x.col >= 0 ? item_x_cm(x) : 0.5 * static_cast<double>(cols) * glass::square_cm();
			if (!x.aloft.empty() && world().connect_drain(x.aloft_cell, puddle_at(at_cm), &x.lands) != Refusal::None) {
				x.lands = EdgeId{};
			}
			under = -1;
		}
		Outflow none;
		aired(x, none, x.cell, under);
		if (x.aloft.empty() && x.pours_into < 0 && x.drains_to < 0) {
			// nothing more of it is aloft (its last lands in this step, down the drain as it is set): its drains are
			// taken away at the next
			const std::span<const Edge> edges = world().edges();
			const bool idle = x.lands.index < 0 || edges[static_cast<size_t>(x.lands.index)].rate == 0.0;
			if (idle) {
				for (EdgeId *e : { &x.exits, &x.lands }) {
					if (e->index >= 0 && world().edges()[static_cast<size_t>(e->index)].open) {
						world().disconnect(*e);
					}
					*e = EdgeId{};
				}
				x.lands_into = -1;
			}
		}
	}
}

double Lab::pour_tilt(const std::string &id, double ml_s, double near) const {
	for (const Item &item : impl_->items) {
		if (item.id != id) {
			continue;
		}
		const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
		if (g == nullptr || item.pours_into < 0 || item.inverted) {
			return -1.0;
		}
		// (its law at another tilt: the item as it is but for its tilt, its lip let go)
		Item turned = item;
		turned.runs = true;
		const auto runs_at = [&](double tilt) {
			turned.tilt = tilt;
			return impl_->by_hand(turned, *g).runs_ml_s;
		};
		// (Stage 207) the least tilt that lets more than `ml_s` run, to TILT_WITHIN (a ten-thousandth of a degree): the
		// rate rises with the tilt, so it lies between a tilt that lets no more run and one that lets more. Each tilt
		// asked builds the vessel's volumes at that tilt (contents::plain_pour's table, 129 levels): forty halvings a
		// frame were 30 ms of a hand's frame. Bracketed from `near` and closed in on by false position (Illinois's: the
		// end kept twice has its value halved), halving where that would not move: four or five tilts a frame.
		constexpr double TILT_WITHIN = 1.0e-6;
		double lo = 0.0, hi = 1.0, f_lo = 0.0, f_hi = 0.0;
		bool lo_known = false, hi_known = false;
		if (near > 0.0 && near < 1.0) {
			const double f = runs_at(near) - ml_s;
			double step = 1.0 / 128.0;
			if (f > 0.0) {
				hi = near;
				f_hi = f;
				hi_known = true;
				for (;;) { // down until it lets no more run
					const double at = hi - step;
					if (!(at > 0.0)) {
						break;
					}
					const double at_f = runs_at(at) - ml_s;
					if (!(at_f > 0.0)) {
						lo = at;
						f_lo = at_f;
						lo_known = true;
						break;
					}
					hi = at;
					f_hi = at_f;
					step *= 4.0;
				}
			} else {
				lo = near;
				f_lo = f;
				lo_known = true;
				for (;;) { // up until it lets more run
					const double at = lo + step;
					if (!(at < 1.0)) {
						break;
					}
					const double at_f = runs_at(at) - ml_s;
					if (at_f > 0.0) {
						hi = at;
						f_hi = at_f;
						hi_known = true;
						break;
					}
					lo = at;
					f_lo = at_f;
					step *= 4.0;
				}
			}
		}
		if (!hi_known) {
			f_hi = runs_at(1.0) - ml_s;
			if (!(f_hi > 0.0)) {
				return 1.0; // (no tilt lets so much run)
			}
		}
		int kept = 0; // which end was kept last: -1 the low, +1 the high
		for (int i = 0; i < 80 && hi - lo > TILT_WITHIN; ++i) {
			double mid = 0.5 * (lo + hi);
			if (lo_known && f_lo < 0.0) {
				const double cut = (lo * f_hi - hi * f_lo) / (f_hi - f_lo);
				mid = cut > lo && cut < hi ? cut : mid;
			}
			const double f = runs_at(mid) - ml_s;
			if (f > 0.0) {
				hi = mid;
				f_hi = f;
				f_lo *= kept == -1 ? 0.5 : 1.0;
				kept = -1;
			} else {
				lo = mid;
				f_lo = f;
				lo_known = true;
				f_hi *= kept == 1 ? 0.5 : 1.0;
				kept = 1;
			}
		}
		return hi;
	}
	return -1.0;
}

auto Lab::Impl::film_holds(const Item &x, double runs_ml_s) const -> bool {
	double drop = x.drop_m3;
	if (!(drop > 0.0)) {
		const drops::Liquid of = drops::of(table(), world().snapshot_cell(x.cell), kelvin(x.cell));
		const double rim = of.tension > 0.0 && of.density > 0.0 ? 100.0 * std::sqrt(of.tension / (of.density * GRAVITY)) : 0.0;
		drop = drops::drop_cm3(of, drops::rim_cm(of, rim)) * 1.0e-6;
	}
	return drop > 0.0 && runs_ml_s * 1.0e-6 < drop / LIP_HOLDS_S;
}

double Lab::pour_starts(const std::string &id) const {
	for (const Item &item : impl_->items) {
		if (item.id != id) {
			continue;
		}
		const glass::Vessel *g = glass::find(item.glassware, item.nominal_ml);
		if (g == nullptr || item.pours_into < 0 || item.inverted) {
			return -1.0;
		}
		// (its law at another tilt: the item as it is but for its tilt, its lip as it is, and its film held as set_pours
		// holds it)
		Item turned = item;
		const auto leaves = [&](double tilt) {
			turned.tilt = tilt;
			const auto p = impl_->by_hand(turned, *g);
			return (p.liquid > 0.0 && !impl_->film_holds(turned, p.runs_ml_s)) || p.solids > 0.0;
		};
		if (!leaves(1.0)) {
			return 1.0;
		}
		// (Stage 207: to a 65,536th of the full tilt, a seventh of a thousandth of a degree, and on the side at which
		// nothing leaves yet, so that a hand there holds it at its lip; each tilt asked builds the vessel's volumes at
		// it, and forty of them were a 30 ms frame at the press)
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 16; ++i) {
			const double mid = 0.5 * (lo + hi);
			(leaves(mid) ? hi : lo) = mid;
		}
		return lo;
	}
	return -1.0;
}

auto Lab::Impl::by_hand(const Item &x, const glass::Vessel &g, double less_ml) const -> ByHand {
	ByHand p;
	p.turn = x.tilt * contents::full_tilt(g, 1);
	const Fill held = fill(x);
	if (!held.defined) {
		return p;
	}
	// (Stage 172) a dry lip holds its liquid back, as a floor does a puddle: nothing runs until it stands a
	// puddle's thickness over the lip; let go, it runs until none stands over it
	const auto lets_go = [&](double head) {
		if (x.runs) {
			return true;
		}
		p.hold_cm = lip_hold_cm(x);
		return head > p.hold_cm;
	};
	const double condensed = held.condensed * 1e6, solid = solid_m3(x) * 1e6, share = suspended(x);
	const double sediment = (1.0 - share) * solid, mixture = std::max(condensed - sediment - less_ml, 0.0);
	if (!(sediment > 0.0) && !(x.swirl > 0.0)) {
		// liquid alone, at rest: from the vessel's table at this turn (Stage 33; contents::plain_pour), so that a
		// step's cost is a lookup and a frame's does not grow with the clock's speed
		const contents::PlainPour plain = contents::plain_pour(g, p.turn, mixture, 1);
		p.head_cm = mixture > 0.0 ? plain.head : 0.0;
		if (plain.head > 0.0 && mixture > 0.0 && lets_go(plain.head)) {
			const double over = std::max(mixture - plain.lip_holds, 0.0);
			p.runs_ml_s = std::min(contents::over_brim(plain.brim, p.turn, plain.head), over / sim->step_seconds());
			p.liquid = p.runs_ml_s * (liquid_m3(x) * 1e6 / mixture) * 1e-6;
			p.carried = share;
		}
		return p;
	}
	// How the contents lie is worked out for the liquid to the nearest 256th of the vessel's capacity, the
	// sediment to the nearest 1024th and the vortex to the nearest 256th of its share (Stage 36): between, the
	// liquid's surface stands over it by what is more over the surface's area, and what is more of either runs.
	// A step's cost is then most often a lookup while a pour runs, and the answer is what the contents are,
	// whatever came before.
	// (the last sixteenth of the vessel's capacity of liquid, and of a sixteenth of that of sediment, exactly:
	// where little is left the anchor would be as much again as what lies there)
	const double unit = g.capacity() / 256.0;
	const double near_mixture = mixture < 16.0 * unit ? mixture : std::round(mixture / unit) * unit;
	const double near_sediment = sediment < 4.0 * unit ? sediment : std::round(sediment / (unit / 4.0)) * (unit / 4.0);
	const double near_vortex = x.swirl > 0.0 ? std::round(256.0 * vortex(x)) / 256.0 : 0.0;
	const contents::Lying l = contents::lying(g, p.turn, near_mixture, near_sediment, near_vortex, 1);
	const double more = l.liquid && l.surface_area > 0.0 ? (mixture - near_mixture) / l.surface_area : 0.0; // cm, up
	const double head = l.head + more;
	p.head_cm = l.liquid ? head : 0.0;
	const double lip_holds = contents::below(g, p.turn, l.lip_level), brim = std::fabs(l.lip_x);
	if (l.liquid && head > 0.0 && mixture > 0.0 && lets_go(head)) {
		const double over = std::max(contents::below(g, p.turn, l.liquid_level) - lip_holds + (mixture - near_mixture), 0.0);
		p.runs_ml_s = std::min(contents::over_brim(brim, p.turn, head), over / sim->step_seconds());
		p.liquid = p.runs_ml_s * (liquid_m3(x) * 1e6 / mixture) * 1e-6; // (the drain's rate is of the liquid itself)
		p.carried = share;
	}
	if (l.solid && l.solid_head > 0.0) {
		const double over = std::max(contents::below(g, p.turn, l.solid_level) - lip_holds + (sediment - near_sediment) / contents::PACKING, 0.0);
		p.solids = contents::PACKING * std::min(contents::over_brim(brim, p.turn, l.solid_head), over / sim->step_seconds()) * 1e-6;
	}
	return p;
}

auto Lab::Impl::may_run_over(const Item &x, const glass::Vessel &g) const -> bool {
	if (x.swirl > 0.0) {
		return true;
	}
	const Fill held = fill(x); // (the whole vessel: a layered one's column, Stage 47)
	if (!held.defined) {
		return false; // (as by_hand: nothing runs)
	}
	struct Held {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0, holds = 0.0;
	};
	thread_local Held last;
	const double turn = x.tilt * contents::full_tilt(g, 1);
	if (last.vessel != &g || last.turn != turn) {
		last = Held{ &g, turn, contents::held_at(g, turn, 1) };
	}
	return held.condensed * 1e6 >= last.holds * (1.0 - 1.0e-9);
}

auto Lab::Impl::set_pours() -> void {
	// what lands as a layer moves after every drain's rate is set (a drain's rate is set
	// before the step's first transfer)
	std::vector<int> lay;
	for (Item &x : items) {
		if (x.pours_into < 0) {
			continue;
		}
		const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
		// (Stage 174, The air between) a hand's pour and an upside-down one's go through the air (`aired`): what leaves
		// lands when its fall is over, and the pour's own drain carries nothing. A script's pour is no pour through the
		// air: an amount moved at the vessel's rate within its command, down the drain as it was.
		double rate = 0.0, solids = 0.0, solids_rate = 0.0;
		bool lands = false;
		const CellId from = world().edges()[static_cast<size_t>(x.pour.index)].a;
		if (g != nullptr && !x.inverted && x.pour_left_m3 >= 0.0) {
			rate = x.tilt * g->pour_ml_s * 1e-6; // a script's pour: an amount at the vessel's rate, decanted
			rate = std::min(rate, x.pour_left_m3 / sim->step_seconds()); // its last step: exactly what is left
			lands = rate > 0.0;
		} else if (g != nullptr && !x.inverted && !may_run_over(x, *g)) {
			// (nothing stands over its lip: what by_hand would say, without the search)
			Outflow none;
			none.lip = g;
			lands = aired(x, none, from, x.pours_into);
			x.runs = false;
		} else if (g != nullptr && !x.inverted) {
			ByHand p = by_hand(x, *g);
			// a lip over which its liquid comes slower than a drop in LIP_HOLDS_S holds what is left: so thin a film is
			// stuck there by its tension, as a dry lip holds a puddle's thickness back (it lets go again as that does)
			if (p.liquid > 0.0 && film_holds(x, p.runs_ml_s)) {
				p.liquid = p.runs_ml_s = p.carried = 0.0;
			}
			// over a lip, a wet edge with no rim of its own: in drops while its law passes less than a stream's rate
			Outflow out;
			out.law = p.liquid;
			out.share = p.runs_ml_s > 0.0 ? p.liquid / (p.runs_ml_s * 1.0e-6) : 1.0;
			out.carried = p.carried;
			out.solids = p.solids;
			out.head_cm = p.head_cm;
			out.turn = p.turn;
			out.lip = g;
			lands = aired(x, out, from, x.pours_into);
			x.runs = p.liquid > 0.0; // (Stage 172) its lip has let go while any runs; dry again when none does
		} else if (g != nullptr) {
			// upside down: out of its cap's opening, a tip of that bore (what rests lies on the cap, and goes with it)
			const Fill held = fill(x);
			const double head_m = held.defined ? g->head_inverted(held.condensed * 1e6) / 100.0 : 0.0;
			const double bore_m = g->cap_bore / 100.0;
			Outflow out;
			out.law = x.cap * ORIFICE_CD * (PI * bore_m * bore_m / 4.0) * std::sqrt(2.0 * GRAVITY * head_m);
			out.carried = 1.0;
			out.bore_cm = g->cap_bore * std::sqrt(std::max(x.cap, 1.0e-6) * ORIFICE_CD);
			out.rim_cm = 0.5 * g->cap_bore + TIP_GLASS;
			lands = aired(x, out, from, x.pours_into);
		}
		// what it pours lands as a layer of its own on the liquid there (Stage 47; Stage 51: every pour, its stream
		// then mixing in what it entrains, §6): when first it lands
		if (lands && x.landed == 0) {
			lay.push_back(x.pours_into);
			x.landed = 1;
		}
		world().set_drain(x.pour, rate, solids, solids_rate);
	}
	for (const int t : lay) {
		push_surface(items[static_cast<size_t>(t)]);
	}
	set_landings();
}

auto Lab::Impl::set_landings() -> void {
	const auto fall = [&](const Item &t) {
		const glass::Vessel *g = glass::find(t.glassware, t.nominal_ml);
		if (g == nullptr) {
			return 0.0;
		}
		const Fill held = fill(t);
		const double level = held.defined ? std::max(shape_of(g).level(held.condensed * 1e6), g->floor) : g->floor; // (Stage 53: its table)
		return std::sqrt(2.0 * GRAVITY * (std::max(g->height - level, 0.0) / 100.0 + LIP_GAP));
	};
	std::vector<double> speed(items.size(), 0.0);
	for (const Item &x : items) {
		if (x.kind != Kind::Vessel) {
			continue;
		}
		if (x.pours_into >= 0) {
			speed[static_cast<size_t>(x.pours_into)] = std::max(speed[static_cast<size_t>(x.pours_into)], x.gentle ? 0.0 : fall(items[static_cast<size_t>(x.pours_into)]));
		}
		if (x.drains_to >= 0) {
			speed[static_cast<size_t>(x.drains_to)] = std::max(speed[static_cast<size_t>(x.drains_to)], fall(items[static_cast<size_t>(x.drains_to)]));
		}
	}
	for (size_t i = 0; i < items.size(); ++i) {
		if (items[i].kind == Kind::Vessel && !knob_on(items[i], knobs::Knob::Jet)) {
			speed[i] = 0.0; // (Stage 270, M3 off) what is poured lands as a layer, its stream entraining nothing
		}
		if (items[i].kind == Kind::Vessel && world().meta(items[i].cell).landing != speed[i]) {
			world().set_landing(items[i].cell, speed[i]);
		}
	}
}

auto Lab::Impl::column_edge(CellId lower, CellId upper) const -> EdgeId {
	const std::span<const Edge> edges = world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].open && edges[i].column && edges[i].a == lower && edges[i].b == upper) {
			return EdgeId{ static_cast<int32_t>(i) };
		}
	}
	return EdgeId{};
}

// (Stage 345) the layer under a column's cell: the cell its column edge comes up from (none: none under it)
auto Lab::Impl::column_under(CellId upper) const -> CellId {
	const std::span<const Edge> edges = world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].open && edges[i].column && edges[i].b == upper) {
			return edges[i].a;
		}
	}
	return CellId{};
}

auto Lab::Impl::push_surface(Item &t) -> void {
	if (!(world().meta(t.cell).column_volume > 0.0) || !(liquid_m3(t.cell) > 0.0) || split_share(t) > 0.0) {
		return; // (Stage 112: what lands on a split vessel is shared out into its sides by the step)
	}
	std::vector<CellId> layers = layers_of(t);
	if (layers.empty() || layered_cell(layers.back())) {
		// no spare layer: the column grows a block (Stage 47: as many as it needs, a few at a time)
		CellId bottom = layers.empty() ? t.cell : layers.back();
		for (int k = 0; k < COLUMN_BLOCK; ++k) {
			bottom = world().add_layer_under(bottom);
		}
		layers = layers_of(t);
	}
	const size_t n = layers.size();
	const auto all_of = [&](CellId from, CellId to, EdgeId edge) {
		const CellState &c = world().snapshot_cell(from);
		std::vector<SpeciesAmount> amounts;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			if (c.amount[s] != 0) {
				amounts.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ c.amount[s] } });
			}
		}
		if (!amounts.empty()) {
			const Refusal refused = world().transfer(edge, from, amounts, Energy{ c.energy });
			CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
		}
		(void)to;
	};
	for (size_t k = n - 1; k >= 1; --k) {
		if (layered_cell(layers[k - 1])) {
			all_of(layers[k - 1], layers[k], column_edge(layers[k], layers[k - 1]));
		}
	}
	const CellState &top = world().snapshot_cell(t.cell);
	std::vector<SpeciesAmount> down;
	for (size_t s = 0; s < top.amount.size(); ++s) {
		const SpeciesDef &def = table().species(SpeciesId{ static_cast<int32_t>(s) });
		if (top.amount[s] > 0 && !def.wall && def.phase != Phase::Gas) {
			down.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ top.amount[s] } });
		}
	}
	const Refusal refused = world().transfer(column_edge(layers[0], t.cell), t.cell, down, enthalpy_carried(table(), down, kelvin(t.cell)));
	CHEM_ASSERT(refused == Refusal::None, refusal_text(refused));
	mid_step = true; // (moved before the step: a trace begun after it cannot start where the last one ended)
}

auto Lab::Impl::fade_flames() -> void {
	const double keep = chem::portable::exp(-sim->step_seconds() / flame::fade_s());
	for (Item &item : items) {
		for (auto &[el, mol] : item.flame_load) {
			mol *= keep;
		}
		std::erase_if(item.flame_load, [](const auto &e) { return !(e.second > 1e-12); });
	}
}

auto Lab::Impl::follow_thermometers() -> void {
	if (!instruments) {
		return;
	}
	const double tau = instruments::thermometer().time_constant_s;
	for (Item &x : items) {
		if (x.kind != Kind::Vessel || x.burst) {
			continue;
		}
		const double t = kelvin(x);
		// (Stage 405, I1c off: at its contents' temperature at once)
		x.read_kelvin = std::isnan(x.read_kelvin) || !knob_on(x, knobs::Knob::ReadingLag) ? t : instruments::lagged(x.read_kelvin, t, sim->step_seconds(), tau);
	}
}

} // namespace lab
