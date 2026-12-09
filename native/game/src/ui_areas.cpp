// The knobs' areas on the screen (GAME_SPEC §13.19, Stage 360; docs/TDD_360_KNOB_AREAS.md): the brush that makes one
// from the settings or the inspector, a rectangle of the bench's squares; each drawn as a faint outline, its label and
// a tint where its outline is hovered, tinted while its knobs are shown; a knob or a preset set in it
#include "ui_impl.hpp"

namespace lab {

namespace {

const uint32_t AREA_INK = rgba(90, 120, 170, 110);
const uint32_t AREA_TINT = rgba(120, 160, 220, 46);
const uint32_t AREA_EDGE = rgba(70, 110, 180, 220);

} // namespace

auto Ui::Impl::areas_now() const -> const std::vector<LabView::AreaView> & {
	return view.areas;
}

auto Ui::Impl::scope_shown() const -> int {
	return knob_scope >= 0 && knob_scope < static_cast<int>(areas_now().size()) ? knob_scope : -1;
}

// "+ an area": the bench shown, its squares to drag over (held where the knobs are: a published level's)
auto Ui::Impl::start_brush() -> void {
	if (!author.on && !rules_open()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	brush_from_settings = menu && menu_settings;
	if (menu) {
		set_menu(false);
	}
	brushing = true;
	brush_down = brush_in_hand = false;
	message = "drag over the bench's squares for the area (or press a corner, then the other); Esc: none";
}

auto Ui::Impl::brush_square(float x, float y, int &col, int &row) const -> bool {
	if (!BENCH.has(x, y) || view.cols < 1 || view.rows < 1) {
		return false;
	}
	col = std::clamp(static_cast<int>((x - BENCH.x) / square()), 0, view.cols - 1);
	row = std::clamp(static_cast<int>((y - BENCH.y) / square()), 0, view.rows - 1);
	return true;
}

// a press on the bench begins the area (or, a corner in hand, ends it); let go elsewhere, it ends there; let go where it
// was pressed, the corner is in hand. Every press and let-go while brushing is the brush's
auto Ui::Impl::brush_pointer(float x, float y, bool pressed, bool released) -> bool {
	int col = 0, row = 0;
	if (pressed) {
		if (!brush_square(x, y, col, row)) {
			return true; // (off the bench: nothing; Esc lets the brush go)
		}
		if (brush_in_hand) {
			brush_in_hand = false;
			make_area(brush_col, brush_row, col, row);
			return true;
		}
		brush_down = true;
		brush_col = col;
		brush_row = row;
		return true;
	}
	if (released && brush_down) {
		brush_down = false;
		if (std::fabs(x - press_x) <= 4 && std::fabs(y - press_y) <= 4) {
			brush_in_hand = true; // (Stage 278's twin: the next press ends it)
			return true;
		}
		if (!brush_square(std::clamp(x, BENCH.x, BENCH.x + BENCH.w - 1), std::clamp(y, BENCH.y, BENCH.y + BENCH.h - 1), col, row)) {
			return true;
		}
		make_area(brush_col, brush_row, col, row);
		return true;
	}
	return brushing;
}

// the area from one corner's square to the other's, both in it: the lab's by its command (and the screen's bench, as a
// knob leaves it), or the authored file's
auto Ui::Impl::make_area(int col0, int row0, int col1, int row1) -> void {
	brushing = brush_down = brush_in_hand = false;
	message.clear();
	const int col = std::min(col0, col1), row = std::min(row0, row1);
	const json at{ col, row }, size{ std::abs(col1 - col0) + 1, std::abs(row1 - row0) + 1 };
	const int index = static_cast<int>(areas_now().size());
	if (author.on) {
		if (file_edit([&](json &file, std::string &) {
				json all = file.contains("areas") && file.at("areas").is_array() ? file.at("areas") : json::array();
				all.push_back(json{ { "at", at }, { "size", size } });
				file["areas"] = all;
				return true;
			})) {
			knob_scope = index;
		}
	} else {
		const LevelView level = level_view();
		json c{ { "do", "area" }, { "at", at }, { "size", size } };
		if (lab->ideal() != nullptr) {
			c["lab"] = showing_ideal() ? "ideal" : "real"; // (Stage 300: a pair's, the lab drawn's)
		}
		if (act(c)) {
			knob_scope = index;
			if (!showing_ideal()) {
				rules_taken(level);
			}
		}
	}
	if (brush_from_settings) {
		set_menu(true);
		menu_settings = true;
	}
	brush_from_settings = false;
}

// "remove": the scope's area taken away, the scope the bench's again
auto Ui::Impl::remove_area() -> void {
	const int a = scope_shown();
	if (a < 0) {
		return;
	}
	if (author.on) {
		file_edit([&](json &file, std::string &) {
			if (!file.contains("areas") || !file.at("areas").is_array() || a >= static_cast<int>(file.at("areas").size())) {
				return false;
			}
			file["areas"].erase(static_cast<size_t>(a));
			if (file.at("areas").empty()) {
				file.erase("areas");
			}
			return true;
		});
	} else {
		if (!rules_open() && !showing_ideal()) {
			message = "held while this level is played as published: \"edit a copy\" to change it";
			return;
		}
		const LevelView level = level_view();
		json c{ { "do", "unarea" }, { "area", a } };
		if (lab->ideal() != nullptr) {
			c["lab"] = showing_ideal() ? "ideal" : "real";
		}
		if (act(c) && !showing_ideal()) {
			rules_taken(level);
		}
	}
	knob_scope = -1;
}

// a knob in the scope's area: its own, the other way from what it now is there (its own, else the bench's)
auto Ui::Impl::set_area_knob(const std::string &id) -> void {
	const int a = scope_shown();
	if (a < 0) {
		return;
	}
	if (!rules_open() && !showing_ideal()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	const LevelView level = level_view();
	const LabView::AreaView &area = areas_now()[static_cast<size_t>(a)];
	const auto own = area.knobs.find(id);
	const bool on = own != area.knobs.end() ? own->second : seen().view().knobs.count(id) == 0;
	json c{ { "do", "knob" }, { "id", id }, { "on", !on }, { "area", a } };
	if (lab->ideal() != nullptr) {
		c["lab"] = showing_ideal() ? "ideal" : "real";
	}
	if (act(c) && !showing_ideal()) {
		rules_taken(level);
	}
}

// a preset in the scope's area: its knobs off there, or on again where every one is off there already
auto Ui::Impl::set_area_preset(const std::string &id) -> void {
	const int a = scope_shown();
	const knobs::Preset *p = knobs::find_preset(id);
	if (a < 0 || p == nullptr) {
		return;
	}
	if (!rules_open() && !showing_ideal()) {
		message = "held while this level is played as published: \"edit a copy\" to change it";
		return;
	}
	const LevelView level = level_view();
	const LabView::AreaView &area = areas_now()[static_cast<size_t>(a)];
	bool all_off = true;
	for (const std::string &k : p->off) {
		const auto own = area.knobs.find(k);
		all_off = all_off && (knobs::is_model(k) || (own != area.knobs.end() ? !own->second : seen().view().knobs.count(k) != 0)); // (Stage 362: the model's left to the bench)
	}
	json c{ { "do", "preset" }, { "id", id }, { "on", all_off }, { "area", a } };
	if (lab->ideal() != nullptr) {
		c["lab"] = showing_ideal() ? "ideal" : "real";
	}
	if (act(c) && !showing_ideal()) {
		rules_taken(level);
	}
}

auto Ui::Impl::area_rect(int col, int row, int w, int h) const -> Rect {
	const Rect c = square_rect(col, row);
	return Rect{ c.x, c.y, static_cast<float>(w) * square(), static_cast<float>(h) * square() };
}

// what an area is called: the preset its knobs off are, else how many off (and on), the first named
auto Ui::Impl::area_label(const LabView::AreaView &a) const -> std::string {
	std::vector<std::string> off, on;
	for (const auto &[id, v] : a.knobs) {
		(v ? on : off).push_back(id);
	}
	if (on.empty() && !off.empty()) {
		for (const knobs::Preset &p : knobs::presets()) {
			std::vector<std::string> members; // (Stage 362) its knobs an area holds: the model's are the bench's
			std::copy_if(p.off.begin(), p.off.end(), std::back_inserter(members), [](const std::string &k) { return !knobs::is_model(k); });
			std::sort(members.begin(), members.end());
			if (!members.empty() && members == off) {
				return p.label;
			}
		}
	}
	if (off.empty() && on.empty()) {
		return "an area: as the bench";
	}
	const knobs::Def *first = knobs::find(!off.empty() ? off.front() : on.front());
	std::string out = !off.empty() ? std::to_string(off.size()) + " off" : std::string();
	if (!on.empty()) {
		out += (out.empty() ? "" : ", ") + std::to_string(on.size()) + " on";
	}
	return out + (first != nullptr ? ": " + first->label + (off.size() + on.size() > 1 ? ", ..." : "") : std::string());
}

// the area whose outline is under the point (within 6 px of it), the later over one it overlaps: -1, none
auto Ui::Impl::area_edge_at(float x, float y) const -> int {
	const std::vector<LabView::AreaView> &all = areas_now();
	for (int a = static_cast<int>(all.size()) - 1; a >= 0; --a) {
		const LabView::AreaView &v = all[static_cast<size_t>(a)];
		const Rect r = area_rect(v.col, v.row, v.w, v.h);
		const bool near = x >= r.x - 6 && x <= r.x + r.w + 6 && y >= r.y - 6 && y <= r.y + r.h + 6;
		const bool inside = x > r.x + 6 && x < r.x + r.w - 6 && y > r.y + 6 && y < r.y + r.h - 6;
		if (near && !inside) {
			return a;
		}
	}
	return -1;
}

// tinted while its knobs are shown: the settings' or the inspector's scope
auto Ui::Impl::area_edited(int a) const -> bool {
	return a == scope_shown() && ((menu && menu_settings) || bench_inspected());
}

// (flat: an overlay, no part of the room) under the items: each area's outline; hovered, its label and a tint; edited, a
// tint; the brush's rectangle as it is drawn
auto Ui::Impl::paint_areas() -> void {
	const std::vector<LabView::AreaView> &all = areas_now();
	for (int a = 0; a < static_cast<int>(all.size()); ++a) {
		const LabView::AreaView &v = all[static_cast<size_t>(a)];
		const Rect r = area_rect(v.col, v.row, v.w, v.h);
		const bool hovered = a == hover_area, edited = area_edited(a);
		if (hovered || edited) {
			rect_fill(r, AREA_TINT);
		}
		outline(r, hovered || edited ? AREA_EDGE : AREA_INK, hovered || edited ? 2.0f : 1.0f);
		if (hovered || edited) {
			text(r.x + 6, r.y + 18, area_label(v), AREA_EDGE, 14);
		}
	}
	if (brushing && (brush_down || brush_in_hand)) {
		int col = brush_col, row = brush_row;
		brush_square(std::clamp(px, BENCH.x, BENCH.x + BENCH.w - 1), std::clamp(py, BENCH.y, BENCH.y + BENCH.h - 1), col, row);
		const Rect r = area_rect(std::min(col, brush_col), std::min(row, brush_row), std::abs(col - brush_col) + 1, std::abs(row - brush_row) + 1);
		rect_fill(r, AREA_TINT);
		outline(r, AREA_EDGE, 2.0f);
	}
}

} // namespace lab
