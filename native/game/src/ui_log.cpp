// The notebook's reaction log and metal chart on the screen (Stage 1173, GAME_SPEC §13.29; lab/reaction_log.hpp,
// lab/metal_chart.hpp): its tabs 4 and 5, each a list of rows in text runs (§13.25), scrolled by the wheel and eased.
// (Stage 1368, §13.30; lab/acid_chart.hpp) and its tab 6, the acid chart, a list of the same kind.
#include "ui_impl.hpp"
#include "lab/reaction_names.hpp"

#include "lab/text_metrics.hpp"

#include <algorithm>
#include "chem/math.hpp"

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

auto Ui::Impl::ease_lists(double seconds) -> void {
	if (!(seconds > 0.0)) {
		return;
	}
	const double keep = chem::portable::exp(-seconds / SCROLL_EASE_S);
	// (Stage 1488, SM1) the log's rows' heights, eased to what their words now need (a row new is shown at its own)
	if (notebook_open && notebook_tab == LOG_TAB) {
		for (size_t n = 0; n < reaction_log.rows.size(); ++n) {
			const double want = static_cast<double>(log_row_height(reaction_log.rows[n]));
			if (n >= log_h.size()) {
				log_h.push_back(want);
			} else {
				log_h[n] = std::fabs(log_h[n] - want) < 0.25 ? want : want + (log_h[n] - want) * keep;
			}
		}
	} else {
		log_h.clear();
	}
	for (Scrolled *s : { &log_scroll, &chart_scroll, &acid_scroll }) {
		s->at = s->to + (s->at - s->to) * keep;
		if (std::fabs(s->at - s->to) < 0.25) {
			s->at = s->to;
		}
	}
}

auto Ui::Impl::log_row_runs(const LoggedReaction &r) const -> std::vector<typeset::Run> {
	switch (lab::shown_as(r, done)) { // (Stage 1514, R-LESSON-2) as its bench let it be seen, until that bench is solved
	case Hidden::All:
		return { run_of(std::string(signs::SECRET_WORDS), INK) };
	case Hidden::Products:
		return signs::equation_runs(r.equation, true, INK, table_of(lab_view.table));
	case Hidden::None:
		break;
	}
	return equation_runs(r.equation, INK, table_of(lab_view.table));
}

auto Ui::Impl::log_row_words(const LoggedReaction &r) const -> std::string {
	switch (lab::shown_as(r, done)) { // (Stage 1514) the row's equation in words, as it may be told
	case Hidden::All:
		return std::string(signs::SECRET_WORDS);
	case Hidden::Products:
		return r.equation.substr(0, r.equation.find(" -> ")) + " -> ?";
	case Hidden::None:
		break;
	}
	return r.equation;
}

// a row's second line: its name, its heat, where and when it was first seen
auto Ui::Impl::log_note_runs(const LoggedReaction &r) const -> std::vector<typeset::Run> {
	const std::string called = log_row_name(r);
	return { run_of((called.empty() ? std::string() : called + "  \u00b7  ") + "heat " + heat_said(r) + "  \u00b7  first seen in " + r.vessel + " at " + when(r.ticks) + (r.bench.empty() ? "" : ", " + r.bench), DIM) };
}

auto Ui::Impl::log_row_height(const LoggedReaction &r) const -> float {
	const std::vector<typeset::Run> runs = log_row_runs(r);
	const size_t lines = std::max<size_t>(1, typeset::wrap(runs, LOG_SIZE, list_area().w).size());
	const size_t notes = std::max<size_t>(1, typeset::wrap(log_note_runs(r), LOG_NOTE_SIZE, list_area().w - 12).size()); // (Stage 1873: its name makes it two lines)
	return static_cast<float>(lines) * typeset::LINE_EM * LOG_SIZE + static_cast<float>(notes) * typeset::LINE_EM * LOG_NOTE_SIZE + LIST_GAP;
}

auto Ui::Impl::log_shown_h(size_t row) const -> float {
	return row < log_h.size() ? static_cast<float>(log_h[row]) : log_row_height(reaction_log.rows[row]);
}

auto Ui::Impl::list_height(int tab) const -> double {
	double h = 0.0;
	if (tab == LOG_TAB) {
		for (size_t n = 0; n < reaction_log.rows.size(); ++n) {
			h += static_cast<double>(log_shown_h(n));
		}
	} else if (tab == CHART_TAB) {
		h = static_cast<double>(rows_met(builtin_metal_chart(), memory.met, table_of(lab_view.table)).size()) * CHART_ROW_H;
	} else if (tab == ACID_TAB) {
		const chem::SpeciesTable &table = table_of(lab_view.table);
		const size_t changes = colour_changes_met(builtin_acid_chart(), memory.met, table).size();
		h = static_cast<double>(acid_rows_met(builtin_acid_chart(), memory.met, table).size()) * static_cast<double>(acid_row_height(changes));
	}
	return h;
}

auto Ui::Impl::log_row_name(const LoggedReaction &r) const -> std::string {
	const Hidden hidden = lab::shown_as(r, done);
	const ReactionName *named = hidden == Hidden::All ? nullptr : reaction_name_of(r.main);
	return named == nullptr ? std::string() : hidden == Hidden::Products ? named->kind(r.backward).name : named->way(r.backward).name;
}

auto Ui::Impl::log_press(float x, float y) -> bool {
	if (!notebook_open || notebook_tab != LOG_TAB || !list_area().has(x, y)) {
		return false;
	}
	for (const ListRow &row : list_rows()) {
		if (row.fade >= 1.0f && row.box.has(x, y) && row.name.starts_with("reaction:")) {
			const size_t n = static_cast<size_t>(std::stoul(row.name.substr(9)));
			if (n < reaction_log.rows.size()) {
				open_row(reaction_log.rows.size() - 1 - n);
			}
			return true;
		}
	}
	return false;
}

auto Ui::Impl::list_rows() const -> std::vector<ListRow> {
	std::vector<ListRow> out;
	if (!notebook_open || !list_tab(notebook_tab)) {
		return out;
	}
	const Rect area = list_area();
	const chem::SpeciesTable &table = table_of(lab_view.table);
	if (notebook_tab == LOG_TAB) {
		float top = area.y - static_cast<float>(log_scroll.at);
		for (size_t n = 0; n < reaction_log.rows.size(); ++n) {
			const LoggedReaction &r = reaction_log.rows[reaction_log.rows.size() - 1 - n]; // (the newest first)
			const float h = log_shown_h(reaction_log.rows.size() - 1 - n);
			ListRow row;
			row.name = "reaction:" + std::to_string(n);
			row.logged = static_cast<int>(reaction_log.rows.size() - 1 - n);
			row.box = Rect{ area.x, top, area.w, h - LIST_GAP };
			row.fade = fade_in(area, top, top + h - LIST_GAP);
			if (row.fade > 0.0f) {
				std::vector<typeset::Run> equation = log_row_runs(r);
				if (lab::shown_as(r, done) == Hidden::None) { // (Stage 1846)
					atoms::tint(equation, r.equation, table);
				}
				row.laid = typeset::lay_block(equation, area.x, top + LOG_SIZE, LOG_SIZE, area.w);
				const std::vector<typeset::Run> note = log_note_runs(r);
				const auto notes = static_cast<float>(std::max<size_t>(1, typeset::wrap(note, LOG_NOTE_SIZE, area.w - 12).size()));
				const float note_y = top + h - LIST_GAP - (notes - 0.5f) * typeset::LINE_EM * LOG_NOTE_SIZE + 0.35f * LOG_NOTE_SIZE; // (the first of its lines)
				for (typeset::Laid &l : typeset::lay_block(note, area.x + 12, note_y, LOG_NOTE_SIZE, area.w - 12)) {
					row.laid.push_back(std::move(l));
				}
			}
			row.said = log_row_words(r) + "; heat " + heat_said(r) + "; first seen in " + r.vessel + " at " + when(r.ticks) + (log_row_name(r).empty() ? std::string() : "; " + log_row_name(r));
			out.push_back(std::move(row));
			top += h;
		}
		return out;
	}
	if (notebook_tab == ACID_TAB) { // (Stage 1368, §13.30) a row an acid or a base met, the colour changes met on each
		const AcidChart &chart = builtin_acid_chart();
		const std::vector<ColourChange> changes = colour_changes_met(chart, memory.met, table);
		const float h = acid_row_height(changes.size());
		float top = area.y - static_cast<float>(acid_scroll.at);
		for (const AcidRow *a : acid_rows_met(chart, memory.met, table)) {
			ListRow row;
			row.name = "acid:" + a->id;
			row.acid = a;
			row.box = Rect{ area.x, top, area.w, h - LIST_GAP };
			row.fade = fade_in(area, top, top + h - LIST_GAP);
			if (row.fade > 0.0f) { // its name, bold, and its most acid form's formula after it (§13.25)
				std::vector<typeset::Run> head{ run_of(a->name, typeset::Inks{}.name, typeset::Face::Bold), run_of("  ", DIM) };
				for (size_t k = 0; k < a->formulas.size(); ++k) {
					for (typeset::Run &f : typeset::formula_runs(a->formulas[k], INK, 0)) {
						head.push_back(std::move(f));
					}
					if (k + 1 < a->formulas.size()) {
						head.push_back(run_of(" / ", DIM));
					}
				}
				row.laid = typeset::lay_block(head, area.x, top + LOG_SIZE, LOG_SIZE, area.w);
			}
			row.said = acid_row_said(*a, changes);
			out.push_back(std::move(row));
			top += h;
		}
		return out;
	}
	const bool ammonia = met_formula(memory.met, "NH3", table);
	float top = area.y - static_cast<float>(chart_scroll.at);
	for (const MetalRow *m : rows_met(builtin_metal_chart(), memory.met, table_of(lab_view.table))) {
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
		if (!list_tab(notebook_tab)) {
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
	if (!notebook_open || !NOTEBOOK.has(x, y) || !list_tab(notebook_tab)) {
		return false;
	}
	Scrolled &s = notebook_tab == LOG_TAB ? log_scroll : notebook_tab == CHART_TAB ? chart_scroll : acid_scroll;
	const double most = std::max(0.0, list_height(notebook_tab) - static_cast<double>(list_area().h));
	s.to = std::clamp(s.to + notches * SCROLL_NOTCH_PX, 0.0, most);
	return true;
}

auto Ui::Impl::paint_lists() -> void {
	const Rect area = list_area();
	const std::vector<ListRow> rows = list_rows();
	if (rows.empty()) {
		text(area.x, area.y + 24,
				notebook_tab == LOG_TAB	  ? "nothing yet: a reaction is written here the first time you see it running"
				: notebook_tab == CHART_TAB ? "nothing yet: a metal's row comes once you have handled what holds it"
											: "nothing yet: an acid's or a base's row comes once you have handled it",
				DIM, 15);
		return;
	}
	for (const ListRow &row : rows) {
		if (!(row.fade > 0.0f)) {
			continue;
		}
		const bool under = row.logged >= 0 && row.box.has(name_px, name_py) && !card_covers(name_px, name_py);
		paint_laid(row.laid, row.fade, row.logged >= 0 ? glow_of("log:" + std::to_string(row.logged), under) : atoms::Glow{});
		if (row.acid != nullptr) {
			paint_acid_row(row);
			continue;
		}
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
		if (m.ammonia && met_formula(memory.met, "NH3", table_of(lab_view.table))) {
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

auto Ui::Impl::paint_acid_row(const ListRow &row) -> void {
	// (§13.30) the shares of the row's forms stacked from 0 to 14, the most acid at the bottom; each pKa's tick and its
	// number over the plot; the axis under it; under that a line a colour change met, its range on the same axis
	const AcidRow &a = *row.acid;
	const Rect area = list_area();
	const auto faded = [&](uint32_t c) { return (c & 0xffffff00u) | static_cast<uint32_t>(std::lround(static_cast<float>(c & 0xffu) * row.fade)); };
	const float bx = area.x + 10, bw = area.w - 20, top_y = row.box.y + ACID_HEAD_H, high = ACID_PLOT_H;
	const double most = AcidChart::MOST_PH;
	const auto at = [&](double ph) { return bx + bw * static_cast<float>(std::clamp(ph, 0.0, most) / most); };
	// the forms' colours, from the acid's warm to the base's cool, spread over as many as the row has
	static const uint32_t FORM_COLOURS[] = { rgba(214, 96, 77, 150), rgba(244, 165, 130, 150), rgba(146, 197, 222, 150), rgba(67, 147, 195, 150), rgba(33, 102, 172, 150) };
	const size_t n = a.forms.size();
	const auto colour_of = [&](size_t k) { return FORM_COLOURS[n <= 1 ? 0 : (k * 4 + (n - 1) / 2) / (n - 1)]; };
	rect_fill(Rect{ bx, top_y, bw, high }, faded(rgba(24, 24, 24)));
	constexpr int COLUMNS = 70; // a fifth of a pH unit each
	std::vector<double> before = form_shares(a, 0.0);
	std::vector<float> edge_before(n + 1), edge_after(n + 1);
	for (int c = 0; c < COLUMNS; ++c) {
		const double p0 = most * c / COLUMNS, p1 = most * (c + 1) / COLUMNS;
		const std::vector<double> after = form_shares(a, p1);
		double sum0 = 0.0, sum1 = 0.0;
		edge_before[0] = edge_after[0] = top_y + high;
		for (size_t k = 0; k < n; ++k) {
			sum0 += before[k];
			sum1 += after[k];
			edge_before[k + 1] = top_y + high - high * static_cast<float>(sum0);
			edge_after[k + 1] = top_y + high - high * static_cast<float>(sum1);
		}
		const float x0 = at(p0), x1 = at(p1);
		for (size_t k = 0; k < n; ++k) {
			if (edge_before[k] - edge_before[k + 1] < 0.25f && edge_after[k] - edge_after[k + 1] < 0.25f) {
				continue; // (none of this form here)
			}
			polygon({ x0, edge_before[k], x1, edge_after[k], x1, edge_after[k + 1], x0, edge_before[k + 1] }, faded(colour_of(k)));
		}
		for (size_t k = 1; k < n; ++k) { // the edges between forms: each form's share read off them
			line(x0, edge_before[k], x1, edge_after[k], faded(INK), 1.5f);
		}
		before = after;
	}
	outline(Rect{ bx, top_y, bw, high }, faded(GRID), 1);
	// each form's formula where it is most of the row, if it is half or more somewhere
	for (size_t k = 0; k < n; ++k) {
		double best = 0.0, best_ph = 0.0;
		for (double ph = 0.0; ph <= most; ph += 0.1) {
			const double v = form_shares(a, ph)[k];
			if (v > best) {
				best = v;
				best_ph = ph;
			}
		}
		if (best >= 0.5) {
			const std::string f = chem::written(a.formulas[k]);
			const float w = static_cast<float>(typeset::width(f, 12.0f));
			text(std::clamp(at(best_ph) - w / 2.0f, bx + 2.0f, bx + bw - w - 2.0f), top_y + high - 6.0f, f, faded(INK), 12);
		}
	}
	// the pKa: a tick through the plot, its number over it (a number too near the one before moves along to clear it)
	float clear = bx - 100.0f;
	for (const AcidStep &s : a.steps) {
		const float x = at(s.pka);
		line(x, top_y - 3.0f, x, top_y + high, faded(INK), 1.0f);
		const std::string v = text_of("%.2f", s.pka);
		const float w = static_cast<float>(typeset::width(v, 12.0f));
		const float lx = std::max(x - w / 2.0f, clear + 4.0f);
		text(std::min(lx, bx + bw - w), top_y - 6.0f, v, faded(INK), 12);
		clear = lx + w;
	}
	if (a.steps.size() == 1 && a.steps[0].measured) { // one step's measured value beside its own, where it is shown
		text(bx + bw - 150.0f, row.box.y + LOG_SIZE, text_of("measured %.2f", a.steps[0].measured->pka), faded(DIM), 12);
	}
	for (int ph = 0; ph <= 14; ph += 7) {
		text(at(ph) - (ph == 14 ? 14.0f : ph == 7 ? 4.0f : 0.0f), top_y + high + 13.0f, std::to_string(ph), faded(DIM), 12);
	}
	text(at(3.5) - 8.0f, top_y + high + 13.0f, "pH", faded(DIM), 12);
	// each colour change met: its range as a bar on the same axis, its indicator's name and the range in words beside it
	float cy = top_y + high + ACID_AXIS_H;
	for (const ColourChange &c : colour_changes_met(builtin_acid_chart(), memory.met, table_of(lab_view.table))) {
		const float x0 = at(c.from), x1 = at(c.to);
		rect_fill(Rect{ x0, cy + 4.0f, std::max(1.0f, x1 - x0), 6.0f }, faded(GOOD));
		const std::string name = c.row->name, range = text_of("%.1f", c.from) + "\u2013" + text_of("%.1f", c.to);
		const float wn = static_cast<float>(typeset::width(name, 12.0f)), wr = static_cast<float>(typeset::width(range, 12.0f));
		const float lx = x1 + 6.0f + wn + 4.0f + wr <= bx + bw ? x1 + 6.0f : std::max(bx, x0 - 6.0f - wn - 4.0f - wr);
		text(lx, cy + 11.0f, name, faded(INK), 12);
		text(lx + wn + 4.0f, cy + 11.0f, range, faded(DIM), 12);
		cy += ACID_CHANGE_H;
	}
}

} // namespace lab
