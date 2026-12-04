// Leads by clicks (GAME_SPEC §13, Stage 110): a press on an instrument's jack (a multimeter's; Stage 151 a supply's)
// begins a lead from it (or takes off the lead on it); a press on an electrode then clips it there (its place to locate:
// "clip:zinc", the rod's top), or on another jack plugs it in there. (Stage 140) A press on a rod's clip begins a lead
// from the rod. Any other press lets a begun lead go.
#include "ui_kinds.hpp"

namespace lab {

auto Ui::Impl::press_lead(float x, float y) -> bool {
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &m = view.items[static_cast<size_t>(i)];
		if (const UiKind *kind = ui_kind(m.kind); kind == nullptr || kind->jacks == nullptr || m.place != "bench") { // (Stage 183) a kind with jacks
			continue;
		}
		for (const Jack &j : jacks_of(m.kind, rect(i))) {
			if (!j.r.has(x, y)) {
				continue;
			}
			const std::string jack = m.id + "." + j.name;
			if (!allowed_click("jack:" + jack)) {
				return true;
			}
			if (!lead_from.empty() && lead_from != jack) { // (a begun lead, from another jack: plugged in here)
				act({ { "do", "lead" }, { "a", lead_from }, { "b", jack } });
				lead_from.clear();
				return true;
			}
			for (const auto &[a, b] : view.leads) {
				if (a == jack || b == jack) { // a lead on it: taken off
					act({ { "do", "unlead" }, { "a", a }, { "b", b } });
					lead_from.clear();
					return true;
				}
			}
			lead_from = lead_from == jack ? std::string() : jack; // (pressed again: let go)
			return true;
		}
	}
	if (lead_from.empty()) {
		// (Stage 140) a press on a rod's clip (its top, where a lead clips on) begins a lead from the rod: two cells
		// joined rod to rod in series
		for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
			const ItemView &rod = view.items[static_cast<size_t>(i)];
			if (!rod_kind(rod.kind) || (rod.place != "bench" && rod.place != "in")) {
				continue;
			}
			const Rect r = rect(i);
			if (Rect{ r.x - 4.0f, r.y, r.w + 8.0f, 0.12f * r.h }.has(x, y) && allowed_click("clip:" + rod.id)) {
				lead_from = rod.id;
				return true;
			}
		}
		return false;
	}
	const std::string jack = lead_from;
	lead_from.clear();
	int at = item_at(x, y, -1, false, true); // (a rod stands in front of the vessel it is in)
	if (at < 0 || !rod_kind(view.items[static_cast<size_t>(at)].kind)) {
		at = item_at(x, y);
	}
	if (at < 0 || at >= supply_base || !rod_kind(view.items[static_cast<size_t>(at)].kind)) {
		return false; // (let go: the press is its own)
	}
	const std::string &rod = view.items[static_cast<size_t>(at)].id;
	if (rod == jack) {
		return true; // (the rod it began on: let go)
	}
	if (allowed_click("clip:" + rod)) {
		act({ { "do", "lead" }, { "a", rod }, { "b", jack } });
	}
	return true;
}

} // namespace lab
