// Accessibility on the screen (Stage 262, GAME_SPEC §13.18; §18 D28; docs/TDD_262_ACCESSIBILITY.md): the element tree,
// made from the screen's own names (what Ui::locate finds), the rectangles they are found at and what is painted in
// them; each element's group the screen's region it lies in; an element under an open panel, or on a layer a press
// does not reach (the list over the lab, the closing question over everything), left out.
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <set>

namespace lab {

namespace {

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

// the screen's layers, the top one taking every press
enum Layer : int { LabLayer = 0, ListLayer = 1, ReplayLayer = 2, QuestionLayer = 3 };

Layer layer_of(std::string_view name) {
	if (name == "journal:keep" || name == "journal:discard") {
		return QuestionLayer;
	}
	if (name == "replay:play" || name == "replay:speed" || name == "replay:back" || name == "replay:track" || name == "replay:next") {
		return ReplayLayer;
	}
	for (const char *p : { "menu:", "experiment:", "experiments:", "trust:", "packs:", "settings:", "library:", "compare:", "side:", "replay:" }) {
		if (starts(name, p)) {
			return ListLayer;
		}
	}
	return LabLayer;
}

// a name's role, by its family
a11y::Role role_of(std::string_view name) {
	using a11y::Role;
	if (starts(name, "tab:") || (starts(name, "notebook:") && (name == "notebook:notes" || name == "notebook:calc" || name == "notebook:ref" || name == "notebook:plan" || name == "notebook:export"))) {
		return Role::Tab;
	}
	if (name.find('@') != std::string_view::npos || starts(name, "speed:")) {
		return Role::Slider;
	}
	for (const char *f : { "search:", "experiments:search", "packs:name", "author:name", "panel:amount", "notebook:write:", "notebook:calc:field:", "notebook:plan:target",
		     "notebook:plan:grams", "notebook:plan:purity", "library:filter", "settings:name", "edit:name", "edit:says", "edit:seconds", "edit:value", "volts:", "amps:" }) {
		if (starts(name, f)) {
			return Role::TextField;
		}
	}
	if (starts(name, "experiment:") || starts(name, "library:row:") || starts(name, "library:chapter:") || starts(name, "compare:row:") || starts(name, "slot:")) {
		return Role::Row;
	}
	if (starts(name, "item:") || starts(name, "drawer:") || (starts(name, "tubing:") && name != "tubing:new" && name.find(":off") == std::string_view::npos)) {
		return Role::Item;
	}
	if (name == "cabinet" || name == "trash" || name == "outbox" || name == "notebook" || name == "notices") {
		return Role::Region;
	}
	return Role::Button;
}

// a name the tree leaves to another (where a press means what its own does): a region's scrolling, a valued name's
// other places, a journal's row by its journal (the library's row says it)
bool left_out(std::string_view name) {
	return name == "cabinet:scroll" || name == "experiments:scroll" || starts(name, "experiments:bar") || starts(name, "inner:") || starts(name, "square:") ||
			(starts(name, "replay:") && layer_of(name) == ListLayer);
}

} // namespace

auto Ui::Impl::a11y_layer() const -> int {
	if (!keep_question.empty()) {
		return QuestionLayer;
	}
	if (replaying) {
		return ReplayLayer;
	}
	return menu || shown_scene ? ListLayer : LabLayer;
}

// the screen's names: the lab's (names_now: what the recorder names) and the list's, its panels' and the library's
auto Ui::Impl::screen_names() const -> std::vector<std::string> {
	std::vector<std::string> out = names_now();
	const auto add = [&](std::string n) { out.push_back(std::move(n)); };
	for (const char *n : { "menu:experiments", "menu:replays", "menu:packs", "menu:settings", "menu:author:new", "experiments:search", "journal:keep", "journal:discard",
		     "replay:play", "replay:speed", "replay:back", "replay:track", "replay:next" }) {
		add(n);
	}
	for (const int k : menu_shown) {
		const std::string &id = catalogue[static_cast<size_t>(k)].id;
		add("experiment:" + id);
		add("menu:author:" + id);
		add("trust:" + id);
	}
	if (menu && menu_packs) {
		for (const InspectWidget &w : packs_layout()) {
			if (!w.name.empty()) {
				add(w.name);
			}
		}
	}
	for (std::string &n : settings_names()) {
		add(std::move(n));
	}
	for (std::string &n : library_names()) {
		add(std::move(n));
	}
	for (const char *n : { "compare:back", "compare:watch:a", "compare:watch:b", "compare:x", "compare:y", "compare:clock", "compare:page:previous", "compare:page:next" }) {
		add(n);
	}
	for (int n = 0; n < COMPARE_ROWS; ++n) {
		add("compare:row:" + std::to_string(n));
	}
	return out;
}

// the screen's regions, in the order an element is given to one: an open panel's first (what it covers is left out)
auto Ui::Impl::a11y_regions() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	if (draft.edit != Draft::None) {
		out.emplace_back("editor", EDITOR);
	}
	if (panel) {
		out.emplace_back("panel", PANEL);
	}
	if (notebook_open) {
		out.emplace_back("notebook", NOTEBOOK);
	}
	if (notices_open) {
		out.emplace_back("notices", NOTICES);
	}
	if (debug_open) {
		out.emplace_back("debug", DEBUG);
	}
	return out;
}

auto Ui::Impl::a11y_group(std::string_view name, const Rect &r) const -> std::string {
	if (layer_of(name) == ListLayer) {
		if (starts(name, "experiment:") || (starts(name, "menu:author:") && name != "menu:author:new") || starts(name, "trust:")) {
			return "list rows";
		}
		if (starts(name, "library:row:") || starts(name, "library:chapter") || starts(name, "library:compare:")) {
			return "library rows";
		}
		if (starts(name, "compare:row:")) {
			return "comparison rows";
		}
		return starts(name, "packs:") ? "packs" : starts(name, "settings:") ? "settings" : "list";
	}
	if (layer_of(name) != LabLayer) {
		return layer_of(name) == ReplayLayer ? "replay" : "question";
	}
	const float x = r.cx(), y = r.cy();
	for (const auto &[region, at] : a11y_regions()) {
		if (at.has(x, y)) {
			return region;
		}
	}
	if (y < CABINET.y) {
		return "top";
	}
	if (starts(name, "tab:") || starts(name, "search:supplies")) {
		return "cabinet tabs";
	}
	if (tutorial && TUTOR.has(x, y)) {
		return "tutorial";
	}
	const auto in_room = [&](const Rect &room) { return Rect{ sx(room.x), sy(room.y), sx(room.x + room.w) - sx(room.x), sy(room.y + room.h) - sy(room.y) }.has(x, y); };
	if (READOUT.has(x, y)) {
		return "readout";
	}
	if (in_room(CABINET)) {
		return "cabinet";
	}
	if (in_room(OUTBOX)) {
		return "storage";
	}
	return in_room(BENCH) ? "bench" : "screen";
}

// whether an element of a group is a grid's (one stop of Tab, the arrows within it)
bool Ui::Impl::a11y_grid(std::string_view group) {
	return group == "bench" || group == "cabinet" || group == "storage" || group == "list rows" || group == "library rows" || group == "comparison rows" ||
			group == "cabinet tabs";
}

auto Ui::Impl::elements_now(const DrawList &drawn) const -> std::vector<a11y::Element> {
	std::vector<a11y::Element> out;
	std::set<std::string> seen;
	const int layer = a11y_layer();
	const std::vector<std::pair<std::string, Rect>> regions = a11y_regions();
	// the text drawn within a rectangle (a button's label; Text's anchor its baseline's start)
	const auto drawn_in = [&](const Rect &r) {
		std::string s;
		for (const DrawCommand &c : drawn.commands) {
			if (c.type != DrawCommand::Text || !(c.x >= r.x - 1 && c.x <= r.x + r.w && c.y - 0.3f * c.h >= r.y - 1 && c.y - 0.3f * c.h <= r.y + r.h + 1)) {
				continue;
			}
			const std::string t(drawn.text.data() + c.first, static_cast<size_t>(c.count));
			if (!t.empty()) {
				s += s.empty() ? t : " " + t;
			}
			if (s.size() > 120) {
				break;
			}
		}
		return s;
	};
	const auto painted_on = [&](const Rect &r) {
		for (const DrawCommand &c : drawn.commands) {
			if (c.type == DrawCommand::Rect && c.color == BUTTON_ON && std::abs(c.x - r.x) < 1 && std::abs(c.y - r.y) < 1 && std::abs(c.w - r.w) < 1 && std::abs(c.h - r.h) < 1) {
				return true;
			}
		}
		return false;
	};
	for (const std::string &name : screen_names()) {
		if (left_out(name) || !seen.insert(name).second) {
			continue;
		}
		const Layer of = layer_of(name);
		if (!(of == layer || (name == "menu:experiments" && layer == LabLayer))) {
			continue; // (a layer under the top one: a press there is the top one's)
		}
		float lx = 0.0f, ly = 0.0f;
		Rect a{};
		if (!locate_area(name, lx, ly, &a) || !std::isfinite(lx) || !std::isfinite(ly)) {
			continue; // (not on the screen: a screen's place of an item not set out)
		}
		if (!(a.w > 0.0f && a.h > 0.0f)) {
			a = Rect{ lx - 12, ly - 12, 24, 24 }; // (a point's: what a press there means, about it)
		}
		Rect r = a;
		if (room_name(name)) {
			r = Rect{ sx(a.x), sy(a.y), sx(a.x + a.w) - sx(a.x), sy(a.y + a.h) - sy(a.y) };
		}
		a11y::Element e;
		e.name = name;
		e.role = role_of(name);
		e.group = a11y_group(name, r);
		const bool covered = std::any_of(regions.begin(), regions.end(), [&](const auto &g) { return g.second.has(r.cx(), r.cy()) && g.first != e.group; });
		if (covered) {
			continue; // (under an open panel)
		}
		e.x = r.x;
		e.y = r.y;
		e.w = r.w;
		e.h = r.h;
		if (starts(name, "item:")) {
			const int i = item_index(name.substr(5));
			const ItemView &v = view.items[static_cast<size_t>(i)];
			e.label = a11y::words_of(v.id) + (v.kind == v.id ? std::string() : ", " + a11y::words_of(v.kind));
			e.state |= (carrying && drag == i) ? a11y::Held : 0u;
		} else if (e.role != a11y::Role::Region) {
			e.label = drawn_in(r);
		}
		if (e.label.empty()) {
			e.label = a11y::words_of(name);
		}
		e.state |= painted_on(r) ? a11y::On : 0u;
		e.actions = { "press" };
		if (starts(name, "item:")) {
			e.actions.push_back("menu");
		}
		out.push_back(std::move(e));
	}
	// the bench's squares, one grid (its cells "square:c,r")
	if (layer == LabLayer && view.cols > 0) {
		a11y::Element g;
		g.name = "square:";
		g.role = a11y::Role::Grid;
		g.label = "the bench";
		g.group = "bench";
		g.cols = view.cols;
		g.rows = view.rows;
		g.x = sx(BENCH.x);
		g.y = sy(BENCH.y);
		g.w = sx(BENCH.x + square() * static_cast<float>(view.cols)) - g.x;
		g.h = sy(BENCH.y + square() * static_cast<float>(view.rows)) - g.y;
		g.actions = { "press" };
		out.push_back(std::move(g));
	}
	// in reading order: by group, as each first appears from the top left, then within it from the top left
	std::map<std::string, std::pair<float, float>> first;
	for (const a11y::Element &e : out) {
		auto [it, made] = first.emplace(e.group, std::pair{ e.y, e.x });
		if (!made && std::pair{ e.y, e.x } < it->second) {
			it->second = { e.y, e.x };
		}
	}
	std::stable_sort(out.begin(), out.end(), [&](const a11y::Element &a, const a11y::Element &b) {
		if (a.group != b.group) {
			return std::pair{ first[a.group], a.group } < std::pair{ first[b.group], b.group };
		}
		return std::pair{ std::round(a.y / 8), a.x } < std::pair{ std::round(b.y / 8), b.x };
	});
	return out;
}

std::vector<a11y::Element> Ui::elements() {
	const DrawList &drawn = draw();
	return impl_->elements_now(drawn);
}

} // namespace lab
