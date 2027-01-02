// the trash: binning, freezing, retiring, its JSON (Stage 120: lab.cpp split by area, docs/TDD_120_LAB_SPLIT.md; GAME_SPEC §13)
#include "lab_impl.hpp"
#include "lab/reasons.hpp"
#include "state_tables.hpp"

namespace lab {

auto Lab::Impl::trash_at(const std::string &id) const -> int {
	for (size_t k = 0; k < trash.size(); ++k) {
		if (trash[k].id == id) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

auto Lab::Impl::names_trashed(const json &c, std::string &id) const -> bool {
	for (const char *key : { "item", "vessel", "burner", "from", "to", "over", "of", "part", "timer", "alarm", "circuit", "in" }) {
		if (c.contains(key) && c.at(key).is_string() && in_trash(c.at(key).get<std::string>())) {
			id = c.at(key).get<std::string>();
			return true;
		}
	}
	for (const char *key : { "items", "parts" }) {
		for (const json &name : c.contains(key) && c.at(key).is_array() ? c.at(key) : json::array()) {
			if (name.is_string() && in_trash(name.get<std::string>())) {
				id = name.get<std::string>();
				return true;
			}
		}
	}
	return false;
}

// (Stage 1199, GAME_SPEC §13.10) what a command that lifts or moves names (not where it goes: a clamped vessel is poured
// into and has things stood in it), clamped
auto Lab::Impl::names_clamped(const json &c, std::string &id) const -> bool {
	const auto clamped = [&](const json &name) {
		const int k = name.is_string() ? find(name.get<std::string>()) : -1;
		return k >= 0 && items[static_cast<size_t>(k)].clamped;
	};
	for (const char *key : { "item", "vessel" }) {
		if (c.contains(key) && clamped(c.at(key))) {
			id = c.at(key).get<std::string>();
			return true;
		}
	}
	for (const json &name : c.contains("items") && c.at("items").is_array() ? c.at("items") : json::array()) {
		if (clamped(name)) {
			id = name.get<std::string>();
			return true;
		}
	}
	return false;
}

auto Lab::Impl::bin_part(const std::string &id) -> void {
	const std::vector<std::string> held = held_by(parts, id);
	const auto inside = [&](const std::string &name) { return std::find(held.begin(), held.end(), name) != held.end(); };
	for (const Wire &w : wires) {
		if (inside(w.from) || inside(w.to)) {
			binned_wires.push_back(w);
		}
	}
	for (Rig r : rigs) {
		if (inside(r.from) || (r.control == "reset" && inside(r.item))) {
			r.seen = false; // its source's signal is off: it acts from its next change
			binned_rigs.push_back(r);
		}
	}
	std::erase_if(wires, [&](const Wire &w) { return inside(w.from) || inside(w.to); });
	std::erase_if(rigs, [&](const Rig &r) { return inside(r.from) || (r.control == "reset" && inside(r.item)); });
	std::erase_if(controls, [&](const ControlSetting &s) { return inside(s.item); });
	for (const std::string &name : held) {
		Part p = parts[static_cast<size_t>(find_part(name))];
		p.own = p.out = p.ringing = false;
		p.held = 0;
		p.last.reset();
		if (p.kind == PartKind::Controller) {
			drop_trial(name); // (Stage 39)
			retune(p, false);
			p.trying = false;
			p.gain = p.tau = p.theta = 0.0;
			p.pinned = 0;
			p.pinned_said = false;
		}
		binned.push_back(p);
		std::erase_if(parts, [&](const Part &q) { return q.id == name; });
	}
}

auto Lab::Impl::unbin_part(const std::string &id, bool scrapped) -> void {
	const std::vector<std::string> held = held_by(binned, id);
	for (const std::string &name : held) {
		if (!scrapped) {
			parts.push_back(binned[static_cast<size_t>(find_binned(name))]);
		}
		std::erase_if(binned, [&](const Part &q) { return q.id == name; });
	}
	// (an end that is nowhere, on the lab or in the trash, is gone)
	const auto live = [&](const std::string &name) { return find_part(name) >= 0 || (find(name) >= 0 && !in_trash(name)); };
	const auto gone = [&](const std::string &name) { return find_part(name) < 0 && find_binned(name) < 0 && find(name) < 0; };
	std::vector<int> tunes;
	for (const Wire &w : binned_wires) {
		if (live(w.from) && live(w.to)) {
			wires.push_back(w);
		}
	}
	for (const Rig &r : binned_rigs) {
		if (live(r.from) && live(r.item)) {
			rigs.push_back(r);
			const int from = find_part(r.from);
			if (r.follow && std::find(tunes.begin(), tunes.end(), from) == tunes.end()) {
				tunes.push_back(from);
			}
		}
	}
	std::erase_if(binned_wires, [&](const Wire &w) { return (live(w.from) && live(w.to)) || gone(w.from) || gone(w.to); });
	std::erase_if(binned_rigs, [&](const Rig &r) { return (live(r.from) && live(r.item)) || gone(r.from) || gone(r.item); });
	for (const int at : tunes) {
		if (parts[static_cast<size_t>(at)].watching) {
			tune(at);
		}
	}
}

auto Lab::Impl::forget_trash(const std::string &id) -> void {
	const bool was = std::any_of(trash.begin(), trash.end(), [&](const Binned &b) { return b.id == id && !b.part; });
	std::erase_if(trash, [&](const Binned &b) { return b.id == id; });
	if (const int at = find(id); was && at >= 0) {
		std::string no;
		freeze_item(items[static_cast<size_t>(at)], false, no);
	}
}

auto Lab::Impl::own_cells(const Item &x) const -> std::vector<CellId> {
	std::vector<CellId> out;
	if (x.cell.index >= 0 && !world().meta(x.cell).reservoir) {
		out.push_back(x.cell);
	}
	out.insert(out.end(), x.rings.begin(), x.rings.end());
	if (x.spirit.on) { // (Stage 124) a spirit burner's wick's top and bottle
		out.push_back(x.spirit.wick);
		out.push_back(x.spirit.fuel);
	}
	if (x.gas.on) { // (Stage 514) a Bunsen's main
		out.push_back(x.gas.main);
	}
	if (x.kind == Kind::Vessel && x.cell.index >= 0) {
		for (const CellId c : layers_of(x)) {
			out.push_back(c);
		}
	}
	return out;
}

auto Lab::Impl::freeze_item(Item &x, bool on, std::string &why) -> bool {
	if (!boundary(why)) {
		return false;
	}
	if (on && !x.flame_faces.empty()) { // (Stage 1839) taken off a flame and trashed in the same moment: its wall's edges to that flame are closed
		wash_walls(x, x.flame_from, nullptr, 0.0, 0.0); // at nothing, for a freeze's edges open again as they were closed, with the flame elsewhere
		x.flame_faces.clear();
		x.flame_from = CellId{};
	}
	for (const CellId c : own_cells(x)) {
		if (world().freeze(c, on) != Refusal::None) {
			why = refuse("cannot", "\"{id}\" cannot be {value}", { { "id", x.id }, { "value", (on ? "frozen" : "thawed") } });
			return false;
		}
	}
	read_view.valid = false;
	return true;
}

auto Lab::Impl::retire_item(Item &x, std::string &why) -> bool {
	if (!boundary(why)) {
		return false;
	}
	Snapshot out;
	for (const CellId c : own_cells(x)) {
		CellState left;
		if (world().retire(c, &left) != Refusal::None) {
			why = refuse("cannot_leave_world", "\"{id}\" cannot leave the world", { { "id", x.id } });
			return false;
		}
		out.cells.push_back(std::move(left));
	}
	retired = plus(retired, totals(table(), out));
	x.retired = true;
	x.place = Place::Trash;
	x.col = x.row = -1;
	read_view.valid = false;
	return true;
}

auto Lab::Impl::trim_trash() -> void {
	while (trash.size() > static_cast<size_t>(TRASH_MOST)) {
		const Binned oldest = trash.front();
		trash.erase(trash.begin());
		if (oldest.part) {
			unbin_part(oldest.id, true);
			note(Notice::Detail, "", "the trash is full: " + oldest.id + " left it for good");
		} else {
			std::string no;
			retire_item(items[static_cast<size_t>(find(oldest.id))], no);
			note(Notice::Detail, oldest.id, "the trash is full: " + oldest.id + " left the world");
		}
	}
}

auto Lab::Impl::trash_json(bool exact) const -> json {
	json out = links_json(binned, binned_wires, binned_rigs, exact);
	json list = json::array();
	for (const Binned &b : trash) {
		json o = json::object();
		state::binned_record().write(b, o, state::Ctx{ 1, exact });
		list.push_back(std::move(o));
	}
	out["list"] = list;
	return out;
}

auto Lab::Impl::trash_from(const json &j, std::string &why) -> bool {
	for (const json &x : j.at("list")) {
		Binned b;
		if (!x.is_object() || !state::binned_record().read(x, b, state::Ctx{}, why)) {
			return false;
		}
		trash.push_back(std::move(b));
	}
	if (!links_from(j, binned, binned_wires, binned_rigs, why)) {
		return false;
	}
	for (const Binned &b : trash) {
		const int i = find(b.id);
		if (b.part ? find_binned(b.id) < 0 : i < 0 || items[static_cast<size_t>(i)].place != Place::Trash) {
			why = refuse("save_s_trash_holds_which_not", "the save's trash holds \"{id}\", which is not in it", { { "id", b.id } });
			return false;
		}
	}
	return true;
}

} // namespace lab
