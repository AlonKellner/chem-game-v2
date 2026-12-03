// Leads by clicks (GAME_SPEC §13, Stage 110): a press on a multimeter's jack begins a lead from it (or takes off the
// lead on it); a press on an electrode then clips it there (its place to locate: "clip:zinc", the rod's top). Any other
// press lets a begun lead go.
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::press_lead(float x, float y) -> bool {
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &m = view.items[static_cast<size_t>(i)];
		if (m.kind != "multimeter" || m.place != "bench") {
			continue;
		}
		const Rect r = rect(i);
		for (const bool v : { false, true }) {
			if (!meter_jack(r, v).has(x, y)) {
				continue;
			}
			const std::string jack = m.id + (v ? ".v" : ".com");
			if (!allowed_click("jack:" + jack)) {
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
		return false;
	}
	const std::string jack = lead_from;
	lead_from.clear();
	int at = item_at(x, y, -1, false, true); // (a rod stands in front of the vessel it is in)
	if (at < 0 || view.items[static_cast<size_t>(at)].kind != "electrode") {
		at = item_at(x, y);
	}
	if (at < 0 || at >= supply_base || view.items[static_cast<size_t>(at)].kind != "electrode") {
		return false; // (let go: the press is its own)
	}
	const std::string &rod = view.items[static_cast<size_t>(at)].id;
	if (allowed_click("clip:" + rod)) {
		act({ { "do", "lead" }, { "a", rod }, { "b", jack } });
	}
	return true;
}

} // namespace lab
