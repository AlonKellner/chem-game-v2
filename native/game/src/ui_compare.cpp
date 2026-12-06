// Comparisons (Stage 249, GAME_SPEC §13.16, §18 D25; docs/TDD_249_COMPARISONS.md; the roadmap's T-COM-5): two of the
// replay library's rows, each read by playing it once, shown side by side in the library's place: their steps aligned
// and where they part, their notebooks' plots overlaid, their readings at one moment (of the clock, or as a row of the
// steps begins); either watched from that moment.
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {

std::string reading_text(double v, const std::string &unit) {
	char b[48];
	std::snprintf(b, sizeof b, "%.4g", v);
	return unit.empty() ? std::string(b) : std::string(b) + " " + unit;
}

std::string unit_of(const std::vector<NoteEntry> &a, const std::vector<NoteEntry> &b, const std::string &label) {
	for (const std::vector<NoteEntry> *book : { &a, &b }) {
		for (const NoteEntry &e : *book) {
			if (e.label == label) {
				return e.unit;
			}
		}
	}
	return {};
}

} // namespace

auto Ui::Impl::compare_ready() const -> bool {
	return comparing && compare_runs[0] && compare_runs[1] && compare_runs[0]->done() && compare_runs[1]->done();
}

auto Ui::Impl::compare_work(double seconds) -> void {
	if (!comparing || !compare_runs[0] || !compare_runs[1] || compare_ready()) {
		return;
	}
	for (std::unique_ptr<RunReading> &run : compare_runs) {
		if (!run->done()) {
			run->work(seconds / 2.0);
		}
	}
	if (compare_ready()) {
		compare_labels = compared_labels(compare_runs[0]->notebook(), compare_runs[1]->notebook());
		compare_x = 0;
		compare_y = 0;
		compare_moment();
	}
}

// the lab of a run at the moment: as the row of the steps begins (its steps before that row done), or the last time
// its clock stood at the moment or before
auto Ui::Impl::compare_at(int run) const -> const RunReading::Moment * {
	if (!compare_ready()) {
		return nullptr;
	}
	const RunReading &r = *compare_runs[run];
	if (compare_step_row >= 0 && compare_step_row < static_cast<int>(compare_rows.size())) {
		size_t before = 0;
		for (int k = 0; k < compare_step_row; ++k) {
			before += (run == 0 ? compare_rows[static_cast<size_t>(k)].a : compare_rows[static_cast<size_t>(k)].b) >= 0 ? 1 : 0;
		}
		return r.at_step(before);
	}
	const int64_t longest = std::max(compare_runs[0]->end_ticks(), compare_runs[1]->end_ticks());
	return r.at_ticks(static_cast<int64_t>(std::llround(compare_clock * static_cast<double>(longest))));
}

auto Ui::Impl::compare_moment() -> void {
	compare_readings.clear();
	if (!compare_ready()) {
		return;
	}
	const RunReading::Moment *at[2] = { compare_at(0), compare_at(1) };
	LabView views[2];
	for (int k = 0; k < 2; ++k) {
		compare_when[k] = at[k] ? clock_text(at[k]->ticks) : std::string("-");
		if (at[k] && at[k]->lab) {
			views[k] = at[k]->lab->view();
		}
	}
	for (const auto &[label, q] : compare_labels) {
		CompareReading row;
		row.label = label;
		const std::string unit = unit_of(compare_runs[0]->notebook(), compare_runs[1]->notebook(), label);
		for (int k = 0; k < 2; ++k) {
			bool instrument = false;
			const std::optional<double> v = at[k] && at[k]->lab ? lab::reading(views[k], q, instrument) : std::nullopt;
			(k == 0 ? row.a : row.b) = v ? reading_text(*v, unit) : std::string("-");
		}
		compare_readings.push_back(std::move(row));
	}
}

auto Ui::Impl::compare_rect(const std::string &name) const -> Rect {
	if (!comparing) {
		return Rect{};
	}
	const Rect r = menu_rect();
	const float right = r.x + 476;
	if (name == "compare:back") {
		return Rect{ r.x + r.w - 280, r.y + 50, 260, 32 };
	}
	if (name == "compare:watch:a" || name == "compare:watch:b") {
		const int k = name == "compare:watch:a" ? 0 : 1;
		return compare_runs[k] && compare_runs[k]->done() ? Rect{ r.x + r.w - 440, r.y + 56 + 30 * static_cast<float>(k), 150, 26 } : Rect{};
	}
	if (name == "compare:side") { // (Stage 250)
		return compare_ready() && compare_runs[0]->failed().empty() && compare_runs[1]->failed().empty() ? Rect{ r.x + r.w - 280, r.y + 88, 260, 28 } : Rect{};
	}
	if (name == "compare:x" || name == "compare:y") {
		return compare_ready() ? Rect{ right + (name == "compare:x" ? 0.0f : 258.0f), r.y + 488, 250, 28 } : Rect{};
	}
	if (name == "compare:clock") {
		return compare_ready() ? Rect{ right, r.y + 562, 508, 22 } : Rect{};
	}
	const float bottom = r.y + MENU_TOP + 30 + COMPARE_ROW * COMPARE_ROWS + 6;
	if (name == "compare:page:previous") {
		return compare_page > 0 ? Rect{ r.x + 16, bottom, 180, 30 } : Rect{};
	}
	if (name == "compare:page:next") {
		return static_cast<size_t>((compare_page + 1) * COMPARE_ROWS) < compare_rows.size() ? Rect{ r.x + 216, bottom, 180, 30 } : Rect{};
	}
	const std::string row = "compare:row:";
	if (name.rfind(row, 0) == 0) {
		const int n = std::atoi(name.c_str() + row.size());
		if (n < 0 || n >= COMPARE_ROWS || static_cast<size_t>(compare_page * COMPARE_ROWS + n) >= compare_rows.size()) {
			return Rect{};
		}
		return Rect{ r.x + 16, r.y + MENU_TOP + 30 + COMPARE_ROW * static_cast<float>(n), 444, COMPARE_ROW - 4 };
	}
	return Rect{};
}

auto Ui::Impl::compare_slide(float x) -> void {
	const Rect t = compare_rect("compare:clock");
	if (t.w <= 0) {
		return;
	}
	compare_step_row = -1;
	compare_clock = std::clamp((x - t.x) / t.w, 0.0f, 1.0f);
	compare_moment();
}

auto Ui::Impl::compare_press(float x, float y) -> bool {
	const auto pressed = [&](const std::string &name) { return compare_rect(name).has(x, y); };
	if (pressed("compare:side")) {
		open_side(); // (Stage 250)
		return true;
	}
	if (pressed("compare:back")) {
		comparing = false;
		side_by.reset();
		compare_runs[0].reset();
		compare_runs[1].reset();
		compare_failed.clear();
		return true;
	}
	for (int k = 0; k < 2; ++k) {
		if (pressed(k == 0 ? "compare:watch:a" : "compare:watch:b")) {
			// watched from the moment: its frame, played on from there
			const RunReading::Moment *at = compare_at(k);
			replay_asked = compare_picks[k].name;
			replay_asked_frame = at && at->frame > 0 ? at->frame : compare_runs[k]->level().frame > 0 ? compare_runs[k]->level().frame : -1;
			set_menu(false);
			return true;
		}
	}
	if (pressed("compare:x")) {
		compare_x = (compare_x + 1) % (compare_labels.size() + 1);
		return true;
	}
	if (pressed("compare:y")) {
		compare_y = compare_labels.empty() ? 0 : (compare_y + 1) % compare_labels.size();
		return true;
	}
	if (pressed("compare:clock")) {
		compare_sliding = true;
		compare_slide(x);
		return true;
	}
	if (pressed("compare:page:previous")) {
		--compare_page;
		return true;
	}
	if (pressed("compare:page:next")) {
		++compare_page;
		return true;
	}
	for (int n = 0; n < COMPARE_ROWS; ++n) {
		if (pressed("compare:row:" + std::to_string(n))) {
			const int k = compare_page * COMPARE_ROWS + n;
			compare_step_row = compare_step_row == k ? -1 : k;
			compare_moment();
			return true;
		}
	}
	if (!menu_rect().has(x, y)) {
		set_menu(false);
	}
	return true;
}

auto Ui::Impl::paint_compare() -> void {
	const Rect r = menu_rect();
	text(r.x + 20, r.y + 34, "Compared", INK, 20);
	text(r.x + 140, r.y + 34, "two runs: their steps, their notebooks' plots, their readings at one moment", DIM, 15);
	button(compare_rect("compare:back"), "back to the replays", false, 15);
	for (int k = 0; k < 2; ++k) {
		const float y = r.y + 74 + 30 * static_cast<float>(k);
		const uint32_t colour = k == 0 ? RUN_A : RUN_B;
		rect_fill(Rect{ r.x + 20, y - 13, 14, 14 }, colour);
		std::string line = std::string(k == 0 ? "A: " : "B: ") + compare_picks[k].title;
		if (compare_runs[k]) {
			const ReplayLevel &l = compare_runs[k]->level();
			line += " - " + (l.outcome().empty() ? std::string("no tutorial") : l.outcome()) + ", " + length_text(l.end_seconds - l.seconds);
			if (!compare_runs[k]->done()) {
				line += text_of(" (reading: %.0f %%)", 100.0 * compare_runs[k]->progress());
			} else if (!compare_runs[k]->failed().empty()) {
				line += " (stopped: " + compare_runs[k]->failed() + ")";
			}
		}
		text(r.x + 42, y, line, compare_runs[k] && !compare_runs[k]->failed().empty() ? BAD : INK, 15);
		if (k == 0 && compare_rect("compare:side").w > 0) {
			button(compare_rect("compare:side"), "watch side by side", false, 14); // (Stage 250)
		}
		const std::string watch = k == 0 ? "compare:watch:a" : "compare:watch:b";
		if (compare_rect(watch).w > 0) {
			button(compare_rect(watch), "watch from here", false, 13);
		}
	}
	if (!compare_failed.empty() || !compare_runs[0] || !compare_runs[1]) {
		text(r.x + 24, r.y + MENU_TOP + 40, compare_failed.empty() ? std::string("reading the two journals...") : "not compared: " + compare_failed, compare_failed.empty() ? DIM : BAD, 17);
		return;
	}
	// the steps, aligned: a row a step of each, or of one alone; where they part outlined
	const std::vector<std::string> wa = compare_runs[0]->words(), wb = compare_runs[1]->words();
	const ProcedureDistance d = procedure_distance(wa, wb);
	const size_t parting = procedure_parting(compare_rows);
	std::string said = text_of("steps: %.0f and %.0f; ", static_cast<double>(wa.size()), static_cast<double>(wb.size()));
	said += d.distance == 0 ? std::string("the same steps") : text_of("%.0f apart (%.0f %%), ", d.distance, 100.0 * d.share) + text_of("parting at row %.0f", static_cast<double>(parting + 1));
	text(r.x + 20, r.y + MENU_TOP + 18, said, DIM, 14);
	for (int n = 0; n < COMPARE_ROWS; ++n) {
		const size_t k = static_cast<size_t>(compare_page * COMPARE_ROWS + n);
		if (k >= compare_rows.size()) {
			break;
		}
		const StepRow &row = compare_rows[k];
		const Rect b = compare_rect("compare:row:" + std::to_string(n));
		rect_fill(b, static_cast<int>(k) == compare_step_row ? BUTTON_ON : BUTTON);
		if (k == parting) {
			outline(b, GUIDE, 2);
		}
		text(b.x + 6, b.y + 18, text_of("%.0f", static_cast<double>(k + 1)), DIM, 12);
		text(b.x + 36, b.y + 18, row.a >= 0 ? wa[static_cast<size_t>(row.a)] : std::string("-"), row.same ? INK : RUN_A, 14);
		text(b.x + 240, b.y + 18, row.b >= 0 ? wb[static_cast<size_t>(row.b)] : std::string("-"), row.same ? INK : RUN_B, 14);
	}
	if (compare_rows.empty()) {
		text(r.x + 24, r.y + MENU_TOP + 54, "neither did anything", DIM, 16);
	}
	if (compare_rect("compare:page:previous").w > 0) {
		button(compare_rect("compare:page:previous"), "earlier steps", false, 14);
	}
	if (compare_rect("compare:page:next").w > 0) {
		button(compare_rect("compare:page:next"), "later steps", false, 14);
	}
	// the plot: each notebook's, overlaid
	const float right = r.x + 476;
	const Rect plot{ right, r.y + 150, 508, 330 };
	rect_fill(plot, BACKGROUND);
	outline(plot, GRID, 1);
	if (!compare_ready()) {
		text(plot.x + 16, plot.y + 30, "reading each run by playing it...", DIM, 16);
		return;
	}
	const std::string xl = compare_x == 0 ? std::string() : compare_labels[compare_x - 1].first;
	const std::string yl = compare_labels.empty() ? std::string() : compare_labels[compare_y].first;
	std::vector<std::pair<double, double>> points[2];
	double lo_x = 1e300, hi_x = -1e300, lo_y = 1e300, hi_y = -1e300;
	for (int k = 0; k < 2; ++k) {
		if (!yl.empty()) {
			points[k] = plot_pairs(compare_runs[k]->notebook(), xl, yl);
		}
		for (const auto &[vx, vy] : points[k]) {
			lo_x = std::min(lo_x, vx);
			hi_x = std::max(hi_x, vx);
			lo_y = std::min(lo_y, vy);
			hi_y = std::max(hi_y, vy);
		}
	}
	if (points[0].empty() && points[1].empty()) {
		text(plot.x + 16, plot.y + 30, compare_labels.empty() ? std::string("neither notebook holds a reading") : "neither notebook pairs " + yl + " with " + (xl.empty() ? std::string("the clock") : xl), DIM, 15);
	} else {
		if (hi_x <= lo_x) {
			hi_x = lo_x + 1.0;
		}
		if (hi_y <= lo_y) {
			hi_y = lo_y + 1.0;
		}
		const float px0 = plot.x + 16, pw = plot.w - 32, py0 = plot.y + 16, ph = plot.h - 40;
		const auto sx = [&](double v) { return px0 + static_cast<float>((v - lo_x) / (hi_x - lo_x)) * pw; };
		const auto sy = [&](double v) { return py0 + ph - static_cast<float>((v - lo_y) / (hi_y - lo_y)) * ph; };
		for (int k = 0; k < 2; ++k) {
			const uint32_t colour = k == 0 ? RUN_A : RUN_B;
			for (size_t i = 0; i < points[k].size(); ++i) {
				if (i > 0) {
					line(sx(points[k][i - 1].first), sy(points[k][i - 1].second), sx(points[k][i].first), sy(points[k][i].second), colour, 2);
				}
				circle(sx(points[k][i].first), sy(points[k][i].second), 4, colour);
			}
		}
		text(plot.x + 6, plot.y + plot.h - 6, reading_text(lo_x, ""), DIM, 12);
		text(plot.x + plot.w - 90, plot.y + plot.h - 6, reading_text(hi_x, ""), DIM, 12);
		text(plot.x + 6, plot.y + 14, reading_text(hi_y, ""), DIM, 12);
	}
	button(compare_rect("compare:x"), "x: " + (xl.empty() ? std::string("time (s)") : xl), false, 14);
	button(compare_rect("compare:y"), "y: " + (yl.empty() ? std::string("none") : yl), false, 14);
	// the moment, and the readings at it
	const Rect track = compare_rect("compare:clock");
	const std::string at = compare_step_row >= 0 ? text_of("as row %.0f begins", compare_step_row + 1) : std::string("on the clock");
	text(right, track.y - 12, at + ": A at " + compare_when[0] + ", B at " + compare_when[1], INK, 15);
	rect_fill(track, GRID);
	if (compare_step_row < 0) {
		rect_fill(Rect{ track.x + static_cast<float>(compare_clock) * track.w - 4, track.y - 3, 8, track.h + 6 }, GUIDE);
	}
	const float table = track.y + 56;
	text(right, table, "reading", DIM, 14);
	text(right + 250, table, "A", RUN_A, 14);
	text(right + 380, table, "B", RUN_B, 14);
	for (size_t k = 0; k < compare_readings.size() && k < 10; ++k) {
		const float y = table + 26 * static_cast<float>(k + 1);
		text(right, y, compare_readings[k].label, INK, 14);
		text(right + 250, y, compare_readings[k].a, compare_readings[k].a == compare_readings[k].b ? INK : RUN_A, 14);
		text(right + 380, y, compare_readings[k].b, compare_readings[k].a == compare_readings[k].b ? INK : RUN_B, 14);
	}
	if (compare_readings.empty()) {
		text(right, table + 26, "neither notebook holds a reading", DIM, 14);
	}
}

std::string Ui::take_compare_asked() {
	impl_->collect();
	std::string out;
	out.swap(impl_->compare_asked);
	return out;
}

bool Ui::open_comparison(std::string_view a, int level_a, std::string_view b, int level_b, std::function<void(Ui &)> prepare, std::string &why) {
	impl_->collect();
	Impl &m = *impl_;
	m.side_by.reset(); // (Stage 250: its runs are these)
	m.compare_runs[0].reset();
	m.compare_runs[1].reset();
	m.compare_rows.clear();
	m.compare_labels.clear();
	m.compare_readings.clear();
	m.compare_step_row = -1;
	m.compare_clock = 1.0;
	m.compare_page = 0;
	m.comparing = true;
	std::unique_ptr<RunReading> runs[2];
	const std::string_view texts[2] = { a, b };
	const int levels[2] = { level_a, level_b };
	for (int k = 0; k < 2; ++k) {
		runs[k] = RunReading::open(texts[k], levels[k], prepare, why);
		if (!runs[k]) {
			why = std::string(k == 0 ? "A: " : "B: ") + why;
			m.compare_failed = why;
			return false;
		}
	}
	m.compare_failed.clear();
	m.compare_texts[0] = std::string(a);
	m.compare_texts[1] = std::string(b);
	m.compare_prepare = prepare;
	m.compare_rows = procedure_alignment(runs[0]->words(), runs[1]->words());
	m.compare_runs[0] = std::move(runs[0]);
	m.compare_runs[1] = std::move(runs[1]);
	return true;
}

bool Ui::comparison_ready() const {
	impl_->collect();
	return impl_->compare_ready();
}

} // namespace lab
