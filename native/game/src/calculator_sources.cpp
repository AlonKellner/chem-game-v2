// The calculators' inputs' sources (GAME_SPEC §13.34 "Sources", Stage 1485; docs/TDD_1485_CALCULATOR_SOURCES.md):
// typed numbers, readings the player took, numbers shown in fixed words; the ± a result carries; CA2.
// STUBS (the stage's tests written first, failing): each returns nothing or a refusal until the stage is built.
#include "lab/calculators.hpp"

namespace lab::calcs {

Written written(std::string_view, int) {
	Written w;
	w.why = "not built (Stage 1485)";
	return w;
}

std::string secret_word(const Seen::Entry &) {
	return "";
}

bool read_filled(std::string_view, Filled &, std::string &why) {
	why = "not built (Stage 1485)";
	return false;
}

std::string write_filled(const Filled &) {
	return "";
}

std::vector<Pick> offers(const Calculator &, int, const Seen &) {
	return {};
}

bool typed(std::string_view, std::string_view, std::string_view, Pick &, std::string &why) {
	why = "not built (Stage 1485)";
	return false;
}

std::vector<Taken> taken(const Calculator &calc, const Filled &) {
	return std::vector<Taken>(calc.inputs.size());
}

std::vector<Uncertain> evaluate_uncertain(const chem::SpeciesTable &, const Calculator &calc, const Filled &) {
	return std::vector<Uncertain>(calc.results.size());
}

std::string with_error(double, double, std::string_view) {
	return "";
}

std::string check_CA2(const Calculator &, const Filled &, const Seen &) {
	return "";
}

} // namespace lab::calcs
