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

// At the step's head, after every pass that sets the world (its edges as they stand this step): what the knobs hold off
// along each edge. A lab with no knob set, and none set before, passes by
auto Lab::Impl::set_knobs() -> void {
	if (!knobbed && !any_knob()) {
		return;
	}
	World &w = world();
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

} // namespace lab
