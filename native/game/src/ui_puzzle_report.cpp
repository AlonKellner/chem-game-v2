// A puzzle's report at its close, and the puzzle's own journal (Stage 1482, GAME_SPEC §13.7 "A puzzle's report";
// docs/TDD_1482_PUZZLE_REPORT.md)
#include "ui_impl.hpp"

namespace lab {

std::string puzzle_report_text(const PuzzleReport &report) {
	(void)report; // (failing first)
	return {};
}

std::string puzzle_report_json(const PuzzleReport &report) {
	(void)report; // (failing first)
	return {};
}

std::vector<PuzzleReport> Ui::puzzle_reports() const {
	return {}; // (failing first)
}

std::string Ui::puzzle_journal(std::string_view id) const {
	(void)id; // (failing first)
	return {};
}

} // namespace lab
