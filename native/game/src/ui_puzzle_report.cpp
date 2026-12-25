// A puzzle's report at its close, and the puzzle's own journal (Stage 1482, GAME_SPEC §13.7 "A puzzle's report";
// docs/TDD_1482_PUZZLE_REPORT.md)
#include "ui_impl.hpp"

#include "chem/world.hpp"
#include "lab/conditions.hpp"

#include <algorithm>

namespace lab {

namespace {

// the lab's seconds as a report writes them (m:ss)
std::string clock_of(double seconds) {
	return clock_text(static_cast<int64_t>(std::max(0.0, seconds) * chem::TICKS_PER_SECOND));
}

std::string counted(int n, const char *one, const char *many, const char *none) {
	return n == 0 ? std::string(none) : std::to_string(n) + " " + (n == 1 ? one : many);
}

bool is_undo(const std::string &command_json) {
	const json c = json::parse(command_json, nullptr, false);
	return c.is_object() && c.value("do", "") == "restore"; // (Stage 34's undo key; Stage 1436's, when it lands)
}

} // namespace

std::string puzzle_report_text(const PuzzleReport &r) {
	std::string out = r.closed == "solved" ? "Solved: " + r.title + "." : "Left: " + r.title + (r.solved ? ", solved before." : ", not solved.");
	if (!r.goals.empty()) {
		out += " Goals:";
		for (size_t k = 0; k < r.goals.size(); ++k) {
			const PuzzleReport::GoalLine &g = r.goals[k];
			out += (k == 0 ? " " : "; ") + g.name + (g.met ? " met" : " not met");
			std::string readings;
			for (const std::string &reading : g.readings) {
				readings += (readings.empty() ? "" : ", ") + reading;
			}
			out += readings.empty() ? "" : " (" + readings + ")";
		}
		out += ".";
	}
	out += " On the bench " + clock_of(r.bench_s) + " of the lab's time, " + clock_of(r.screen_s) + " yours.";
	if (r.steps < 0) {
		out += " Its steps were not kept (nothing recorded).";
	} else {
		out += " " + counted(r.steps, "step", "steps", "no step") + ", " + counted(r.refused, "refused", "refused", "none refused") + ", " + counted(r.undos, "undo", "undos", "no undo") + ".";
	}
	return out;
}

std::string puzzle_report_json(const PuzzleReport &r) {
	nlohmann::ordered_json goals = nlohmann::ordered_json::array();
	for (const PuzzleReport::GoalLine &g : r.goals) {
		goals.push_back({ { "id", g.id }, { "name", g.name }, { "met", g.met }, { "readings", g.readings } });
	}
	const nlohmann::ordered_json j{ { "puzzle", r.puzzle }, { "title", r.title }, { "closed", r.closed }, { "solved", r.solved }, { "goals", goals }, { "bench_s", r.bench_s },
		{ "screen_s", r.screen_s }, { "steps", r.steps }, { "refused", r.refused }, { "undos", r.undos } };
	return j.dump();
}

auto Ui::Impl::puzzle_ticks() -> void {
	if (bench_puzzle.empty() || !lab) {
		return;
	}
	const int64_t now = lab->ticks();
	if (pz_seen_ticks >= 0 && now > pz_seen_ticks) {
		pz_clocks[bench_puzzle].first += static_cast<double>(now - pz_seen_ticks) / chem::TICKS_PER_SECOND;
	}
	pz_seen_ticks = now; // (a reset's lab, or a rollback's: counted again from its own clock)
}

auto Ui::Impl::puzzle_frame(double seconds) -> void {
	if (bench_puzzle.empty() || shown_scene) {
		return;
	}
	pz_clocks[bench_puzzle].second += seconds > 0.0 ? seconds : 0.0;
	puzzle_ticks();
}

auto Ui::Impl::puzzle_visit() -> void {
	pz_reported = bench_puzzle.empty(); // (nothing to report where no puzzle is open)
	pz_seen_ticks = lab ? lab->ticks() : -1;
}

auto Ui::Impl::puzzle_report_now(const char *how) const -> PuzzleReport {
	PuzzleReport r;
	r.puzzle = bench_puzzle;
	r.closed = how;
	r.solved = done.count(bench_puzzle) != 0;
	for (const Experiment &x : catalogue) {
		r.title = x.puzzle && x.id == bench_puzzle ? x.title : r.title;
	}
	std::vector<const Goal *> goals;
	for (const Goal &g : view.goals) {
		if (g.game) {
			goals.push_back(&g);
		}
	}
	std::stable_sort(goals.begin(), goals.end(), [](const Goal *a, const Goal *b) { return a->slot < b->slot; });
	for (const Goal *g : goals) {
		PuzzleReport::GoalLine line{ g->id, g->name, g->met, {} };
		std::string held = g->item; // judged where it stands, or what its slot is handed (as its slot paints it)
		for (const ItemView &v : view.items) {
			held = held.empty() && v.place == "outbox" && v.slot == g->slot ? v.id : held;
		}
		for (const GoalTerm &t : g->terms) {
			if (!view.limits.card_values) {
				line.readings.push_back("hidden"); // (Stage 214: the open file keeps card values)
				continue;
			}
			const std::optional<double> now = held.empty() ? std::nullopt : measure(view, Quantity{ held, t.quantity.what, t.quantity.measure });
			const auto it = std::find_if(view.items.begin(), view.items.end(), [&](const ItemView &v) { return v.id == held; });
			std::string is = now ? shown(t.quantity, *now) : std::string("-");
			if (now && it != view.items.end() && t.quantity.what == "colour") {
				is = colour_named(*it);
			} else if (now && it != view.items.end() && t.quantity.what == "labelled") {
				is = it->second_label.empty() ? std::string("unlabelled") : "\"" + it->second_label + "\"";
			}
			line.readings.push_back(now ? "now " + is : is);
		}
		r.goals.push_back(std::move(line));
	}
	const auto clocks = pz_clocks.find(bench_puzzle);
	if (clocks != pz_clocks.end()) {
		r.bench_s = clocks->second.first;
		r.screen_s = clocks->second.second;
	}
	if (journal) {
		const std::vector<ProcedureEntry> steps = journal->procedure_of(bench_puzzle);
		r.steps = static_cast<int>(steps.size());
		r.refused = static_cast<int>(std::count_if(steps.begin(), steps.end(), [](const ProcedureEntry &e) { return !e.ok; }));
		r.undos = static_cast<int>(std::count_if(steps.begin(), steps.end(), [](const ProcedureEntry &e) { return e.ok && is_undo(e.command); }));
	}
	return r;
}

auto Ui::Impl::close_puzzle(const char *how) -> void {
	if (pz_reported || bench_puzzle.empty()) {
		return;
	}
	puzzle_ticks();
	pz_reported = true;
	pz_reports.push_back(puzzle_report_now(how));
	pz_card = true;
	spoken += (spoken.empty() ? "" : ". ") + std::string("Report: ") + puzzle_report_text(pz_reports.back()); // said once
}

// the card takes the presses on it (and their releases), and records none; every other press is the screen's
auto Ui::Impl::pz_card_press(float x, float y, bool pressed) -> bool {
	if (pz_release && !pressed) {
		pz_release = false;
		down = pressed;
		return true;
	}
	if (!report_shown() || !report_card().has(x, y) || !pressed || down) {
		return false;
	}
	pz_release = true;
	if (report_close().has(x, y)) {
		pz_card = false;
	}
	down = pressed;
	px = x;
	py = y;
	return true;
}

auto Ui::Impl::paint_pz_card() -> void {
	if (!report_shown()) {
		return;
	}
	const Rect c = report_card();
	rect_fill(c, PANEL_FILL);
	outline(c, GUIDE, 2);
	const PuzzleReport &r = pz_reports.back();
	text(c.x + 20, c.y + 32, r.closed == "solved" ? "Puzzle report: solved" : "Puzzle report: left", INK, 20);
	float y = c.y + 62;
	for (const std::string &line : wrapped(puzzle_report_text(r), 58)) {
		if (y > report_close().y - 8) {
			break;
		}
		text(c.x + 20, y, line, INK, 15);
		y += 20;
	}
	button(report_close(), "close", false, 16);
}

std::vector<PuzzleReport> Ui::puzzle_reports() const {
	impl_->collect(); // (Stage 164: a frame's steps, if a thread runs them, first)
	return impl_->pz_reports;
}

std::string Ui::puzzle_journal(std::string_view id) const {
	return impl_->journal ? journal_of(impl_->journal->text(), id) : std::string();
}

} // namespace lab
