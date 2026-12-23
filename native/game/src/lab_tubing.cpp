// glass tubing laid on the bench (GAME_SPEC §13, Glass tubing; Stage 97): the vessels an end may be in, ends that
// follow the bench, laid, read and taken off (the lab's units by area: docs/TDD_120_LAB_SPLIT.md)
#include "lab_impl.hpp"
#include "lab/reasons.hpp"

namespace lab {

auto Lab::Impl::find_tubing(const std::string &id) const -> int {
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (tubings[k].id == id && !tubings[k].off) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

auto Lab::Impl::standing() const -> std::vector<tubing::Standing> {
	std::vector<tubing::Standing> out;
	const double square = glass::square_cm();
	// (Stage 102) a vessel standing in another: where the screen stands it (the first a little left of the other's
	// middle, the second right of it, a third at it), on that one's inside floor
	const auto inner = [&](size_t k) {
		const Item &x = items[k];
		const Item &o = items[static_cast<size_t>(x.stands_in)];
		const glass::Vessel *g = glass::find(o.glassware, o.nominal_ml);
		int before = 0;
		for (size_t j = 0; j < k; ++j) {
			before += items[j].stands_in == x.stands_in && items[j].place == Place::In && !items[j].retired ? 1 : 0;
		}
		const double share = before == 0 ? 0.28 : before == 1 ? 0.72 : 0.5;
		double base = static_cast<double>(rows - (o.row + o.h)) * square + (g != nullptr ? g->floor : 0.0);
		if (lift_of(x) > 0.0) {
			base += lift_of(x); // (Stage 900: held over its floor)
		}
		return std::pair<double, double>{ (static_cast<double>(o.col) + share * static_cast<double>(o.w)) * square, base };
	};
	for (size_t k = 0; k < items.size(); ++k) {
		const Item &x = items[k];
		const bool in = x.place == Place::In && x.stands_in >= 0 && items[static_cast<size_t>(x.stands_in)].place == Place::Bench;
		// (Stage 100: nor a thermometer's bulb, which has no mouth; Stage 102: a bell jar's hollow takes an end, through
		// its neck's stopper, as any vessel's mouth)
		if (x.retired || x.kind != Kind::Vessel || (x.place != Place::Bench && !in) || x.burst || x.inverted || x.cell.index < 0 || x.glassware.empty() || syringe_of(x) != nullptr || thermometer_of(x) != nullptr) {
			continue;
		}
		if (in) {
			if (const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml); g != nullptr) {
				const auto [cx, base] = inner(k);
				out.push_back(tubing::Standing{ static_cast<int>(k), cx, base, g });
			}
			continue;
		}
		double lift = 0.0; // (where the screen draws it: over a burner, on a balance's pan, in a spectrophotometer's well)
		for (const Item &o : items) {
			if (!o.retired && o.under == static_cast<int>(k)) {
				lift = o.kind == Kind::Burner ? tubing::OVER_BURNER_CM : lift_on(o.kind, lift); // (Stage 184: a balance's, a well's, their entries')
			}
		}
		if (const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml); g != nullptr) {
			out.push_back(tubing::Standing{ static_cast<int>(k), (static_cast<double>(x.col) + 0.5 * static_cast<double>(x.w)) * square, static_cast<double>(rows - (x.row + x.h)) * square + lift, g });
		}
	}
	return out;
}

auto Lab::Impl::join_end(Tubing &t, bool end_b) -> void {
	tubing::End &end = end_b ? t.b : t.a;
	if (end_b ? t.closed_b : t.closed_a) { // (Stage 102) sealed glass: on nothing, wherever it lies
		end = tubing::End{};
		return;
	}
	if (end.item >= 0 && world().join_tube(t.tube, end_b, items[static_cast<size_t>(end.item)].cell, std::max(0.0, end.port) * 0.01) == Refusal::None) {
		return;
	}
	end = tubing::End{};
	world().join_tube(t.tube, end_b, air, PORT_TOP);
}

auto Lab::Impl::layer_tubings(const std::vector<tubing::Standing> &stand) -> void {
	std::vector<tubing::Laid> laid;
	std::vector<size_t> which;
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (!tubings[k].off) {
			laid.push_back(tubing::Laid{ &world().tubes()[static_cast<size_t>(tubings[k].tube)].path, tubings[k].a, tubings[k].b });
			which.push_back(k);
		}
	}
	const std::vector<int> layers = tubing::layers(laid, stand, widest_tubing());
	for (size_t k = 0; k < which.size(); ++k) {
		tubings[which[k]].layer = layers[k] < 0 ? tubing::LAST_LAYER : layers[k];
	}
}

auto Lab::Impl::follow_tubings(std::string &why) -> bool {
	bool any = false;
	for (const Tubing &t : tubings) {
		any = any || !t.off;
	}
	if (!any) {
		return true;
	}
	if (!follow_hoses(why)) { // (Stage 98) flexible tubing: hung again as a syringe moves
		return false;
	}
	const std::vector<tubing::Standing> stand = standing();
	std::vector<Stood> now_stood;
	for (const tubing::Standing &s : stand) {
		now_stood.push_back(Stood{ s.item, s.x, s.base });
	}
	if (now_stood == stood) {
		return true;
	}
	for (Tubing &t : tubings) {
		if (t.off || t.from >= 0) {
			continue; // (a flexible one's ends are on its nozzles, wherever it lies)
		}
		for (const bool end_b : { false, true }) {
			if (end_b ? t.closed_b : t.closed_a) {
				continue; // (Stage 102) a closed end is on nothing, wherever the bench puts vessels
			}
			const tubing::End now = tubing::end_in(world().tubes()[static_cast<size_t>(t.tube)].path, end_b, stand);
			if (now == (end_b ? t.b : t.a)) {
				continue;
			}
			if (!boundary(why)) {
				return false;
			}
			if (now == (end_b ? t.b : t.a)) {
				continue; // (the step that made the boundary saw to it)
			}
			if (world().part_tube(t.tube, end_b) != Refusal::None) {
				why = refuse("cannot_parted_from_what_end_was", "\"{id}\" cannot be parted from what its end was in", { { "id", t.id } });
				return false;
			}
			(end_b ? t.b : t.a) = now;
			join_end(t, end_b);
			read_view.valid = false;
		}
	}
	stood = std::move(now_stood);
	layer_tubings(stand);
	return true;
}

auto Lab::Impl::notice_spills() -> void {
	const double ml = liquid_m3(world().snapshot_cell(air), kelvin(air)) * 1e6;
	if (ml > 0.5 && ml > 2.0 * spilled_ml) {
		note(Notice::Warning, "", text_of("%.0f mL has run out of an open end of the glass tubing onto the bench", ml));
		spilled_ml = ml;
	} else if (ml < 0.5 * spilled_ml) {
		spilled_ml = ml; // (it dries)
	}
}

// full of the room's air, at the room's pressure and temperature, in one slug
auto Lab::Impl::air_into(int index, std::string &why) -> bool {
	const Tube tube = world().tubes()[static_cast<size_t>(index)];
	std::vector<double> spans(tube.cells.size(), 0.0);
	spans[1] = tube.volume();
	world().span_tube(index, spans);
	const CellState &room_air = world().snapshot_cell(air);
	const double room_kelvin = kelvin(air);
	double gas = 0.0;
	for (size_t s = room_air.amount.first(); s < room_air.amount.size(); s = room_air.amount.after(s)) {
		gas += table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(room_air.amount[s]) : 0.0;
	}
	CellState fill{ std::vector<int64_t>(room_air.amount.size(), 0), 0, std::vector<int64_t>(room_air.amount.size(), 0) };
	const double quanta = world().room_pressure() * tube.volume() / (GAS_CONSTANT * room_kelvin) / MOL_PER_QUANTUM;
	for (size_t s = room_air.amount.first(); s < room_air.amount.size() && gas > 0.0; s = room_air.amount.after(s)) {
		if (table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
			fill.amount[s] = std::llround(quanta * static_cast<double>(room_air.amount[s]) / gas);
		}
	}
	double joule = 0.0;
	if (!energy_at(table(), fill, &world().meta(tube.cells[1]), room_kelvin, joule)) {
		why = refuse("tubing_s_air_has_no_temperature", "the tubing's air has no temperature");
		return false;
	}
	fill.energy = std::llround(joule / JOULE_PER_QUANTUM);
	if (world().supply(tube.cells[1], fill) != Refusal::None) {
		why = refuse("tubing_s_air_refused", "the tubing's air is refused");
		return false;
	}
	Snapshot in;
	in.cells.push_back(fill);
	supplied = plus(supplied, totals(table(), in));
	return true;
}

// (Stage 102, GAME_SPEC §13, Columns of mercury) stretches of it holding a liquid, the rest air: a cell a stretch,
// in order along the path, each at the room's temperature (a liquid's amount its volume over its molar volume there;
// the air's the room's pressure's)
auto Lab::Impl::fill_tubing(int index, std::span<const TubingFill> fills, std::string &why) -> bool {
	const Tube tube = world().tubes()[static_cast<size_t>(index)];
	const double length = tube.path.length() * 100.0, section = tube.volume() / tube.path.length(); // cm, m^2
	std::vector<TubingFill> sorted(fills.begin(), fills.end());
	std::sort(sorted.begin(), sorted.end(), [](const TubingFill &x, const TubingFill &y) { return x.from_cm < y.from_cm; });
	struct Stretch {
		double cm;
		SpeciesId liquid; // (none: air)
		std::vector<std::pair<SpeciesId, double>> molal = {}; // (Stage 110) dissolved in it
	};
	std::vector<Stretch> stretches;
	double at = 0.0;
	for (const TubingFill &f : sorted) {
		if (!table().has(f.species) || table().species(f.species).phase != Phase::Liquid) {
			why = refuse("tubing_filled_liquid", "a tubing is filled with a liquid");
			return false;
		}
		if (!(f.from_cm >= at - 1e-9 && f.to_cm > f.from_cm && f.from_cm < length)) { // (one past its end ends at it)
			why = text_of("a tubing's fills lie along it, one after another, from within its %.1f cm", length);
			return false;
		}
		if (f.from_cm > at + 1e-6) {
			stretches.push_back(Stretch{ f.from_cm - at, SpeciesId{} });
		}
		stretches.push_back(Stretch{ std::min(f.to_cm, length) - f.from_cm, f.species, f.molal });
		at = std::min(f.to_cm, length);
	}
	if (at < length - 1e-6) {
		stretches.push_back(Stretch{ length - at, SpeciesId{} });
	}
	if (stretches.size() + 1 > tube.cells.size()) {
		why = text_of("a tubing holds at most %.0f stretches", static_cast<double>(tube.cells.size()) - 1.0);
		return false;
	}
	std::vector<double> spans(tube.cells.size(), 0.0);
	for (size_t k = 0; k < stretches.size(); ++k) {
		spans[k + 1] = stretches[k].cm * 0.01 * section;
	}
	// (what rounding left over, to the last: the spans come to the tube's volume)
	double sum = 0.0;
	for (const double v : spans) {
		sum += v;
	}
	spans[stretches.size()] += tube.volume() - sum;
	if (world().span_tube(index, spans) != Refusal::None) {
		why = refuse("tubing_s_stretches_are_refused", "the tubing's stretches are refused");
		return false;
	}
	const CellState &room_air = world().snapshot_cell(air);
	const double room_kelvin = kelvin(air);
	double gas = 0.0;
	for (size_t s = room_air.amount.first(); s < room_air.amount.size(); s = room_air.amount.after(s)) {
		gas += table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas ? static_cast<double>(room_air.amount[s]) : 0.0;
	}
	Snapshot in;
	for (size_t k = 0; k < stretches.size(); ++k) {
		const CellId cell = tube.cells[k + 1];
		CellState fill{ std::vector<int64_t>(room_air.amount.size(), 0), 0, std::vector<int64_t>(room_air.amount.size(), 0) };
		if (stretches[k].liquid.index >= 0) {
			const SpeciesDef &def = table().species(stretches[k].liquid);
			fill.amount[static_cast<size_t>(stretches[k].liquid.index)] = std::llround(spans[k + 1] / molar_volume_at(table(), def, room_kelvin) / MOL_PER_QUANTUM);
			if (!stretches[k].molal.empty()) {
				// (Stage 110) a solution: its liquid and what is dissolved in it scaled together until they fill the span
				const double kg_per_mol = static_cast<double>(table().molar_mass_ug(stretches[k].liquid)) * 1e-9;
				double mol = static_cast<double>(fill.amount[static_cast<size_t>(stretches[k].liquid.index)]) * MOL_PER_QUANTUM;
				for (int round = 0; round < 6; ++round) {
					fill.amount.assign(fill.amount.size());
					fill.particles.assign(fill.particles.size());
					fill.amount[static_cast<size_t>(stretches[k].liquid.index)] = std::llround(mol / MOL_PER_QUANTUM);
					for (const auto &[solute, m] : stretches[k].molal) {
						put_amount(table(), fill, solute, std::llround(m * mol * kg_per_mol / MOL_PER_QUANTUM)); // (a salt as its ions)
					}
					const Fill held = fill_of(table(), fill, room_kelvin);
					if (!held.defined || !(held.condensed > 0.0)) {
						why = refuse("tubing_s_solution_has_no_volume", "the tubing's solution has no volume");
						return false;
					}
					mol *= spans[k + 1] / held.condensed;
				}
			}
		} else {
			const double quanta = world().room_pressure() * spans[k + 1] / (GAS_CONSTANT * room_kelvin) / MOL_PER_QUANTUM;
			for (size_t s = room_air.amount.first(); s < room_air.amount.size() && gas > 0.0; s = room_air.amount.after(s)) {
				if (table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
					fill.amount[s] = std::llround(quanta * static_cast<double>(room_air.amount[s]) / gas);
				}
			}
		}
		double joule = 0.0;
		if (!energy_at(table(), fill, &world().meta(cell), room_kelvin, joule)) {
			why = refuse("tubing_s_filling_has_no_temperature", "the tubing's filling has no temperature");
			return false;
		}
		fill.energy = std::llround(joule / JOULE_PER_QUANTUM);
		if (world().supply(cell, fill) != Refusal::None) {
			why = refuse("tubing_s_filling_refused", "the tubing's filling is refused");
			return false;
		}
		in.cells.push_back(fill);
	}
	supplied = plus(supplied, totals(table(), in));
	return true;
}

// (Stage 98, GAME_SPEC §13, Flexible tubing)
auto Lab::Impl::nozzle_at(int index, tubing::Point &at) const -> bool {
	const Item &x = items[static_cast<size_t>(index)];
	if (x.retired || x.place != Place::Bench || syringe_of(x) == nullptr) {
		return false;
	}
	const double square = glass::square_cm();
	double lift = 0.0; // (where the screen draws it, as a vessel's: standing())
	for (const Item &o : items) {
		if (!o.retired && o.under == index) {
			lift = o.kind == Kind::Burner ? tubing::OVER_BURNER_CM : lift_on(o.kind, lift); // (Stage 184: a balance's, a well's, their entries')
		}
	}
	at = tubing::Point{ (static_cast<double>(x.col) + 0.5 * static_cast<double>(x.w)) * square, static_cast<double>(rows - (x.row + x.h)) * square + lift };
	return true;
}

auto Lab::Impl::hose_points(int from, int to) const -> std::vector<tubing::Point> {
	tubing::Point a, b;
	if (!nozzle_at(from, a) || !nozzle_at(to, b)) {
		return {};
	}
	// (over the bench's lowest row's foot by its own outside: it lies along it where it would hang under it)
	return tubing::hanging(a, b, glass::tubing_length(), glass::glass_tubing().bend, glass::glass_tubing().outer());
}

auto Lab::Impl::lay_hose(int from, int to, std::string &why) -> bool {
	Tubing t;
	t.id = items[static_cast<size_t>(from)].id + "~" + items[static_cast<size_t>(to)].id;
	t.points = hose_points(from, to);
	t.from = from;
	t.to = to;
	if (t.points.empty()) {
		why = text_of("the tube does not reach from one nozzle to the other: it is %.0f cm long", glass::tubing_length());
		return false;
	}
	Refusal refused = Refusal::None;
	t.tube = world().add_tube(t.id, tubing::plane_path(t.points, glass::glass_tubing().bend), glass::tubing_bore() * 0.01, 16, &refused);
	if (t.tube < 0) {
		why = refuse("tube_cannot_made", "the tube cannot be made: {value}", { { "value", refusal_text(refused) } });
		return false;
	}
	if (!air_into(t.tube, why)) {
		return false;
	}
	// each end on a nozzle: at its syringe's foot
	if (world().join_tube(t.tube, false, items[static_cast<size_t>(from)].cell, 0.0) != Refusal::None || world().join_tube(t.tube, true, items[static_cast<size_t>(to)].cell, 0.0) != Refusal::None) {
		world().retire_tube(t.tube);
		why = refuse("tube_cannot_put_two_nozzles", "the tube cannot be put on the two nozzles");
		return false;
	}
	tubings.push_back(std::move(t));
	layer_tubings(standing());
	read_view.valid = false;
	return true;
}

auto Lab::Impl::hose_of(int item) const -> int {
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (!tubings[k].off && !tubings[k].stem && tubings[k].from >= 0 && (tubings[k].from == item || tubings[k].to == item)) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

auto Lab::Impl::take_hose(int at, std::string &why) -> bool {
	Tubing &t = tubings[static_cast<size_t>(at)];
	const int from = t.from, to = t.to;
	const std::string id = t.id;
	// What it holds runs out of it onto the bench as it comes off (its ends are in no vessel: take_tubing's spill).
	// Not into the syringes: they are sealed while it is on, and a liquid put into a sealed syringe by hand would
	// squeeze its gas with no work done (the world's entropy fell: T2).
	if (!take_tubing(id, why)) {
		return false;
	}
	for (const int k : { from, to }) {
		Item &z = items[static_cast<size_t>(k)];
		z.tube = -1;
		z.tubing = EdgeId{};
		if (z.mouth.index < 0 && z.on < 0 && !z.screwed && !z.retired) {
			open_mouth(z); // its nozzle open to the room again
		}
	}
	read_view.valid = false;
	return true;
}

auto Lab::Impl::follow_hoses(std::string &why) -> bool {
	if (!follow_stems(why)) { // (Stage 100) a thermometer's stem, where its bulb stands
		return false;
	}
	bool hung = false;
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (tubings[k].off || tubings[k].from < 0 || tubings[k].stem) {
			continue;
		}
		const std::vector<tubing::Point> now = hose_points(tubings[k].from, tubings[k].to);
		if (now == tubings[k].points) {
			continue;
		}
		if (!boundary(why)) {
			return false;
		}
		if (tubings[k].off || now == tubings[k].points) {
			continue; // (the step that made the boundary saw to it)
		}
		if (now.empty() || world().bend_tube(tubings[k].tube, tubing::plane_path(now, glass::glass_tubing().bend)) != Refusal::None) {
			// a syringe taken off the bench, or farther off than it reaches: it comes off
			const std::string id = tubings[k].id;
			if (!take_hose(static_cast<int>(k), why)) {
				return false;
			}
			note(Notice::Warning, id, "the tube came off: it no longer reaches from one nozzle to the other");
			continue;
		}
		tubings[k].points = now;
		hung = true;
		read_view.valid = false;
	}
	if (hung) {
		layer_tubings(standing());
	}
	return true;
}

auto Lab::Impl::widest_tubing() const -> double {
	double widest = glass::glass_tubing().outer();
	for (const Tubing &t : tubings) {
		if (!t.off) {
			widest = std::max(widest, glass::tubing_of(world().tubes()[static_cast<size_t>(t.tube)].bore * 100.0).outer());
		}
	}
	return widest;
}

auto Lab::Impl::lay_tubing(const std::string &id, std::vector<tubing::Point> points, double bore, std::string &why, std::span<const TubingFill> fills, bool closed_a, bool closed_b) -> bool {
	if (!(bore >= glass::tubing_bore_least() && bore <= glass::tubing_bore_most())) {
		why = text_of("glass tubing has a bore from %g to %g mm", 10.0 * glass::tubing_bore_least(), 10.0 * glass::tubing_bore_most());
		return false;
	}
	const glass::GlassTubing stock = glass::tubing_of(bore);
	const double widest = std::max(widest_tubing(), stock.outer());
	if (id.empty() || find(id) >= 0 || find_tubing(id) >= 0 || find_supply(id) >= 0) {
		why = id.empty() ? refuse("tubing_has_name", "a tubing has a name") : refuse("name_taken", "the name \"{id}\" is taken", { { "id", id } });
		return false;
	}
	if (points.size() < 2) {
		why = refuse("tubing_s_path_has_two_points", "a tubing's path has two points at least");
		return false;
	}
	const double square = glass::square_cm();
	for (const tubing::Point &p : points) {
		if (!(p.x >= 0.0 && p.x <= static_cast<double>(cols) * square && p.z >= 0.0 && p.z <= static_cast<double>(rows) * square)) {
			why = refuse("tubing_lies_bench", "a tubing lies on the bench");
			return false;
		}
	}
	const chem::Path path = tubing::plane_path(points, stock.bend);
	if (!path.good()) {
		why = text_of("a tubing's runs are long enough for its bends (%.0f mm about each), and do not double back", 10.0 * stock.bend);
		return false;
	}
	if (path.pieces().size() > 48) {
		why = refuse("tubing_has_most_24_bends", "a tubing has at most 24 bends");
		return false;
	}
	if (tubing::crosses_itself(path, stock.outer())) {
		why = refuse("tubing_does_not_cross_touch_itself", "a tubing does not cross or touch itself");
		return false;
	}
	const std::vector<tubing::Standing> stand = standing();
	Tubing t;
	t.id = id;
	t.points = std::move(points);
	t.a = tubing::end_in(path, false, stand);
	t.b = tubing::end_in(path, true, stand);
	std::vector<tubing::Laid> laid;
	for (const Tubing &other : tubings) {
		if (other.off) {
			continue;
		}
		laid.push_back(tubing::Laid{ &world().tubes()[static_cast<size_t>(other.tube)].path, other.a, other.b });
		if (tubing::share_a_place(tubing::Laid{ &path, t.a, t.b }, laid.back(), widest)) {
			why = refuse("already_same_vessel", "\"{id}\" is there already, in the same vessel", { { "id", other.id } });
			return false;
		}
	}
	laid.push_back(tubing::Laid{ &path, t.a, t.b });
	if (tubing::layers(laid, stand, widest).back() < 0) {
		why = refuse("four_tubings_lie_over_one_another", "four tubings lie over one another there already");
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	Refusal refused = Refusal::None;
	t.tube = world().add_tube(id, path, stock.bore * 0.01, 16, &refused);
	if (t.tube < 0) {
		why = refuse("tubing_cannot_made", "the tubing cannot be made: {value}", { { "value", refusal_text(refused) } });
		return false;
	}
	if (!(fills.empty() ? air_into(t.tube, why) : fill_tubing(t.tube, fills, why))) {
		return false;
	}
	t.closed_a = closed_a; // (Stage 102) sealed glass: joined to nothing
	t.closed_b = closed_b;
	join_end(t, false);
	join_end(t, true);
	tubings.push_back(std::move(t));
	stood.clear();
	for (const tubing::Standing &s : stand) {
		stood.push_back(Stood{ s.item, s.x, s.base });
	}
	layer_tubings(stand);
	read_view.valid = false;
	return true;
}

auto Lab::Impl::tubing_view(const Tubing &t) const -> TubingView {
	const Tube &tube = world().tubes()[static_cast<size_t>(t.tube)];
	const glass::GlassTubing stock = glass::tubing_of(tube.bore * 100.0); // (Stage 98: of its own bore)
	TubingView v;
	v.id = t.id;
	for (const tubing::Point &p : t.points) {
		v.path.push_back({ p.x, p.z });
	}
	v.bore_mm = 10.0 * stock.bore;
	v.wall_mm = 10.0 * stock.wall;
	v.bend_mm = 10.0 * stock.bend;
	v.length_cm = 100.0 * tube.path.length();
	v.a = TubingView::End{ t.a.item, t.a.port, t.a.rim };
	v.b = TubingView::End{ t.b.item, t.b.port, t.b.rim };
	v.layer = t.layer;
	v.flexible = t.from >= 0 && !t.stem;
	v.from = t.from;
	v.to = t.to;
	if (t.stem) {
		// (Stage 100) a thermometer's stem: its own thick glass about its bore; its foot, where its thermometer stands in
		// a vessel, in that vessel (the picture's: traced within it as far as its rim)
		v.stem = true;
		const Item &owner = items[static_cast<size_t>(t.from)];
		if (const glass::Vessel *g = thermometer_of(owner); g != nullptr) {
			v.wall_mm = 5.0 * (g->stem_across - g->stem_bore);
			// (where the picture lifts it over a vessel it stands in front of, it turns no tighter than its thick glass
			// can: two of its outsides, where a fine bore's own bend, 2.3 mm, was under its glass's radius and that
			// stretch of it could not be made)
			v.bend_mm = 20.0 * g->stem_across;
			const Item *o = owner.place == Place::In && owner.stands_in >= 0 ? &items[static_cast<size_t>(owner.stands_in)] : nullptr;
			const glass::Vessel *go = o != nullptr && !o->glassware.empty() ? glass::find(o->glassware, o->nominal_ml) : nullptr;
			if (go != nullptr && go->height - go->floor > g->height) {
				v.a = TubingView::End{ owner.stands_in, g->height, go->height - go->floor - g->height };
			}
		}
	}
	const double section = tube.section();
	double at = 0.0;
	for (const CellId c : tube.cells) {
		const double volume = world().meta(c).volume;
		if (!(volume > 0.0)) {
			continue;
		}
		at += volume / section;
		TubingView::Slug s;
		s.to_cm = 100.0 * at;
		s.ml = volume * 1e6;
		const CellState &state = world().snapshot_cell(c);
		const bool holds = std::any_of(state.amount.begin(), state.amount.end(), [](int64_t a) { return a != 0; });
		if (holds) {
			s.holds = cell_layer(c);
			s.celsius = s.holds.celsius;
			s.liquid = s.holds.liquid_ml >= 0.5 * s.ml;
			const Thermal th = thermal_state(table(), state, &world().meta(c));
			s.kpa = th.defined ? th.pressure / 1000.0 : 0.0;
			v.liquid_ml += s.holds.liquid_ml;
		}
		v.slugs.push_back(std::move(s));
	}
	return v;
}

auto Lab::Impl::take_tubing(const std::string &id, std::string &why) -> bool {
	const int at = find_tubing(id);
	if (at < 0) {
		why = refuse("no_tubing", "there is no tubing \"{id}\"", { { "id", id } });
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	Tubing &t = tubings[static_cast<size_t>(at)];
	const Tube tube = world().tubes()[static_cast<size_t>(t.tube)];
	for (const bool end_b : { false, true }) {
		if (world().part_tube(t.tube, end_b) != Refusal::None) {
			why = refuse("cannot_parted_from_what_end", "\"{id}\" cannot be parted from what its end is in", { { "id", t.id } });
			return false;
		}
	}
	const double section = tube.section(), length = tube.path.length();
	double from = 0.0, spilled = 0.0;
	for (const CellId c : tube.cells) {
		if (tube.gel) {
			break; // (Stage 673) a gel is set in its glass: nothing of it runs out, and it leaves the world with it (`retired`)
		}
		const double span = world().meta(c).volume / section, middle = from + 0.5 * span;
		from += span;
		const CellState state = world().snapshot_cell(c);
		std::vector<SpeciesAmount> rest;
		CellState gas_left; // (Stage 117) the gas it keeps, alone
		gas_left.amount.assign(state.amount.size(), 0);
		bool gas = false;
		for (size_t s = state.amount.first(); s < state.amount.size(); s = state.amount.after(s)) {
			if (state.amount[s] <= 0) {
				continue;
			}
			if (table().species(SpeciesId{ static_cast<int32_t>(s) }).phase == Phase::Gas) {
				gas = true;
				gas_left.amount[s] = state.amount[s];
			} else {
				rest.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ state.amount[s] } });
			}
		}
		if (rest.empty()) {
			continue;
		}
		const tubing::End &end = middle <= 0.5 * length ? t.a : t.b;
		const double ml = liquid_m3(state, kelvin(c)) * 1e6;
		const double kelvin_was = kelvin(c);
		const Energy carried = gas ? enthalpy_carried(table(), rest, kelvin_was) : Energy{ state.energy };
		bool moved = false;
		for (const CellId to : { end.item >= 0 ? items[static_cast<size_t>(end.item)].cell : air, air }) {
			EdgeId edge;
			if (!moved && world().connect(c, to, HANDLED, &edge) == Refusal::None) {
				moved = world().transfer(edge, c, rest, carried) == Refusal::None;
				spilled += moved && to == air ? ml : 0.0;
				if (moved && !(to == air)) {
					touched.resize(items.size(), 0);
					touched[static_cast<size_t>(end.item)] = 1;
				}
			}
		}
		// (Stage 117) the gas left in a sealed span: its void grew by the liquid's volume, and a sealed span's energy
		// holds the room's pressure over its void (U + P_atm V), so the room's work on the gas (P_atm dV) comes in from
		// the mains, entropy-free: the gas stays at its temperature (else a trace of it held no energy a gas can: T3)
		double need_j = 0.0;
		if (moved && gas && mains.index >= 0 && energy_at(table(), gas_left, &world().meta(c), kelvin_was, need_j)) {
			const int64_t need = static_cast<int64_t>(std::llround(need_j / JOULE_PER_QUANTUM)) - world().snapshot_cell(c).energy;
			EdgeId work;
			if (need > 0 && world().connect(mains, c, PHASES_NONE, &work) == Refusal::None) {
				world().transfer(work, mains, {}, Energy{ need });
			}
		}
		// (Stage 98) and a span left with nothing in it is a void, which holds the room's work on all of it (P_atm V):
		// from the mains as well. Left with none, the gas of the span beside it, given the void's room as the tube is
		// put in order, paid for work it had never done: the world's entropy fell under hands at random on two syringes
		// of water and their hose (T2).
		if (moved && !gas && mains.index >= 0) {
			const int64_t need = static_cast<int64_t>(std::llround(world().room_pressure() * world().meta(c).volume / JOULE_PER_QUANTUM)) - world().snapshot_cell(c).energy;
			EdgeId work;
			if (need > 0 && world().connect(mains, c, PHASES_NONE, &work) == Refusal::None) {
				world().transfer(work, mains, {}, Energy{ need });
			}
		}
		mid_step = mid_step || moved;
	}
	if (!boundary(why)) {
		return false;
	}
	Snapshot out;
	if (world().retire_tube(t.tube, &out.cells) != Refusal::None) {
		why = refuse("cannot_leave_world", "\"{id}\" cannot leave the world", { { "id", t.id } });
		return false;
	}
	retired = plus(retired, totals(table(), out));
	if (spilled > 0.0) {
		note(Notice::Warning, t.id, text_of("%.1f mL ran out of ", spilled) + t.id + " onto the bench");
	}
	t.off = true;
	t.a = t.b = tubing::End{};
	read_view.valid = false;
	return true;
}
} // namespace lab
