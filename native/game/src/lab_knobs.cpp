// The physics knobs in the lab (GAME_SPEC §13.19, Stages 269, 270; docs/TDD_269_KNOBS.md, docs/TDD_270_KNOBS_B.md): an item's knob resolved (its
// own, its bench's, on), the masks they make set at the step's head, and the `knob` command. A knob never writes
// state: off holds a process off along an edge (the kernel's masks, §4.7) or sets a rate or a limit the lab already sets
#include "lab_impl.hpp"

namespace lab {

using knobs::Knob;

auto Lab::Impl::knob_on(const Item &x, Knob k) const -> bool {
	if (knobs.empty() && x.knobs.empty()) {
		return true; // (every lab but one with knobs set: nothing to look up)
	}
	const char *id = knobs::id_of(k);
	if (const auto own = x.knobs.find(id); own != x.knobs.end()) {
		return own->second;
	}
	const auto bench = knobs.find(id);
	return bench == knobs.end() || bench->second;
}

auto Lab::Impl::any_knob() const -> bool {
	if (!knobs.empty()) {
		return true;
	}
	for (const Item &x : items) {
		if (!x.knobs.empty()) {
			return true;
		}
	}
	return false;
}

// (W2) a bell jar's pump: its glassware's efficiency, or an ideal pump's
auto Lab::Impl::pump_efficiency(const Item &jar) const -> double {
	const glass::Vessel *g = chamber_of(jar);
	return g == nullptr || !knob_on(jar, Knob::PumpEfficiency) ? 1.0 : g->pump_efficiency;
}

// (Stage 271) a vessel's wall's knobs off, as set_walls works its walls out at
auto Lab::Impl::wall_knobs(const Item &x) const -> uint32_t {
	if (knobs.empty() && x.knobs.empty()) {
		return 0;
	}
	return (knob_on(x, Knob::WallCapacity) ? 0u : WALL_MASSLESS) | (knob_on(x, Knob::WallConduction) ? 0u : WALL_GLASS) |
		(knob_on(x, Knob::WallFilm) ? 0u : WALL_FILM) | (knob_on(x, Knob::BoilFloor) ? 0u : WALL_NO_BOIL);
}

// (Stage 271, H2 off) a massless ring's temperature: steady between what it touches, each by the conductance it has
// to it (its own along the glass aside, and the room's where nothing is lost to it: H1 off); touching nothing, its own
auto Lab::Impl::massless_k(const Item &x, size_t ring) const -> double {
	const World &w = world();
	const CellId r = x.rings[ring];
	const bool lossless = !knob_on(x, Knob::LossRoom);
	double g = 0.0, gt = 0.0;
	for (const int32_t e : w.edges_of(r)) {
		const Edge &edge = w.edges()[static_cast<size_t>(e)];
		const CellId other = edge.a == r ? edge.b : edge.a;
		if (!edge.open || edge.phases != PHASES_NONE || !(edge.conductance > 0.0) || std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end() ||
			(lossless && (other == room || other == air))) {
			continue;
		}
		double t = 0.0;
		if (w.temperature(other, t) && t > 0.0) {
			g += edge.conductance;
			gt += edge.conductance * t;
		}
	}
	double own = 0.0;
	w.temperature(r, own);
	return g > 0.0 ? gt / g : own;
}

// (Stage 271, H6 off) the lab's bath: a reservoir at the room's temperature, made at the first vessel held isothermal
auto Lab::Impl::bath_cell(bool make) -> CellId {
	static const std::string NAME = "(thermostat)";
	World &w = world();
	if (bath.index >= 0 && bath.index < w.cell_count() && w.cell_name(bath) == NAME) {
		return bath;
	}
	bath = CellId{};
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		if (w.cell_name(CellId{ c }) == NAME) {
			return bath = CellId{ c };
		}
	}
	if (make) {
		CellMeta m;
		m.reservoir = true;
		m.reservoir_temperature = w.meta(room).reservoir_temperature;
		bath = w.add_cell(NAME, m);
	}
	return bath;
}

namespace {

// a vessel's column: its cell and its layers
std::vector<CellId> column_cells(CellId top, const std::vector<CellId> &layers) {
	std::vector<CellId> column{ top };
	column.insert(column.end(), layers.begin(), layers.end());
	return column;
}

// the edge between two cells of no phase that is no column's nor a drain's, or none
EdgeId heat_edge(const World &w, CellId a, CellId b) {
	for (const int32_t e : w.edges_of(a)) {
		const Edge &edge = w.edges()[static_cast<size_t>(e)];
		if ((edge.a == b || edge.b == b) && edge.phases == PHASES_NONE && !edge.column && !edge.drain) {
			return EdgeId{ e };
		}
	}
	return EdgeId{};
}

} // namespace

// (Stage 271, H2 off) a massless wall: each of its rings passes on what crosses it, from the cells of its column it
// touches to the cells outside it touches (the room, the vessel it stands in, a flame), as the ring taken out of the
// network would (the star's elimination: g_c g_x / the ring's whole conductance), by an edge from each such cell of its
// column to each such cell outside, made at its first need; what one ring passes between two of its column's cells,
// or between two outside it, is left out (its column's cells conduct between themselves). On again, those edges carry
// nothing. Its rings' own edges are held off by set_knobs' masks: the glass keeps the temperature it had
auto Lab::Impl::set_bypass() -> void {
	World &w = world();
	std::vector<char> outside(static_cast<size_t>(w.cell_count()), 0); // what a vessel's wall joins its column to
	outside[static_cast<size_t>(room.index)] = 1;
	outside[static_cast<size_t>(air.index)] = 1;
	for (const Item &o : items) {
		if (o.retired || o.cell.index < 0) {
			continue;
		}
		if (o.kind == Kind::Burner) {
			outside[static_cast<size_t>(o.cell.index)] = 1;
		} else if (o.kind == Kind::Vessel) {
			for (const CellId c : column_cells(o.cell, layers_of(o))) {
				outside[static_cast<size_t>(c.index)] = 1;
			}
		}
	}
	for (const Item &x : items) {
		if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0 || x.rings.empty() || w.meta(x.cell).frozen) {
			continue;
		}
		const bool massless = !knob_on(x, Knob::WallCapacity) && (thermometer_of(x) == nullptr || knob_on(x, Knob::ProbeCapacity));
		const bool lossless = !knob_on(x, Knob::LossRoom);
		const std::vector<CellId> column = column_cells(x.cell, layers_of(x));
		const auto in_column = [&](CellId c) { return std::find(column.begin(), column.end(), c) != column.end(); };
		std::map<std::pair<int32_t, int32_t>, double> want; // {its column's cell, a cell outside}: W/K
		for (size_t k = 0; massless && k < x.rings.size(); ++k) {
			const CellId r = x.rings[k];
			double whole = 0.0;
			std::vector<std::pair<CellId, double>> in, out;
			for (const int32_t e : w.edges_of(r)) {
				const Edge &edge = w.edges()[static_cast<size_t>(e)];
				const CellId other = edge.a == r ? edge.b : edge.a;
				if (!edge.open || edge.phases != PHASES_NONE || edge.column || edge.drain || !(edge.conductance > 0.0) ||
					std::find(x.rings.begin(), x.rings.end(), other) != x.rings.end() || (lossless && (other == room || other == air))) {
					continue;
				}
				whole += edge.conductance;
				(in_column(other) ? in : out).emplace_back(other, edge.conductance);
			}
			for (const auto &[c, gc] : in) {
				for (const auto &[o, go] : out) {
					want[{ c.index, o.index }] += gc * go / whole;
				}
			}
		}
		// the edges that join them: each found and set (one wanted no longer: nothing), one wanted and missing made
		for (const CellId c : column) {
			const std::vector<int32_t> its(w.edges_of(c).begin(), w.edges_of(c).end());
			for (const int32_t e : its) {
				const Edge &edge = w.edges()[static_cast<size_t>(e)];
				const CellId other = edge.a == c ? edge.b : edge.a;
				if (edge.phases != PHASES_NONE || edge.column || edge.drain || in_column(other) || other.index >= static_cast<int32_t>(outside.size()) ||
					!outside[static_cast<size_t>(other.index)]) {
					continue;
				}
				const auto wanted = want.find({ c.index, other.index });
				const double g = wanted == want.end() ? 0.0 : wanted->second;
				if (wanted != want.end()) {
					want.erase(wanted);
				}
				if (edge.conductance != g && edge.open) {
					w.set_conductance(EdgeId{ e }, g);
				}
			}
		}
		for (const auto &[pair, g] : want) {
			if (g > 0.0) {
				w.connect(CellId{ pair.first }, CellId{ pair.second }, PHASES_NONE, nullptr, g);
			}
		}
	}
}

// (Stage 271, H6 off) each layer of an isothermal vessel joined to the lab's bath by an ideal joint; on again, the
// joint carries nothing (the bath, once made, stays: a reservoir holds what it took)
auto Lab::Impl::set_bath() -> void {
	World &w = world();
	CellId b = CellId{};
	for (const Item &x : items) {
		if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0 || w.meta(x.cell).frozen || thermometer_of(x) != nullptr) {
			continue;
		}
		const bool iso = !knob_on(x, Knob::ReactionHeat);
		if (b.index < 0) {
			b = bath_cell(iso);
			if (b.index < 0) {
				continue; // (no bath, none wanted)
			}
		}
		for (const CellId c : column_cells(x.cell, layers_of(x))) {
			const EdgeId e = heat_edge(w, c, b);
			const double g = iso ? IDEAL_W_K : 0.0;
			if (e.index < 0) {
				if (iso) {
					w.connect(c, b, PHASES_NONE, nullptr, g);
				}
			} else if (w.edges()[static_cast<size_t>(e.index)].conductance != g) {
				w.set_conductance(e, g);
			}
		}
	}
}

// (Stage 271, H8 off) a massless thermometer's temperature: what its bulb's glass and cell touch outside itself (its
// stem aside), each by its conductance; touching nothing, none
auto Lab::Impl::probe_k(const Item &x) const -> std::optional<double> {
	const World &w = world();
	std::vector<CellId> bulb = column_cells(x.cell, layers_of(x));
	bulb.insert(bulb.end(), x.rings.begin(), x.rings.end());
	std::vector<CellId> own = bulb;
	if (const int at = stem_of(static_cast<int>(&x - items.data())); at >= 0) {
		const Tube &tube = w.tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
		own.insert(own.end(), tube.cells.begin(), tube.cells.end());
	}
	const auto mine = [&](CellId c) { return std::find(own.begin(), own.end(), c) != own.end(); };
	double g = 0.0, gt = 0.0;
	for (const CellId c : bulb) {
		for (const int32_t e : w.edges_of(c)) {
			const Edge &edge = w.edges()[static_cast<size_t>(e)];
			const CellId other = edge.a == c ? edge.b : edge.a;
			double t = 0.0;
			if (edge.open && edge.phases == PHASES_NONE && edge.conductance > 0.0 && !mine(other) && w.temperature(other, t) && t > 0.0) {
				g += edge.conductance;
				gt += edge.conductance * t;
			}
		}
	}
	return g > 0.0 ? std::optional<double>(gt / g) : std::nullopt;
}

// At the step's head, after every pass that sets the world (its edges as they stand this step): what the knobs hold off
// along each edge. A lab with no knob set, and none set before, passes by
auto Lab::Impl::set_knobs() -> void {
	if (!knobbed && !any_knob()) {
		return;
	}
	World &w = world();
	// (Stage 271) a massless wall's edges past its rings, an isothermal vessel's bath: their conductances each step (what
	// they join moves), the edges made first (the masks below see them)
	set_bypass();
	set_bath();
	const std::array<uint64_t, 3> now{ w.topology_version(), static_cast<uint64_t>(w.edges().size()), knob_revision };
	if (now != knobs_were) {
		std::vector<uint16_t> want(w.edges().size(), 0);
		const uint16_t heat = process_bit(Process::Heat), work = process_bit(Process::Work);
		for (const Item &x : items) {
			if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0) {
				continue;
			}
			// (H1 off) an adiabatic outside: no heat along any edge from its cells (its column, its rings) to the room or
			// its air, by its wall's outside, its mouth or a bare cell's loss
			if (!knob_on(x, Knob::LossRoom)) {
				std::vector<CellId> cells{ x.cell };
				for (const CellId c : layers_of(x)) {
					cells.push_back(c);
				}
				cells.insert(cells.end(), x.rings.begin(), x.rings.end());
				for (const CellId c : cells) {
					for (const int32_t e : w.edges_of(c)) {
						const Edge &edge = w.edges()[static_cast<size_t>(e)];
						const CellId other = edge.a == c ? edge.b : edge.a;
						if (other == room || other == air) {
							want[static_cast<size_t>(e)] |= heat;
						}
					}
				}
			}
			// (H7 off) its stirrer mixes, and none of its work warms it
			if (!knob_on(x, Knob::StirHeat) && x.stirs.index >= 0 && static_cast<size_t>(x.stirs.index) < want.size()) {
				want[static_cast<size_t>(x.stirs.index)] |= work;
			}
			// (Stage 271) H2 off, its glass holds no heat: no heat along any edge of its rings (set_bypass passes it on);
			// H8 off, a thermometer takes none: no heat along any edge of its cells, its glass's, its stem's
			const bool probe = thermometer_of(x) != nullptr && !knob_on(x, Knob::ProbeCapacity);
			if (probe || !knob_on(x, Knob::WallCapacity)) {
				std::vector<CellId> cells(x.rings.begin(), x.rings.end());
				if (probe) {
					cells.push_back(x.cell);
					for (const CellId c : layers_of(x)) {
						cells.push_back(c);
					}
					if (const int at = stem_of(static_cast<int>(&x - items.data())); at >= 0) {
						const Tube &tube = w.tubes()[static_cast<size_t>(tubings[static_cast<size_t>(at)].tube)];
						cells.insert(cells.end(), tube.cells.begin(), tube.cells.end());
					}
				}
				for (const CellId c : cells) {
					for (const int32_t e : w.edges_of(c)) {
						want[static_cast<size_t>(e)] |= heat;
					}
				}
			}
		}
		// (Stage 271, H9 off) a spirit burner under a vessel: neither its plume nor its light loses heat (set_spirits gives
		// both to the vessel's floor)
		for (const Item &x : items) {
			if (x.spirit.on && !x.retired && x.under >= 0 && x.heats.index >= 0 && !knob_on(x, Knob::BurnerLosses)) {
				for (const EdgeId e : { x.spirit.plume, x.spirit.radiates }) {
					if (e.index >= 0 && static_cast<size_t>(e.index) < want.size()) {
						want[static_cast<size_t>(e.index)] |= heat;
					}
				}
			}
		}
		// (Stage 270) the ideal limits each vessel's rates are read at, in its cell and its layers (a layer grown in the
		// step takes its column's)
		static constexpr std::pair<Knob, Ideal> LIMITS[] = { { Knob::Transport, Ideal::Transport }, { Knob::Nucleation, Ideal::Barrier },
			{ Knob::Secondary, Ideal::Secondary }, { Knob::Bubbling, Ideal::Bubbling }, { Knob::Column, Ideal::Mixed }, { Knob::Diffusion, Ideal::Diffusion } };
		for (const Item &x : items) {
			if (x.kind != Kind::Vessel || x.retired || x.cell.index < 0) {
				continue;
			}
			uint16_t ideal = 0;
			for (const auto &[k, i] : LIMITS) {
				ideal |= knob_on(x, k) ? uint16_t{ 0 } : ideal_bit(i);
			}
			std::vector<CellId> cells{ x.cell };
			for (const CellId c : layers_of(x)) {
				cells.push_back(c);
			}
			for (const CellId c : cells) {
				if (w.meta(c).ideal != ideal) {
					w.set_ideal(c, ideal);
				}
			}
			// (M8) a split vessel's sides held as its rods and its knob say, where they are not (a divider holds its own)
			const std::vector<std::vector<CellId>> chains = split_share(x) > 0.0 ? chains_of(x) : std::vector<std::vector<CellId>>{};
			if (!chains.empty() && !chains.front().empty() && !(w.meta(chains.front().front()).divider.thickness > 0.0)) {
				const bool held = sides_held(static_cast<int>(&x - items.data()));
				if (w.meta(chains.front().front()).held != held) {
					sim->hold_sides(x.cell, held);
				}
			}
		}
		for (size_t e = 0; e < want.size(); ++e) {
			if (w.edges()[e].off != want[e]) {
				w.set_edge_off(EdgeId{ static_cast<int32_t>(e) }, want[e]);
			}
		}
		knobs_were = now;
	}
	// (W2) a pump running at what its knob says
	for (Item &x : items) {
		if (x.pumping && x.pump.index >= 0 && x.pump_work.index >= 0) {
			const Edge &e = w.edges()[static_cast<size_t>(x.pump.index)];
			const double eff = pump_efficiency(x);
			if (e.pump_efficiency != eff) {
				w.set_pump(x.pump, e.pump, e.pump_least, eff, x.pump_work);
			}
		}
	}
	knobbed = any_knob();
}

// `knob` (GAME_SPEC §13.19): {"do": "knob", "id", "on", "item"?}. The bench's, or an item's own over it. What is kept is
// what differs from on: the bench's knobs only those off, an item's not one on where the bench's is on too (a bench's
// set on again takes its items' on with it). The screen holds a published level's (its rules); the lab takes any
static_assert(knobs::KNOBS == std::size(knobs::KNOB_IDS));
bool Lab::Impl::cmd_knob(const json &c, std::string &why) {
	const std::string id = c.contains("id") && c.at("id").is_string() ? c.at("id").get<std::string>() : std::string();
	if (knobs::find(id) == nullptr) {
		why = refuse("no_such_knob", "no knob \"{id}\" (data/knobs.json)", { { "id", id } });
		return false;
	}
	if (!c.contains("on") || !c.at("on").is_boolean()) {
		why = refuse("knob_is_on_or_off", "a knob is on or off: {{\"on\": true or false}}");
		return false;
	}
	const bool on = c.at("on").get<bool>();
	if (c.contains("item")) {
		const int k = c.at("item").is_string() ? find(c.at("item").get<std::string>()) : -1;
		if (k < 0) {
			why = refuse("no_such_item_knob", "there is no such item to set a knob on: {value}", { { "value", c.at("item").dump() } });
			return false;
		}
		Item &x = items[static_cast<size_t>(k)];
		if (on && knobs.count(id) == 0) {
			x.knobs.erase(id);
		} else {
			x.knobs[id] = on;
		}
	} else if (on) {
		knobs.erase(id);
		for (Item &x : items) {
			const auto own = x.knobs.find(id);
			if (own != x.knobs.end() && own->second) {
				x.knobs.erase(own);
			}
		}
	} else {
		knobs[id] = false;
	}
	++knob_revision;
	knobbed = true;
	return true;
}

// `preset` (GAME_SPEC §13.19, Stage 271): {"do": "preset", "id", "on", "item"?}: each of its knobs set as `knob` sets it
bool Lab::Impl::cmd_preset(const json &c, std::string &why) {
	const std::string id = c.contains("id") && c.at("id").is_string() ? c.at("id").get<std::string>() : std::string();
	const knobs::Preset *p = knobs::find_preset(id);
	if (p == nullptr) {
		why = refuse("no_such_preset", "no preset \"{id}\" (data/knobs.json)", { { "id", id } });
		return false;
	}
	if (!c.contains("on") || !c.at("on").is_boolean()) {
		why = refuse("knob_is_on_or_off", "a knob is on or off: {{\"on\": true or false}}");
		return false;
	}
	for (const std::string &k : p->off) {
		json one{ { "id", k }, { "on", c.at("on") } };
		if (c.contains("item")) {
			one["item"] = c.at("item");
		}
		if (!cmd_knob(one, why)) {
			return false;
		}
	}
	return true;
}

} // namespace lab
