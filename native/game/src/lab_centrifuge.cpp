// A bench centrifuge in the lab (GAME_SPEC §13 centrifuge, §6 Its field; Stage 468): what it holds, its lid, its
// run, and before each step the field and the windage on each tube it holds.
#include "lab_impl.hpp"
#include "kinds.hpp"
#include "lab/reasons.hpp"
#include "lab/scan.hpp"
#include "lab/spectro.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace lab {

namespace cf = centrifuge;

namespace {
constexpr double TICKS = chem::TICKS_PER_SECOND;
} // namespace

auto Lab::Impl::spun_s(const Item &m, int64_t tick) const -> double {
	return static_cast<double>(tick - m.spun_from) / TICKS;
}

auto Lab::Impl::turning(const Item &m) const -> bool {
	return m.run.running() && spun_s(m, world().ticks()) < cf::rests_at(m.run, rotor_of(m.kind));
}

auto Lab::Impl::imbalance_g(const Item &m) const -> double {
	// the sum of its tubes' masses round the rotor, each at its place's angle (GAME_SPEC §13 centrifuge, Unbalanced)
	double x = 0.0, y = 0.0;
	const std::vector<int> held = places_of(*this, m);
	for (size_t p = 0; p < held.size(); ++p) {
		if (held[p] < 0) {
			continue;
		}
		double g = 0.0, cm3 = 0.0;
		load_of(held[p], g, cm3);
		const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>(p) / static_cast<double>(held.size());
		x += g * chem::portable::cos(angle);
		y += g * chem::portable::sin(angle);
	}
	return chem::portable::hypot(x, y);
}

// `load` into a centrifuge (GAME_SPEC §13 centrifuge, Loaded)
auto Lab::Impl::load_centrifuge(const json &c, int holder, int thing, std::string &why) -> bool {
	const Item &m = items[static_cast<size_t>(holder)];
	Item &x = items[static_cast<size_t>(thing)];
	if (m.place != Place::Bench) {
		why = refuse("not_standing_bench_hold", "\"{id}\" is not standing on the bench to hold anything", { { "id", m.id } });
		return false;
	}
	if (!m.lid_open) {
		why = refuse("centrifuge_lid_shut", "\"{id}\"'s lid is shut: open it first", { { "id", m.id } });
		return false;
	}
	const bool ultra = m.kind != Kind::Centrifuge, analytical = m.kind == Kind::Analytical; // (Stage 546)
	if (x.glassware != (analytical ? "sector_cell" : ultra ? "ultracentrifuge_tube" : "centrifuge_tube")) {
		why = analytical ? refuse("analytical_takes_cells", "\"{id}\"'s rotor takes sector cells, and \"{id2}\" is not one", { { "id", m.id }, { "id2", x.id } })
				: ultra ? refuse("ultracentrifuge_takes_tubes", "\"{id}\"'s buckets take 5 mL ultracentrifuge tubes, and \"{id2}\" is not one", { { "id", m.id }, { "id2", x.id } })
					: refuse("centrifuge_takes_tubes", "\"{id}\" takes centrifuge tubes, and \"{id2}\" is not one", { { "id", m.id }, { "id2", x.id } });
		return false;
	}
	const std::vector<int> held = places_of(*this, m);
	int at = 0;
	if (c.contains("place")) {
		if (!c.at("place").is_number_integer() || c.at("place").get<int>() < 1 || c.at("place").get<int>() > static_cast<int>(held.size())) {
			why = refuse("rack_places_are", "\"{id}\"'s places are 1 to {value}", { { "id", m.id }, { "value", std::to_string(held.size()) } });
			return false;
		}
		at = c.at("place").get<int>();
		if (const int there = held[static_cast<size_t>(at - 1)]; there >= 0 && there != thing) {
			why = refuse("rack_place_holds", "place {value} of \"{id}\" holds \"{id2}\"", { { "value", std::to_string(at) }, { "id", m.id }, { "id2", items[static_cast<size_t>(there)].id } });
			return false;
		}
	} else {
		// (Stage 474) a hand puts it where it balances the load best: of the free places, the one that leaves the least
		// imbalance, the first of those alike (an empty rotor's first)
		double x0 = 0.0, y0 = 0.0, best = 0.0;
		for (size_t p = 0; p < held.size(); ++p) {
			if (held[p] >= 0 && held[p] != thing) {
				double g = 0.0, cm3 = 0.0;
				load_of(held[p], g, cm3);
				const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>(p) / static_cast<double>(held.size());
				x0 += g * chem::portable::cos(angle);
				y0 += g * chem::portable::sin(angle);
			}
		}
		double mine = 0.0, cm3 = 0.0;
		load_of(thing, mine, cm3);
		for (size_t p = 0; p < held.size(); ++p) {
			if (held[p] >= 0 && held[p] != thing) {
				continue;
			}
			const double angle = 2.0 * 3.14159265358979323846 * static_cast<double>(p) / static_cast<double>(held.size());
			const double off = chem::portable::hypot(x0 + mine * chem::portable::cos(angle), y0 + mine * chem::portable::sin(angle));
			if (at == 0 || off < best - 1e-9 * (mine + 1.0)) {
				at = static_cast<int>(p) + 1;
				best = off;
			}
		}
		if (at == 0) {
			why = refuse("rack_full", "\"{id}\" holds something at every place", { { "id", m.id } });
			return false;
		}
	}
	if (x.place == Place::Trash) {
		on_bench(x, why);
		return false;
	}
	if ((x.place != Place::Cabinet && x.place != Place::Bench && x.place != Place::Outbox && x.place != Place::In && x.place != Place::Held) || joined(x) || x.drains_to >= 0) {
		why = refuse("cannot_moved_joined_something_handed", "\"{id}\" cannot be moved as it is: it is joined to something, or handed in", { { "id", x.id } });
		return false;
	}
	if (x.pours_into >= 0) {
		why = refuse("pouring_set_upright_first", "\"{id}\" is pouring: set it upright first", { { "id", x.id } });
		return false;
	}
	if (const int fixed = fixed_under(thing); fixed >= 0) {
		why = refuse("cannot_moved_depends_where_stands", "\"{id}\" cannot be moved as it is: \"{id2}\" depends on where it stands", { { "id", x.id }, { "id2", items[static_cast<size_t>(fixed)].id } });
		return false;
	}
	if (x.stands_in >= 0 && x.place == Place::In && chamber_of(items[static_cast<size_t>(x.stands_in)]) != nullptr && !lifts(items[static_cast<size_t>(x.stands_in)], why)) {
		return false;
	}
	if (!take_off_drains(thing, why)) {
		return false;
	}
	// (Stage 508) its bucket's cap screwed on over it: the room's pressure is held in there, the chamber's vacuum outside
	if (ultra && !x.screwed && !set_control(x.id, "cap", 0.0, "player")) {
		why = refuse("not_room_s_pressure_yet_cannot", "\"{id}\" is not at the room's pressure yet: it cannot be capped as it is", { { "id", x.id } });
		return false;
	}
	forget_trash(x.id);
	leave_bath(thing);
	const Item was = x;
	x.place = Place::Held;
	x.col = x.row = -1;
	x.held_by = holder;
	x.held_at = at;
	leave_balances(thing, was);
	forget_walls(x); // (Stage 508: what its outside faces is another's)
	return true;
}

// `unload` from a centrifuge: beside it on the bench
auto Lab::Impl::unload_centrifuge(const json &c, int holder, std::string &why) -> bool {
	const std::vector<int> held = places_of(*this, items[static_cast<size_t>(holder)]);
	const Item m = items[static_cast<size_t>(holder)];
	if (!m.lid_open) {
		why = refuse("centrifuge_lid_shut", "\"{id}\"'s lid is shut: open it first", { { "id", m.id } });
		return false;
	}
	int thing = -1;
	if (c.contains("place")) {
		if (!c.at("place").is_number_integer() || c.at("place").get<int>() < 1 || c.at("place").get<int>() > static_cast<int>(held.size())) {
			why = refuse("rack_places_are", "\"{id}\"'s places are 1 to {value}", { { "id", m.id }, { "value", std::to_string(held.size()) } });
			return false;
		}
		thing = held[static_cast<size_t>(c.at("place").get<int>() - 1)];
	} else if (c.contains("item") && c.at("item").is_string()) {
		const int named = find(c.at("item").get<std::string>());
		thing = named >= 0 && std::find(held.begin(), held.end(), named) != held.end() ? named : -1;
	} else {
		why = refuse("unload_place_or_item", "an unload names a \"place\" or an \"item\"");
		return false;
	}
	if (thing < 0) {
		why = refuse("rack_holds_nothing_there", "\"{id}\" holds nothing there", { { "id", m.id } });
		return false;
	}
	Item &x = items[static_cast<size_t>(thing)];
	if (!set_beside(thing, m)) {
		why = refuse("no_room_beside", "there is no room on the bench beside \"{id}\"", { { "id", m.id } });
		return false;
	}
	x.held_by = -1;
	x.held_at = 0;
	forget_walls(x);
	// (Stage 1041) out of the rotor, its link to the chamber (or its windage's from the mains) goes with it, not at the next
	// step: a tube of one cell (a profile, no layers) holds it on its own cell, where the screen took it for a coolant's
	// (a condenser's picture, a strict step's dip missing the tube while the clock stood for it)
	if (x.windage.index >= 0) {
		world().disconnect(x.windage);
		x.windage = EdgeId{};
	}
	if (m.kind != Kind::Centrifuge && x.screwed) { // (Stage 508) out of its bucket, its cap with it
		set_control(x.id, "cap", 1.0, "player");
	}
	return true;
}

// `lid` (GAME_SPEC §13 centrifuge, The lid): opened only while the rotor is still
auto Lab::Impl::cmd_lid(const json &c, std::string &why) -> bool {
	int holder = -1;
	if (!instrument(c, nullptr, holder, why)) {
		return false;
	}
	if (!c.contains("open") || !c.at("open").is_boolean()) {
		why = refuse("lid_open_or_shut", "a lid is {{\"open\": true}} or {{\"open\": false}}");
		return false;
	}
	Item &m = items[static_cast<size_t>(holder)];
	const bool open = c.at("open").get<bool>();
	if (open && turning(m)) {
		why = refuse("centrifuge_lid_locked", "\"{id}\"'s lid is locked while its rotor turns", { { "id", m.id } });
		return false;
	}
	m.lid_open = open;
	return true;
}

// `spin` (GAME_SPEC §13 centrifuge, The run)
auto Lab::Impl::cmd_spin(const json &c, std::string &why) -> bool {
	int holder = -1;
	if (!instrument(c, nullptr, holder, why)) {
		return false;
	}
	Item &m = items[static_cast<size_t>(holder)];
	const cf::Rotor &r = rotor_of(m.kind);
	const double rpm = number(c, "rpm", -1.0);
	if (!(rpm >= r.least_rpm && rpm <= r.most_rpm) || std::fmod(rpm, r.step_rpm) != 0.0) {
		why = refuse("centrifuge_rpm_within", "a centrifuge is set to \"rpm\" from {value} to {value2}, in steps of {value3}",
				{ { "value", text_of("%.0f", r.least_rpm) }, { "value2", text_of("%.0f", r.most_rpm) }, { "value3", text_of("%.0f", r.step_rpm) } });
		return false;
	}
	double timer = 0.0;
	if (c.contains("seconds") && !c.at("seconds").is_null()) {
		timer = number(c, "seconds", -1.0);
		if (!(timer >= r.timer_least_s && timer <= r.timer_most_s)) {
			why = refuse("centrifuge_timer_within", "a centrifuge's timer is set to \"seconds\" from {value} to {value2} (none: continuous)",
					{ { "value", text_of("%.0f", r.timer_least_s) }, { "value2", text_of("%.0f", r.timer_most_s) } });
			return false;
		}
	}
	if (m.place != Place::Bench) {
		on_bench(m, why);
		return false;
	}
	if (m.lid_open) {
		why = refuse("centrifuge_lid_open", "\"{id}\"'s lid is open: its rotor starts only with it shut", { { "id", m.id } });
		return false;
	}
	if (turning(m)) {
		why = refuse("centrifuge_turning", "\"{id}\" is turning: stop it, and start it again once it is still", { { "id", m.id } });
		return false;
	}
	if (!boundary(why)) {
		return false;
	}
	start_spin(m, rpm, timer);
	return true;
}

// a run started (its lid shut, its rotor still): its speed and timer
auto Lab::Impl::start_spin(Item &m, double rpm, double timer) -> void {
	const cf::Rotor &r = rotor_of(m.kind);
	m.run = cf::Run{ rpm, timer, -1.0, false };
	m.spun_from = world().ticks();
	// (Unbalanced) over its shaking's grams it shakes, warned of; over its trip's its drive cuts out as it passes its least
	// speed on the way up, and it coasts down unbraked (the maker's "error -3-"): warned, never refused
	const double off = imbalance_g(m);
	if (off > r.trips_g) {
		m.run.stop_s = std::min(r.least_rpm, rpm) / r.run_up_rpm_s();
		m.run.coast = true;
		note(Notice::Warning, m.id, m.id + text_of(" is out of balance by %.1f g: its drive cut out", off) + (m.kind == Kind::Centrifuge ? " (error -3-)" : "") + ", and its rotor coasts to rest");
	} else if (off > r.shakes_g) {
		note(Notice::Warning, m.id, m.id + text_of(" is out of balance by %.1f g: it shakes as it turns", off));
	}
	// (Stage 508, GAME_SPEC §13 ultracentrifuge, Its rating) contents denser than its most speed is rated for: warned of
	if (r.rated_g_ml > 0.0) {
		double densest = 0.0;
		for (const int held : places_of(*this, m)) {
			if (held < 0) {
				continue;
			}
			const Item &x = items[static_cast<size_t>(held)];
			double g = 0.0, ml = 0.0;
			const auto weigh = [&](CellId cell) {
				const CellState &c = world().snapshot_cell(cell);
				double rho = 0.0;
				const double m3 = liquid_m3(c, kelvin(cell));
				if (m3 > 0.0 && chem::liquid_density(table(), c, kelvin(cell), rho)) {
					g += rho * m3 * 1e3;
					ml += m3 * 1e6;
				}
			};
			weigh(x.cell);
			for (const CellId c : layers_of(x)) {
				if (layered_cell(c)) {
					weigh(c);
				}
			}
			densest = ml > 0.0 ? std::max(densest, g / ml) : densest;
		}
		if (const double safe = r.rated_rpm(densest); rpm > safe) {
			note(Notice::Warning, m.id, m.id + text_of(" is set faster than its rotor is rated for with %.2f g/mL in its tubes", densest) + text_of(": %.0f rpm at most", std::floor(safe / r.step_rpm) * r.step_rpm));
		}
	}
}

// `stop` (GAME_SPEC §13 centrifuge, The run): it runs down, braked
auto Lab::Impl::cmd_stop(const json &c, std::string &why) -> bool {
	int holder = -1;
	if (!instrument(c, nullptr, holder, why)) {
		return false;
	}
	Item &m = items[static_cast<size_t>(holder)];
	const double now = spun_s(m, world().ticks());
	if (!m.run.running() || now >= cf::stops_at(m.run)) {
		why = refuse("centrifuge_not_running", "\"{id}\" is not running", { { "id", m.id } });
		return false;
	}
	m.run.stop_s = now;
	return true;
}

// (Stage 468) the ticks until a centrifuge's next event: its run-up's end, its timer's, its rest (§3, The step's length)
auto Lab::Impl::centrifuge_until() const -> int64_t {
	int64_t most = std::numeric_limits<int64_t>::max();
	for (const Item &m : items) {
		if (!spins(m.kind) || !m.run.running() || m.retired) {
			continue;
		}
		const double now = spun_s(m, world().ticks());
		const double next = cf::next_event(m.run, now, rotor_of(m.kind));
		if (next < cf::NEVER) {
			const double ticks = std::ceil((next - now) * TICKS);
			most = std::min(most, std::max<int64_t>(1, static_cast<int64_t>(std::min(ticks, 9.0e18))));
		}
	}
	return most;
}

// (Stage 468, GAME_SPEC §13 centrifuge, Its field and Windage) before each step: each held tube's field at the step's
// mean omega^2, and its windage from the mains; every other vessel at g. A rotor come to rest is still again
auto Lab::Impl::set_fields() -> void {
	const int64_t t0 = world().ticks(), t1 = t0 + sim->step_ticks();
	for (Item &m : items) {
		if (spins(m.kind) && m.run.running() && spun_s(m, t0) >= cf::rests_at(m.run, rotor_of(m.kind))) {
			m.run = cf::Run{};
		}
	}
	for (size_t i = 0; i < items.size(); ++i) {
		Item &x = items[i];
		if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0) {
			continue;
		}
		const Item *m = x.place == Place::Held && x.held_by >= 0 && x.held_by < static_cast<int>(items.size()) ? &items[static_cast<size_t>(x.held_by)] : nullptr;
		m = m != nullptr && spins(m->kind) ? m : nullptr;
		const cf::Rotor &r = rotor_of(m != nullptr ? m->kind : Kind::Centrifuge);
		const double omega2 = m != nullptr ? cf::mean_omega2(m->run, spun_s(*m, t0), spun_s(*m, t1), r) : 0.0;
		cf::Field f;
		if (omega2 > 0.0) {
			const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
			const double length_m = g != nullptr ? g->height * 1e-2 : 0.1;
			// (Stage 508) its surface's height: what is dissolved and what lies in it take their room too (until then its
			// liquid's alone, so a strong brine's surface was taken to stand further out than it does: 9 mm in 48)
			const Fill held = fill(x);
			const double liquid_m = g != nullptr && held.defined ? g->level(held.condensed * 1e6) * 1e-2 : 0.0;
			f = cf::field(omega2, liquid_m, 0.5 * length_m, r);
		} else {
			f = cf::Field{ chem::STANDARD_GRAVITY, 0.0 };
		}
		world().set_field(x.cell, f.surface, f.gradient);
		// windage: its work into its lowest layer from the mains, as (omega / omega_most)^3 of its most
		const double most2 = cf::omega2_of(r.most_rpm);
		const double watts = omega2 > 0.0 && knob_on(x, knobs::Knob::RotorWindage) ? r.windage_w * omega2 / most2 * std::sqrt(omega2 / most2) : 0.0;
		CellId lowest = x.cell;
		for (const CellId c : layers_of(x)) {
			lowest = layered_cell(c) ? c : lowest;
		}
		// (Stage 508) in an ultracentrifuge no air turns: its tube's heat goes to and from its chamber, at its set temperature
		if (r.chamber_w_k > 0.0) {
			if (x.windage.index >= 0 && world().edges()[static_cast<size_t>(x.windage.index)].b.index != lowest.index) {
				world().disconnect(x.windage);
				x.windage = EdgeId{};
			}
			if (x.windage.index < 0) {
				EdgeId edge;
				if (world().connect(m->cell, lowest, PHASES_NONE, &edge, r.chamber_w_k) == Refusal::None) {
					x.windage = edge;
				}
			}
			continue;
		}
		if (x.windage.index >= 0 && (watts == 0.0 || world().edges()[static_cast<size_t>(x.windage.index)].b.index != lowest.index)) {
			world().disconnect(x.windage);
			x.windage = EdgeId{};
		}
		if (watts > 0.0 && mains.index >= 0) {
			if (x.windage.index < 0) {
				EdgeId edge;
				if (world().connect(mains, lowest, PHASES_NONE, &edge) != Refusal::None) {
					continue;
				}
				x.windage = edge;
			}
			world().set_power(x.windage, watts);
		}
	}
}

// (Stage 546, GAME_SPEC §13 analytical ultracentrifuge, Its scan) the absorbance of the cell in its first place at each of the
// scan's radii, at its wavelength: Beer and Lambert's over the sector's 12 mm, of what is dissolved at that radius (its
// layers' own and their profiles: §6), the solvent's own taken off with the reference sector's
auto Lab::Impl::scan_of(const Item &m, std::vector<uint32_t> *seen) const -> std::vector<double> {
	std::vector<double> out;
	const cf::Rotor &r = rotor_of(m.kind);
	const std::vector<int> held = places_of(*this, m);
	if (held.empty() || held.front() < 0 || !m.run.running() || cf::rpm_at(m.run, spun_s(m, world().ticks()), r) < r.least_rpm) {
		return out;
	}
	const Item &x = items[static_cast<size_t>(held.front())];
	const glass::Vessel *g = glass::find(x.glassware, x.nominal_ml);
	const Fill f = fill(x);
	if (g == nullptr || !f.defined || !(f.condensed > 0.0)) {
		return out;
	}
	// (its columns, found again where the cells' joins changed since it last looked: a cache, nothing of its state)
	Simulation &column = const_cast<Simulation &>(*sim);
	const scan::Model &s = scan::model();
	struct Layer {
		CellId cell;
		double litres = 0.0, thick = 0.0, to = 0.0; // its liquid, its thickness, where its top stands over the column's floor (m)
		struct Solute {
			SpeciesId id;
			double even; // its absorbance were it even in the layer
			chem::optics::Spectrum all; // at every nanometre
		};
		std::vector<Solute> held; // each absorbing solute
	};
	std::vector<Layer> layers;
	std::vector<CellId> cells{ x.cell };
	const std::vector<CellId> under = layers_of(x);
	cells.insert(cells.end(), under.begin(), under.end());
	for (const CellId c : cells) {
		const CellState &state = world().snapshot_cell(c);
		Layer l{ c, chem::cell_liquid_volume(table(), state, volume_kelvin(c), true) * 1e3, column.layer_thickness(c), 0.0, {} };
		if (!(l.litres > 0.0) || !(l.thick > 0.0)) {
			continue;
		}
		for (size_t k = state.amount.first(); k < state.amount.size(); k = state.amount.after(k)) {
			const SpeciesId id{ static_cast<int32_t>(k) };
			if (state.amount[k] <= 0 || table().species(id).phase != Phase::Aqueous) {
				continue;
			}
			spectro::Sample sample;
			sample.path_cm = s.path_cm;
			sample.table = &table();
			sample.molar = { { id, static_cast<double>(state.amount[k]) * MOL_PER_QUANTUM / l.litres } };
			const chem::optics::Spectrum all = spectro::absorbance(sample);
			if (std::any_of(all.begin(), all.end(), [](double a) { return a > 0.0; })) {
				l.held.push_back(Layer::Solute{ id, spectro::absorbance_at(sample, all, m.nm), all });
			}
		}
		layers.push_back(std::move(l));
	}
	double to = 0.0;
	for (size_t k = layers.size(); k-- > 0;) {
		to += layers[k].thick;
		layers[k].to = to;
	}
	// a radius's height over the cell's floor
	const double foot_mm = (r.tip_m - g->floor * 1e-2) * 1e3;
	for (const double mm : scan::radii()) {
		const double over = (foot_mm - mm) * 1e-3;
		double a = -1.0;
		const bool coloured = seen != nullptr && out.size() % scan::SEEN_EVERY == 0;
		chem::optics::Spectrum through{};
		for (size_t k = layers.size(); k-- > 0 && over >= 0.0;) {
			const Layer &l = layers[k];
			if (over <= l.to) {
				a = 0.0;
				for (const Layer::Solute &solute : l.held) {
					const double here = column.profile(l.cell, solute.id, over - (l.to - l.thick));
					a += solute.even * here;
					for (size_t i = 0; coloured && i < through.size(); ++i) {
						through[i] += solute.all[i] * here;
					}
				}
				break;
			}
		}
		if (coloured) {
			seen->push_back(a >= 0.0 ? scan::seen_through(through) : 0u);
		}
		out.push_back(a);
	}
	return out;
}

// `scan` (GAME_SPEC §13 analytical ultracentrifuge, Its scan): its wavelength, and the radius its cursor reads
auto Lab::Impl::cmd_scan(const json &c, std::string &why) -> bool {
	int holder = -1;
	if (!instrument(c, nullptr, holder, why)) {
		return false;
	}
	Item &m = items[static_cast<size_t>(holder)];
	const scan::Model &s = scan::model();
	const double nm = c.contains("nm") ? std::round(number(c, "nm", -1.0)) : m.nm;
	const double mm = c.contains("mm") ? std::round(number(c, "mm", -1.0) * 100.0) / 100.0 : m.scan_mm;
	if (!(nm >= s.first_nm && nm <= s.last_nm) || !(mm >= s.inner_mm && mm <= s.outer_mm)) {
		why = refuse("scan_within", "a scan is set to \"nm\" from {value} to {value2} and \"mm\" from {value3} to {value4}",
				{ { "value", text_of("%.0f", s.first_nm) }, { "value2", text_of("%.0f", s.last_nm) }, { "value3", text_of("%.1f", s.inner_mm) }, { "value4", text_of("%.1f", s.outer_mm) } });
		return false;
	}
	m.nm = nm;
	m.scan_mm = mm;
	return true;
}

} // namespace lab
