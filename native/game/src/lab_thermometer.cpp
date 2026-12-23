// a thermometer of mercury in glass (GAME_SPEC §13, A thermometer of mercury in glass; Stage 100): its bulb's glass
// that grows with its temperature, its stem (the core's tube, joined to the bulb, closed at its top) laid, followed
// and warmed by what is about it, its scale and what it reads (docs/TDD_100_LIQUID_IN_GLASS.md)
#include "lab_impl.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/reasons.hpp"

namespace lab {

namespace {

constexpr double GLASS_FROM = 293.15; // K: where a glass's size is its nominal one
constexpr double ICE = 273.15, STEAM = 373.15; // K: the two points a scale is made at
// its glass as a plunger of the bulb's cell: nothing rubs, it goes where it is held at once, and what holds it is far
// more than its mercury's pressure asks before the bulb bursts (the glassware's burst_kpa)
constexpr double GLASS_DRAG = 1.0, GLASS_HOLDS = 1.0e4; // N s/m, N
constexpr int STEM_CELLS = 16;

} // namespace

auto Lab::Impl::bulb_m3(const glass::Vessel &g, double kelvin) const -> double {
	return g.capacity() * 1e-6 * (1.0 + 3.0 * g.glass_grows * (kelvin - GLASS_FROM));
}

auto Lab::Impl::stem_of(int item) const -> int {
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (tubings[k].stem && !tubings[k].off && tubings[k].from == item) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

// The mercury a thermometer of this glass is filled with, mol: what puts its thread's end at its ice mark with all of
// it at the ice point (reckoned at the room's pressure). (Stage 370) A fact of its making: the opened table's, whatever
// the bench's model (with V1 off its thread stands where its 25 C volume puts it: at its 25 C mark).
auto Lab::Impl::thermometer_mol(const glass::Vessel &g) const -> double {
	const SpeciesTable &printed = opened_table != nullptr ? *opened_table : table();
	const double section = 0.25 * PI * g.stem_bore * g.stem_bore * 1e-4;
	return (bulb_m3(g, ICE) + section * g.ice_mark * 1e-2) / molar_volume_at(printed, printed.species(builtin::mercury), ICE);
}

// Where its thread ends, cm up the stem, with all of it at a temperature: its mercury's volume over its bulb's, the
// mercury at the pressure it stands at there (its end's push against nothing over it, and its own weight up to the
// end: a tenth of the room's, 4 parts in a million of its volume).
auto Lab::Impl::thread_at(const glass::Vessel &g, double kelvin, const SpeciesTable &t) const -> double {
	const SpeciesDef &hg = t.species(builtin::mercury);
	const double section = 0.25 * PI * g.stem_bore * g.stem_bore * 1e-4, molar = molar_volume_at(t, hg, kelvin), mol = thermometer_mol(g);
	const double density = 1e-9 * static_cast<double>(t.molar_mass_ug(builtin::mercury)) / molar; // kg/m^3
	const double push = std::max(-4.0 * liquid_wetting(t, hg.liquid, kelvin) / (g.stem_bore * 1e-2), 0.0); // Pa
	const double gives = compressibility(t, hg.liquid, kelvin);
	double thread = (mol * molar - bulb_m3(g, kelvin)) / section; // m
	for (int round = 0; round < 3; ++round) {
		const double pressure = push + density * chem::STANDARD_GRAVITY * (thread + 0.5 * (g.height - g.floor) * 1e-2);
		thread = (mol * molar * (1.0 - gives * (pressure - world().room_pressure())) - bulb_m3(g, kelvin)) / section;
	}
	return 100.0 * thread;
}

auto Lab::Impl::marks_of(const glass::Vessel &g) const -> Marks {
	static std::mutex guard;
	static std::map<std::pair<std::string, double>, Marks> kept;
	const std::lock_guard<std::mutex> lock(guard);
	const auto key = std::make_pair(g.kind, g.nominal_ml);
	auto found = kept.find(key);
	if (found == kept.end()) {
		// (Stage 370) its marks are printed on it: the opened table's, whatever the bench's model
		const SpeciesTable &printed = opened_table != nullptr ? *opened_table : table();
		found = kept.emplace(key, Marks{ thread_at(g, ICE, printed), thread_at(g, STEAM, printed) }).first;
	}
	return found->second;
}

// its thread's end, cm up the stem: where the mercury that reaches up from its bulb ends (the far end of the last
// stretch from the stem's foot that mercury fills: a droplet its vapour leaves higher up, in what is over the thread,
// is none of it)
auto Lab::Impl::thread_cm(const Item &x) const -> std::optional<double> {
	const int at = thermometer_of(x) != nullptr ? stem_of(static_cast<int>(&x - items.data())) : -1;
	if (at < 0) {
		return std::nullopt;
	}
	// (Stage 271, H8 off) a massless thermometer: its thread where all its mercury at what its bulb touches puts it
	if (!knob_on(x, knobs::Knob::ProbeCapacity)) {
		if (const std::optional<double> k = probe_k(x)) {
			return thread_at(*thermometer_of(x), *k, table());
		}
	}
	const Tube &tube = world().tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
	const SpeciesDef &hg = table().species(builtin::mercury);
	double along = 0.0, end = 0.0;
	for (const CellId c : tube.cells) {
		const double volume = world().meta(c).volume;
		if (!(volume > 0.0)) {
			continue;
		}
		double own = 0.0;
		const double mol = static_cast<double>(world().snapshot_cell(c).amount[static_cast<size_t>(builtin::mercury.index)]) * MOL_PER_QUANTUM;
		if (!world().temperature(c, own) || !(own > 0.0) || mol * molar_volume_at(table(), hg, own) < 0.5 * volume) {
			break;
		}
		along += volume / tube.section();
		end = along;
	}
	return 100.0 * end;
}

auto Lab::Impl::reads_c(const Item &x) const -> std::optional<double> {
	const glass::Vessel *g = thermometer_of(x);
	const std::optional<double> thread = g != nullptr ? thread_cm(x) : std::nullopt;
	if (!thread) {
		return std::nullopt;
	}
	const Marks marks = marks_of(*g);
	return 100.0 * (*thread - marks.ice) / (marks.steam - marks.ice);
}

// Where its stem lies on the bench: from its bulb's top straight up (cm: x from the bench's left, z over its lowest
// row's foot). Standing on the bench, over its footprint's middle; stood in a vessel, where the screen draws it
// (Ui::rect: the first a little left of that vessel's middle, the second right of it, a third at it). Off the
// bench, none.
auto Lab::Impl::stem_points(int index) const -> std::vector<tubing::Point> {
	const Item &x = items[static_cast<size_t>(index)];
	const glass::Vessel *g = thermometer_of(x);
	if (g == nullptr || x.retired || x.burst) {
		return {};
	}
	const double square = glass::square_cm();
	const auto foot = [&](const Item &on, double &at_x, double &at_z) {
		double lift = 0.0;
		for (const Item &o : items) {
			if (!o.retired && o.under == static_cast<int>(&on - items.data())) {
				lift = o.kind == Kind::Burner ? tubing::OVER_BURNER_CM : lift_on(o.kind, lift); // (Stage 184: a balance's, a well's, their entries')
			}
		}
		at_x = (static_cast<double>(on.col) + 0.5 * static_cast<double>(on.w)) * square;
		at_z = static_cast<double>(rows - (on.row + on.h)) * square + lift;
	};
	double at_x = 0.0, at_z = 0.0;
	if (x.place == Place::Bench) {
		foot(x, at_x, at_z);
	} else if (x.place == Place::In && x.stands_in >= 0 && items[static_cast<size_t>(x.stands_in)].place == Place::Bench) {
		const Item &o = items[static_cast<size_t>(x.stands_in)];
		const glass::Vessel *go = o.glassware.empty() ? nullptr : glass::find(o.glassware, o.nominal_ml);
		if (go == nullptr) {
			return {};
		}
		foot(o, at_x, at_z);
		int before = 0;
		for (int k = 0; k < index; ++k) {
			before += items[static_cast<size_t>(k)].stands_in == x.stands_in && items[static_cast<size_t>(k)].place == Place::In && !items[static_cast<size_t>(k)].retired ? 1 : 0;
		}
		at_x += ((before == 0 ? 0.28 : before == 1 ? 0.72 : 0.5) - 0.5) * 2.0 * go->widest();
		at_z += go->floor;
	} else {
		return {};
	}
	return { tubing::Point{ at_x, at_z + g->height }, tubing::Point{ at_x, at_z + g->height + g->stem_tall } };
}

// Its stem made: the tube, its mercury's thread in it (what its filling leaves over its bulb's, at the temperature it
// is at) and nothing over the thread, joined to the bulb at its top. `counted`: what it holds is the lab's from now
// (a thermometer taken from Supplies; one the bench is made with is in the world the lab begins from).
auto Lab::Impl::lay_stem(int index, bool counted, std::string &why) -> bool {
	const Item &x = items[static_cast<size_t>(index)];
	const glass::Vessel *g = thermometer_of(x);
	if (g == nullptr || stem_of(index) >= 0) {
		return true;
	}
	Tubing t;
	t.id = x.id + "~stem";
	t.from = index;
	t.stem = true;
	t.points = stem_points(index);
	if (t.points.empty()) { // (not on the bench: upright where it is, to be followed when it is put down)
		t.points = { tubing::Point{ 0.0, g->height }, tubing::Point{ 0.0, g->height + g->stem_tall } };
	}
	const double bore = g->stem_bore * 1e-2;
	Refusal refused = Refusal::None;
	t.tube = world().add_tube(t.id, tubing::plane_path(t.points, 0.0), bore, STEM_CELLS, &refused);
	if (t.tube < 0) {
		why = refuse("stem_cannot_made", "\"{id}\": its stem cannot be made: {value}", { { "id", x.id }, { "value", refusal_text(refused) } });
		return false;
	}
	const Tube tube = world().tubes()[static_cast<size_t>(t.tube)];
	const SpeciesDef &hg = table().species(builtin::mercury);
	const double now = kelvin(x.cell), molar = molar_volume_at(table(), hg, now);
	const double in_bulb = static_cast<double>(world().snapshot_cell(x.cell).amount[static_cast<size_t>(builtin::mercury.index)]) * MOL_PER_QUANTUM;
	// (colder than its scale's foot its thread is all in its bulb: a trace is left in the stem, to grow from)
	const double span = std::clamp((thermometer_mol(*g) - in_bulb) * molar, tube.section() * bore, 0.98 * tube.volume());
	std::vector<double> spans(tube.cells.size(), 0.0);
	spans[1] = span;
	spans[2] = tube.volume() - span;
	const size_t species = world().snapshot_cell(x.cell).amount.size();
	CellState thread{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) }, nothing = thread;
	thread.amount[static_cast<size_t>(builtin::mercury.index)] = std::llround(span / molar / MOL_PER_QUANTUM);
	double joule = 0.0;
	if (world().span_tube(t.tube, spans) != Refusal::None || !energy_at(table(), thread, &world().meta(tube.cells[1]), now, joule)) {
		world().retire_tube(t.tube);
		why = refuse("stem_s_mercury_has_no_state", "\"{id}\": its stem's mercury has no state", { { "id", x.id } });
		return false;
	}
	thread.energy = std::llround(joule / JOULE_PER_QUANTUM);
	nothing.energy = std::llround(world().room_pressure() * spans[2] / JOULE_PER_QUANTUM); // a void: E = P_room V
	if (world().supply(tube.cells[1], thread) != Refusal::None || world().supply(tube.cells[2], nothing) != Refusal::None ||
			world().join_tube(t.tube, false, x.cell, (g->height - g->floor) * 1e-2) != Refusal::None) {
		world().retire_tube(t.tube);
		why = refuse("stem_cannot_joined_bulb", "\"{id}\": its stem cannot be joined to its bulb", { { "id", x.id } });
		return false;
	}
	if (counted) {
		Snapshot in;
		in.cells.push_back(thread);
		in.cells.push_back(nothing);
		supplied = plus(supplied, totals(table(), in));
	}
	tubings.push_back(std::move(t));
	layer_tubings(standing());
	read_view.valid = false;
	return true;
}

// Its glass at its temperature: the bulb's volume held where that puts it.
auto Lab::Impl::fit_glass(const Item &x) -> bool {
	const glass::Vessel *g = thermometer_of(x);
	if (g == nullptr || x.plunges.index < 0 || x.burst || x.retired) {
		return g == nullptr;
	}
	double glass = 0.0;
	int rings = 0;
	for (const CellId ring : x.rings) {
		double k = 0.0;
		if (world().temperature(ring, k) && k > 0.0) {
			glass += k;
			++rings;
		}
	}
	glass = rings > 0 ? glass / rings : kelvin(x.cell);
	const double r = g->radius_inside(g->floor + 1e-3) * 1e-2, nominal = g->capacity() * 1e-6;
	const Piston &was = world().meta(x.cell).piston;
	Piston p;
	p.area = PI * r * r;
	p.friction = 0.0;
	p.drag = GLASS_DRAG;
	p.least = 0.9 * nominal;
	p.most = 1.1 * nominal;
	p.held = true;
	p.target = std::clamp(bulb_m3(*g, glass), p.least, p.most);
	p.hand_most = GLASS_HOLDS;
	p.work = x.plunges;
	p.force = was.force;
	p.pressure = was.pressure;
	p.moved = was.moved;
	p.travel = was.travel;
	p.worked = was.worked;
	if (was.area == p.area && was.held && was.target == p.target && was.work == p.work) {
		return true;
	}
	return world().set_piston(x.cell, p) == Refusal::None;
}

// Each step: every thermometer's glass at its temperature; each stretch of its thread to what is about its stem at its
// height, through the stem's glass (a cylinder about the bore: 2 pi k L / ln(r_o / r_i)) and the film outside it: the
// liquid of the vessel it stands in, that vessel's gas within its walls, or the room's air.
auto Lab::Impl::set_stems() -> void {
	for (size_t index = 0; index < items.size(); ++index) {
		Item &x = items[index];
		const glass::Vessel *g = thermometer_of(x);
		if (g == nullptr || x.retired || x.burst) {
			continue;
		}
		fit_glass(x);
		const int at = stem_of(static_cast<int>(index));
		if (at < 0) {
			continue;
		}
		const Tube &tube = world().tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
		const auto of_stem = [&](CellId c) { return std::find(tube.cells.begin(), tube.cells.end(), c) != tube.cells.end(); };
		if (!x.stem_found) { // (a lab loaded: its edges found from the world's)
			x.stem_found = true;
			const std::span<const Edge> edges = world().edges();
			for (size_t e = 0; e < edges.size(); ++e) {
				const Edge &edge = edges[e];
				if (!edge.open || edge.drain || edge.column || edge.phases != PHASES_NONE) {
					continue;
				}
				const CellId stem = of_stem(edge.a) ? edge.a : of_stem(edge.b) ? edge.b : CellId{}, other = stem == edge.a ? edge.b : edge.a;
				if (stem.index < 0 || of_stem(other) || other == world().gravity_cell() || other == world().surface_cell() || other == x.cell) {
					continue;
				}
				const size_t k = static_cast<size_t>(std::find(tube.cells.begin(), tube.cells.end(), stem) - tube.cells.begin());
				x.stem_faces.push_back(Item::Contact{ k, other, EdgeId{ static_cast<int32_t>(e) } });
			}
		}
		std::vector<double> wanted(x.stem_faces.size(), 0.0);
		const auto to = [&](size_t k, CellId other, double conductance) {
			for (size_t f = 0; f < x.stem_faces.size(); ++f) {
				if (x.stem_faces[f].ring == k && x.stem_faces[f].cell == other) {
					wanted[f] += conductance;
					return;
				}
			}
			EdgeId edge;
			if (world().connect(tube.cells[k], other, PHASES_NONE, &edge, 0.0) == Refusal::None) {
				x.stem_faces.push_back(Item::Contact{ k, other, edge });
				wanted.push_back(conductance);
			}
		};
		const bool on_bench = x.place == Place::Bench;
		const Item *o = x.place == Place::In && x.stands_in >= 0 ? &items[static_cast<size_t>(x.stands_in)] : nullptr;
		const glass::Vessel *go = o != nullptr && !o->glassware.empty() ? glass::find(o->glassware, o->nominal_ml) : nullptr;
		if (on_bench || go != nullptr) {
			// the vessel it stands in: its cells' heights over its base, from the bottom (as set_facings has them)
			std::vector<CellId> column;
			std::vector<std::pair<double, double>> span;
			double surface = 0.0;
			if (go != nullptr) {
				column.push_back(o->cell);
				for (const CellId c : layers_of(*o)) {
					column.push_back(c);
				}
				span.resize(column.size());
				const Shape outer = shape_with(x.stands_in, go);
				double below = 0.0;
				for (size_t k = column.size(); k-- > 0;) {
					const Fill f = fill_of(table(), world().snapshot_cell(column[k]), kelvin(column[k]), &world().open_meta());
					const double cm3 = f.defined ? f.condensed * 1e6 : 0.0;
					span[k] = { outer.level(below), outer.level(below + cm3) };
					below += cm3;
				}
				surface = outer.level(below);
			}
			const double room_k = world().meta(room).reservoir_temperature;
			const double r_o = 0.5 * g->stem_across * 1e-2, r_i = 0.5 * g->stem_bore * 1e-2;
			const double glass_a_metre = 2.0 * PI * g->glass_conducts / chem::portable::log(r_o / r_i); // W/K a metre of stem
			// a stretch's conductance to a fluid about it: its glass and the film outside in series
			const auto through = [&](double metres, double film) -> double { return metres > 0.0 && film > 0.0 ? 1.0 / (1.0 / (glass_a_metre * metres) + 1.0 / (film * 2.0 * PI * r_o * metres)) : 0.0; };
			double foot = go != nullptr ? go->floor + g->height : 0.0; // the stem's foot over the vessel's base, cm
			if (go != nullptr && lift_of(x) > 0.0) {
				foot += lift_of(x); // (Stage 900: held over its floor)
			}
			double along = 0.0; // cm up the stem
			for (size_t k = 0; k < tube.cells.size(); ++k) {
				const double volume = world().meta(tube.cells[k]).volume, from = along;
				along += 100.0 * volume / tube.section();
				double own = 0.0;
				if (!(volume > 0.0) || !world().temperature(tube.cells[k], own) || !(own > 0.0)) {
					continue; // (no stretch here, or nothing in it)
				}
				double left = along - from; // cm of it not yet given to something
				if (go != nullptr) {
					for (size_t c = 0; c < column.size(); ++c) {
						const double a = std::max(foot + from, span[c].first), b = std::min(foot + along, span[c].second);
						const double there = kelvin(column[c]);
						if (b > a && there > 0.0) {
							to(k, column[c], through((b - a) * 1e-2, walls::into_water(std::max((surface - go->floor) * 1e-2, 1e-3), own, there, &world().snapshot_cell(column[c]), &table())));
							left -= b - a;
						}
					}
					// over its liquid, within its walls: its gas
					const double a = std::max(foot + from, surface), b = std::min(foot + along, go->height);
					const double there = kelvin(o->cell);
					if (b > a && there > 0.0) {
						to(k, o->cell, through((b - a) * 1e-2, walls::into_air(std::max((go->height - surface) * 1e-2, 1e-3), own, there)));
						left -= b - a;
					}
				}
				if (left > 1e-9) {
					to(k, room, through(left * 1e-2, walls::into_air(std::max(g->stem_tall * 1e-2, 1e-3), own, room_k)));
				}
			}
		}
		for (size_t f = 0; f < x.stem_faces.size(); ++f) {
			if (world().edges()[static_cast<size_t>(x.stem_faces[f].edge.index)].conductance != wanted[f]) {
				world().set_conductance(x.stem_faces[f].edge, wanted[f]);
			}
		}
	}
}

// A stem follows its thermometer: where its bulb stands now, the same stem there (at a step's boundary).
auto Lab::Impl::follow_stems(std::string &why) -> bool {
	if (stems_busy) {
		return true;
	}
	bool moved = false;
	for (size_t k = 0; k < tubings.size(); ++k) {
		if (tubings[k].off || !tubings[k].stem) {
			continue;
		}
		if (Item &owner = items[static_cast<size_t>(tubings[k].from)]; owner.burst || owner.retired) {
			// its bulb broken, or gone: its stem with it, what it holds onto the bench (its cells' edges to what was about
			// it first: a tube leaves the world joined to nothing)
			if (!boundary(why)) {
				return false;
			}
			for (const Item::Contact &face : owner.stem_faces) {
				world().disconnect(face.edge);
			}
			owner.stem_faces.clear();
			if (tubings[k].off) {
				continue; // (the step that made the boundary saw to it)
			}
			const std::string id = tubings[k].id;
			stems_busy = true; // (what it spills makes a step's boundary, which comes here again)
			const bool taken = take_tubing(id, why);
			stems_busy = false;
			if (!taken) {
				return false;
			}
			moved = true;
			continue;
		}
		const std::vector<tubing::Point> now = stem_points(tubings[k].from);
		if (now.empty() || now == tubings[k].points) {
			continue;
		}
		if (!boundary(why)) {
			return false;
		}
		if (tubings[k].off || now == tubings[k].points) {
			continue;
		}
		if (world().bend_tube(tubings[k].tube, tubing::plane_path(now, 0.0)) != Refusal::None) {
			continue;
		}
		tubings[k].points = now;
		moved = true;
		read_view.valid = false;
	}
	if (moved) {
		layer_tubings(standing());
	}
	return true;
}

} // namespace lab
