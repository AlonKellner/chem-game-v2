// The notebook's reaction log and metal chart on the screen (Stage 1173, GAME_SPEC §13.29; lab/reaction_log.hpp,
// lab/metal_chart.hpp): its tabs 4 and 5, each a list of rows in text runs (§13.25), scrolled by the wheel and eased.
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

typeset::Run run_of(std::string text, uint32_t color, typeset::Face face = typeset::Face::Regular) {
	typeset::Run r;
	r.text = std::move(text);
	r.color = color;
	r.face = face;
	return r;
}

// how much of a row a list shows: whole where it lies wholly in it, fading as it leaves, gone with half of it out (no
// row is cut, and none comes or goes at once)
float fade_in(const Rect &area, float top, float bottom) {
	const float inside = std::min(bottom, area.y + area.h) - std::max(top, area.y);
	return bottom > top ? std::clamp(2.0f * inside / (bottom - top) - 1.0f, 0.0f, 1.0f) : 0.0f;
}

} // namespace

auto Ui::Impl::bench_id() const -> std::string {
	return shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) ? catalogue[static_cast<size_t>(shown_k)].id : std::string();
}

auto Ui::Impl::see_reactions() -> void {
	const size_t was = reaction_log.rows.size();
	if (reaction_log.see(lab_view, bench_id()) == 0) {
		return;
	}
	// (§13.29) the new rows go on top: what was shown is drawn where it stood, and eases down to make room (or, scrolled
	// away from the top, stays)
	double added = 0.0;
	for (size_t k = was; k < reaction_log.rows.size(); ++k) {
		added += static_cast<double>(log_row_height(reaction_log.rows[k]));
	}
	log_scroll.at += added;
	if (log_scroll.to > 0.0) {
		log_scroll.to += added;
	}
}

auto Ui::Impl::meet_item(int index) -> void {
	if (index < 0 || index >= static_cast<int>(view.items.size())) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	metals_met.meet(v, table_of(v.table));
}

auto Ui::Impl::meet_named(const json &command) -> void {
	if (!command.is_object()) {
		return;
	}
	for (const auto &item : command.items()) {
		if (const json &value = item.value(); value.is_string()) {
			meet_item(item_index(value.get<std::string>()));
		}
	}
}

auto Ui::Impl::ease_lists(double seconds) -> void {
	if (!(seconds > 0.0)) {
		return;
	}
	const double keep = std::exp(-seconds / SCROLL_EASE_S);
	for (Scrolled *s : { &log_scroll, &chart_scroll }) {
		s->at = s->to + (s->at - s->to) * keep;
		if (std::fabs(s->at - s->to) < 0.25) {
			s->at = s->to;
		}
	}
}

auto Ui::Impl::log_row_runs(const LoggedReaction &r) const -> std::vector<typeset::Run> {
	return equation_runs(r.equation, INK);
}

auto Ui::Impl::log_row_height(const LoggedReaction &r) const -> float {
	const std::vector<typeset::Run> runs = log_row_runs(r);
	const size_t lines = std::max<size_t>(1, typeset::wrap(runs, LOG_SIZE, list_area().w).size());
	return static_cast<float>(lines) * typeset::LINE_EM * LOG_SIZE + typeset::LINE_EM * LOG_NOTE_SIZE + LIST_GAP;
}

auto Ui::Impl::list_height(int tab) const -> double {
	double h = 0.0;
	if (tab == LOG_TAB) {
		for (const LoggedReaction &r : reaction_log.rows) {
			h += static_cast<double>(log_row_height(r));
		}
	} else if (tab == CHART_TAB) {
		h = static_cast<double>(rows_met(builtin_metal_chart(), metals_met).size()) * CHART_ROW_H;
	}
	return h;
}

auto Ui::Impl::list_rows() const -> std::vector<ListRow> {
	std::vector<ListRow> out;
	if (!notebook_open || (notebook_tab != LOG_TAB && notebook_tab != CHART_TAB)) {
		return out;
	}
	const Rect area = list_area();
	const chem::SpeciesTable &table = table_of(lab_view.table);
	if (notebook_tab == LOG_TAB) {
		float top = area.y - static_cast<float>(log_scroll.at);
		for (size_t n = 0; n < reaction_log.rows.size(); ++n) {
			const LoggedReaction &r = reaction_log.rows[reaction_log.rows.size() - 1 - n]; // (the newest first)
			const float h = log_row_height(r);
			ListRow row;
			row.name = "reaction:" + std::to_string(n);
			row.box = Rect{ area.x, top, area.w, h - LIST_GAP };
			row.fade = fade_in(area, top, top + h - LIST_GAP);
			if (row.fade > 0.0f) {
				row.laid = typeset::lay_block(log_row_runs(r), area.x, top + LOG_SIZE, LOG_SIZE, area.w);
				const float note_y = top + h - LIST_GAP - 0.5f * typeset::LINE_EM * LOG_NOTE_SIZE + 0.35f * LOG_NOTE_SIZE;
				std::vector<typeset::Run> note{ run_of("heat " + heat_said(r) + "  \u00b7  first seen in " + r.vessel + " at " + when(r.ticks) + (r.bench.empty() ? "" : ", " + r.bench), DIM) };
				for (typeset::Laid &l : typeset::lay_block(note, area.x + 12, note_y, LOG_NOTE_SIZE, area.w - 12)) {
					row.laid.push_back(std::move(l));
				}
			}
			row.said = r.equation + "; heat " + heat_said(r) + "; first seen in " + r.vessel + " at " + when(r.ticks);
			out.push_back(std::move(row));
			top += h;
		}
		return out;
	}
	const bool ammonia = metals_met.met_formula("NH3", table);
	float top = area.y - static_cast<float>(chart_scroll.at);
	for (const MetalRow *m : rows_met(builtin_metal_chart(), metals_met)) {
		ListRow row;
		row.name = "metal:" + m->id;
		row.metal = m;
		row.box = Rect{ area.x, top, area.w, CHART_ROW_H - LIST_GAP };
		row.fade = fade_in(area, top, top + CHART_ROW_H - LIST_GAP);
		if (row.fade > 0.0f) {
			// its name, bold, and its solid's formula after it (as a name's: §13.25)
			std::vector<typeset::Run> head{ run_of(m->name, typeset::Inks{}.name, typeset::Face::Bold), run_of("  solid ", DIM) };
			const chem::SpeciesId s = table.find(m->solid);
			if (table.has(s)) {
				for (typeset::Run &f : typeset::formula_runs(table.species(s).formula, INK, 0)) {
					head.push_back(std::move(f));
				}
			}
			row.laid = typeset::lay_block(head, area.x, top + LOG_SIZE, LOG_SIZE, area.w);
		}
		row.said = row_said(*m, ammonia);
		out.push_back(std::move(row));
		top += CHART_ROW_H;
	}
	return out;
}

auto Ui::Impl::list_rect(const std::string &name, Rect &r) const -> bool {
	if (name == "list") {
		if (notebook_tab != LOG_TAB && notebook_tab != CHART_TAB) {
			return false;
		}
		r = list_area();
		return true;
	}
	for (const ListRow &row : list_rows()) {
		if (row.name == name && row.fade >= 1.0f) { // (wholly in the list)
			r = row.box;
			return true;
		}
	}
	return false;
}

auto Ui::Impl::lists_wheel(float x, float y, double notches) -> bool {
	if (!notebook_open || !NOTEBOOK.has(x, y) || (notebook_tab != LOG_TAB && notebook_tab != CHART_TAB)) {
		return false;
	}
	Scrolled &s = notebook_tab == LOG_TAB ? log_scroll : chart_scroll;
	const double most = std::max(0.0, list_height(notebook_tab) - static_cast<double>(list_area().h));
	s.to = std::clamp(s.to + notches * SCROLL_NOTCH_PX, 0.0, most);
	return true;
}

auto Ui::Impl::paint_lists() -> void {
	const Rect area = list_area();
	const std::vector<ListRow> rows = list_rows();
	if (rows.empty()) {
		text(area.x, area.y + 24,
				notebook_tab == LOG_TAB ? "nothing yet: a reaction is written here the first time you see it running" : "nothing yet: a metal's row comes once you have handled what holds it", DIM, 15);
		return;
	}
	for (const ListRow &row : rows) {
		if (!(row.fade > 0.0f)) {
			continue;
		}
		paint_laid(row.laid, row.fade);
		if (row.metal == nullptr) {
			continue;
		}
		// (§13.29) the pH bar: 0 to 14, the solid's range shaded, the number at each of its edges
		const MetalRow &m = *row.metal;
		const auto faded = [&](uint32_t c) { return (c & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c & 0xffu) * row.fade)); };
		const float bx = area.x + 10, bw = area.w - 20, by = row.box.y + 34, bh = 14;
		const auto at = [&](double ph) { return bx + bw * static_cast<float>(std::clamp(ph, 0.0, MetalChart::MOST_PH) / MetalChart::MOST_PH); };
		rect_fill(Rect{ bx, by, bw, bh }, faded(rgba(24, 24, 24)));
		const float x0 = at(m.forms_ph), x1 = at(m.dissolves_ph.value_or(MetalChart::MOST_PH));
		rect_fill(Rect{ x0, by, std::max(1.0f, x1 - x0), bh }, faded(GOOD));
		outline(Rect{ bx, by, bw, bh }, faded(GRID), 1);
		for (int ph = 0; ph <= 14; ph += 7) {
			text(at(ph) - (ph == 14 ? 14.0f : ph == 7 ? 4.0f : 0.0f), by + bh + 14, std::to_string(ph), faded(DIM), 12);
		}
		text(x0 - 10, by - 4, text_of("%.1f", m.forms_ph), faded(INK), 13);
		if (m.dissolves_ph) {
			text(x1 - 10, by - 4, text_of("%.1f", *m.dissolves_ph), faded(INK), 13);
		}
		std::string note = m.dissolves_ph ? "dissolves again in strong base" : "";
		if (m.ammonia && metals_met.met_formula("NH3", table_of(lab_view.table))) {
			note += std::string(note.empty() ? "" : "; ") + "dissolves in much ammonia (as its ammine)";
		}
		if (m.measured) {
			note += std::string(note.empty() ? "" : "; ") + text_of("measured: pH %.1f", m.measured->ph) + " (" + m.measured->ref + ")";
		}
		if (!note.empty()) {
			text(bx, by + bh + 30, note, faded(DIM), 12);
		}
	}
}

} // namespace lab
